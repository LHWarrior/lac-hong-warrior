#include "AnimNotify_DamageScale.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

namespace
{
	AActor* ResolveDamageScaleOwner(UObject* Target)
	{
		if (const UAnimInstance* AnimInstance = Cast<UAnimInstance>(Target)) return AnimInstance->GetOwningActor();
		if (const UActorComponent* Component = Cast<UActorComponent>(Target)) return Component->GetOwner();
		return Cast<AActor>(Target);
	}

	const FNumericProperty* FindDamageScaleProperty(const AActor* Owner)
	{
		if (!IsValid(Owner)) return nullptr;
		const FNumericProperty* Property = FindFProperty<FNumericProperty>(Owner->GetClass(), TEXT("DmgScale"));
		return Property && Property->IsFloatingPoint() ? Property : nullptr;
	}
}

bool UTVCombatDamageScaleLibrary::SetMontageDamageScale(UObject* Target, double DamageScale)
{
	if (!IsValid(Target) || !FMath::IsFinite(DamageScale)) return false;
	AActor* Owner = ResolveDamageScaleOwner(Target);
	const FNumericProperty* Property = FindDamageScaleProperty(Owner);
	if (!Property) return false;

	const double MaxScale = Property->IsA<FFloatProperty>() ? static_cast<double>(TNumericLimits<float>::Max()) : TNumericLimits<double>::Max();
	Property->SetFloatingPointPropertyValue(Property->ContainerPtrToValuePtr<void>(Owner), FMath::Clamp(DamageScale, 0.0, MaxScale));
	return true;
}

double UTVCombatDamageScaleLibrary::GetMontageDamageScale(UObject* Target)
{
	AActor* Owner = IsValid(Target) ? ResolveDamageScaleOwner(Target) : nullptr;
	const FNumericProperty* Property = FindDamageScaleProperty(Owner);
	return Property ? Property->GetFloatingPointPropertyValue(Property->ContainerPtrToValuePtr<void>(Owner)) : 1.0;
}

UAnimNotify_DamageScale::UAnimNotify_DamageScale(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITORONLY_DATA
	bShouldFireInEditor = false;
#endif
}

void UAnimNotify_DamageScale::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	const UWorld* World = IsValid(MeshComp) ? MeshComp->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld()) return;
	UTVCombatDamageScaleLibrary::SetMontageDamageScale(MeshComp, DamageScale);
	Super::Notify(MeshComp, Animation, EventReference);
}

FString UAnimNotify_DamageScale::GetNotifyName_Implementation() const
{
	return FString::Printf(TEXT("Damage Scale x%s"), *FString::SanitizeFloat(DamageScale));
}
