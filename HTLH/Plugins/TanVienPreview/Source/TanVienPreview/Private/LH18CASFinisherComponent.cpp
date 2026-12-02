#include "LH18CASFinisherComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "ContextualAnimSceneActorComponent.h"
#include "ContextualAnimSceneAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "MotionWarpingComponent.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace
{
	template<class T>
	T* FindOrRegisterComponent(AActor& Owner)
	{
		if (T* Existing = Owner.FindComponentByClass<T>()) return Existing;
		T* Component = NewObject<T>(&Owner);
		Owner.AddInstanceComponent(Component);
		Component->RegisterComponent();
		return Component;
	}

	void SetFinisherFlag(AActor* Owner, bool bValue)
	{
		if (IsValid(Owner))
		{
			if (FBoolProperty* Flag = FindFProperty<FBoolProperty>(Owner->GetClass(), TEXT("IsFinisher")))
			{
				Flag->SetPropertyValue_InContainer(Owner, bValue);
			}
		}
	}
}

bool ULH18CASFinisherComponent::PlayAvianCASFinisher(ACharacter* Character, AActor* Target,
	UContextualAnimSceneAsset* SceneAsset, bool& bStarted, ULH18CASFinisherComponent*& Finisher, FName StartSection)
{
	bStarted = false;
	Finisher = nullptr;
	const USkeletalMeshComponent* Mesh = IsValid(Character) ? Character->GetMesh() : nullptr;
	const USkeletalMesh* Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
	if (!Asset || !Asset->GetPathName().Contains(TEXT("/Form/Avian/"))) return false;

	Finisher = FindOrRegisterComponent<ULH18CASFinisherComponent>(*Character);
	bStarted = Finisher->bActive || Finisher->StartFinisher(Target, SceneAsset, StartSection);
	if (!bStarted)
	{
		SetFinisherFlag(Character, false);
		UE_LOG(LogTemp, Warning, TEXT("LH18 CAS finisher could not start: Scene=%s Target=%s"), *GetNameSafe(SceneAsset), *GetNameSafe(Target));
	}
	return true;
}

bool ULH18CASFinisherComponent::StartFinisher(AActor* Target, UContextualAnimSceneAsset* SceneAsset, FName StartSection)
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!IsValid(Owner) || !IsValid(Target) || Target == Owner || !World || !World->IsGameWorld() || Target->GetWorld() != World) return false;
	if (!IsValid(SceneAsset) || !SceneAsset->HasValidData() || SceneAsset->GetNumRoles() != 2) return false;
	const int32 SectionIndex = StartSection.IsNone() ? 0 : SceneAsset->GetSectionIndex(StartSection);
	if (!SceneAsset->GetSection(SectionIndex)) return false;

	UContextualAnimSceneActorComponent* Primary = FindOrRegisterComponent<UContextualAnimSceneActorComponent>(*Owner);
	UContextualAnimSceneActorComponent* Secondary = FindOrRegisterComponent<UContextualAnimSceneActorComponent>(*Target);
	if (Primary->IsInActiveScene() || Secondary->IsInActiveScene()) return false;

	FContextualAnimSceneBindings Bindings;
	if (!FContextualAnimSceneBindings::TryCreateBindings(*SceneAsset, SectionIndex,
		FContextualAnimSceneBindingContext(Owner), FContextualAnimSceneBindingContext(Target), Bindings)) return false;
	for (const FContextualAnimSceneBinding& Binding : Bindings)
	{
		if (!Binding.GetAnimInstance() || !Cast<UAnimMontage>(Binding.GetAnimation())) return false;
	}
	FindOrRegisterComponent<UMotionWarpingComponent>(*Owner);
	FindOrRegisterComponent<UMotionWarpingComponent>(*Target);

	PrimaryComponent = Primary;
	TargetComponent = Secondary;
	ActiveTarget = Target;
	bWasInterrupted = false;
	bActive = true;
	bStarting = true;
	Primary->OnPlayMontageNotifyBeginDelegate.AddUniqueDynamic(this, &ThisClass::HandleNotify);
	Primary->OnMontageBlendingOutDelegate.AddUniqueDynamic(this, &ThisClass::HandleBlendOut);
	Secondary->OnMontageBlendingOutDelegate.AddUniqueDynamic(this, &ThisClass::HandleBlendOut);
	Primary->OnLeftSceneDelegate.AddUniqueDynamic(this, &ThisClass::HandleLeftScene);

	const bool bStartedScene = Primary->StartContextualAnimScene(Bindings);
	bStarting = false;
	if (!bStartedScene || !Primary->IsInActiveScene() || !Secondary->IsInActiveScene())
	{
		if (Primary->IsInActiveScene()) Primary->EarlyOutContextualAnimScene(true);
		FinishFinisher(true);
		return false;
	}
	for (const FContextualAnimSceneBinding& Binding : Bindings)
	{
		if (Binding.GetAnimInstance()->GetCurrentActiveMontage() != Binding.GetAnimation())
		{
			Primary->EarlyOutContextualAnimScene(true);
			FinishFinisher(true);
			return false;
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(CastChecked<ACharacter>(Owner)->GetController()))
	{
		PC->SetIgnoreMoveInput(true);
		InputController = PC;
	}
	SetFinisherFlag(Owner, true);
	UE_LOG(LogTemp, Display, TEXT("LH18_CAS_FINISHER_STARTED %s: %s + %s"), *GetNameSafe(SceneAsset), *GetNameSafe(Owner), *GetNameSafe(Target));
	return true;
}

void ULH18CASFinisherComponent::HandleNotify(UContextualAnimSceneActorComponent* Component, FName NotifyName)
{
	if (bActive && Component == PrimaryComponent.Get()) OnCASFinisherNotify.Broadcast(ActiveTarget.Get(), NotifyName);
}

void ULH18CASFinisherComponent::HandleBlendOut(UContextualAnimSceneActorComponent*, UAnimMontage*, bool bInterrupted)
{
	if (!bActive || bStarting || bWasInterrupted || !bInterrupted) return;
	bWasInterrupted = true;
	UWorld* World = GetWorld();
	if (!World)
	{
		FinishFinisher(true);
		return;
	}

	// CAS may finish leaving the interrupted role as soon as this delegate returns.
	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]
	{
		if (!bActive || !bWasInterrupted) return;
		UContextualAnimSceneActorComponent* Remaining = PrimaryComponent.Get();
		if (!Remaining || !Remaining->IsInActiveScene()) Remaining = TargetComponent.Get();
		if (Remaining && Remaining->IsInActiveScene())
		{
			Remaining->EarlyOutContextualAnimScene(true);
		}
		FinishFinisher(true);
	}));
}

void ULH18CASFinisherComponent::HandleLeftScene(UContextualAnimSceneActorComponent* Component)
{
	if (bActive && !bStarting && !bWasInterrupted && Component == PrimaryComponent.Get()) FinishFinisher(false);
}

void ULH18CASFinisherComponent::FinishFinisher(bool bInterrupted)
{
	if (!bActive) return;
	bActive = false;
	if (UContextualAnimSceneActorComponent* Primary = PrimaryComponent.Get())
	{
		Primary->OnPlayMontageNotifyBeginDelegate.RemoveDynamic(this, &ThisClass::HandleNotify);
		Primary->OnMontageBlendingOutDelegate.RemoveDynamic(this, &ThisClass::HandleBlendOut);
		Primary->OnLeftSceneDelegate.RemoveDynamic(this, &ThisClass::HandleLeftScene);
	}
	if (UContextualAnimSceneActorComponent* Secondary = TargetComponent.Get())
	{
		Secondary->OnMontageBlendingOutDelegate.RemoveDynamic(this, &ThisClass::HandleBlendOut);
	}
	if (APlayerController* PC = InputController.Get()) PC->SetIgnoreMoveInput(false);
	SetFinisherFlag(GetOwner(), false);
	AActor* FinishedTarget = ActiveTarget.Get();
	PrimaryComponent.Reset();
	TargetComponent.Reset();
	InputController.Reset();
	ActiveTarget.Reset();
	OnCASFinisherEnded.Broadcast(FinishedTarget, bInterrupted);
}

void ULH18CASFinisherComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FinishFinisher(true);
	Super::EndPlay(EndPlayReason);
}
