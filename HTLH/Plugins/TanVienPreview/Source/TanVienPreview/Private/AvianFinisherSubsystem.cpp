#include "AvianFinisherSubsystem.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/ActorComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace TVAvianFinisher
{
	constexpr TCHAR ControllerPath[] = TEXT("/Game/Characters/LacHong/Mesh/LH/Form/Avian/Anim/Finisher/DA_LH18_Avian_Finisher.DA_LH18_Avian_Finisher");

	bool HasKeys(const FRuntimeFloatCurve& Curve)
	{
		return Curve.GetRichCurveConst()->GetNumKeys() > 0;
	}

	template<typename TProperty>
	TProperty* FindPropertyLoose(const UClass* Class, const TCHAR* ExactName, const TCHAR* ContainsName)
	{
		if (!Class) return nullptr;
		if (TProperty* Exact = FindFProperty<TProperty>(Class, ExactName)) return Exact;
		for (TFieldIterator<TProperty> It(Class); It; ++It)
		{
			if (It->GetName().Contains(ContainsName, ESearchCase::IgnoreCase)) return *It;
		}
		return nullptr;
	}
}

void UTVAvianFinisherSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UTVAvianFinisherSubsystem::Deinitialize()
{
	if (bActive) FinishFinisher(true);
	Super::Deinitialize();
}

TStatId UTVAvianFinisherSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTVAvianFinisherSubsystem, STATGROUP_Tickables);
}

bool UTVAvianFinisherSubsystem::IsAvian(ACharacter* Character) const
{
	const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	const USkeletalMesh* Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
	return Asset && Asset->GetPathName().Contains(TEXT("/Form/Avian/"));
}

bool UTVAvianFinisherSubsystem::TryStartAvianDeathblow(ACharacter* Character)
{
	return TryStartAvianDeathblowWithController(Character, nullptr);
}

bool UTVAvianFinisherSubsystem::TryStartAvianDeathblowWithController(ACharacter* Character, UTVAvianFinisherController* Controller)
{
	UWorld* World = IsValid(Character) ? Character->GetWorld() : nullptr;
	UTVAvianFinisherSubsystem* System = World && World->IsGameWorld() ? World->GetSubsystem<UTVAvianFinisherSubsystem>() : nullptr;
	if (!System || !System->IsAvian(Character)) return false;
	if (System->bActive) return System->Hero == Character;
	if (!Controller) Controller = LoadObject<UTVAvianFinisherController>(nullptr, TVAvianFinisher::ControllerPath, nullptr, LOAD_NoWarn);
	return System->BeginFinisher(Character, System->ReadFinisherTarget(Character), Controller);
}

void UTVAvianFinisherSubsystem::WriteFinisherFlag(ACharacter* Character, bool bValue) const
{
	if (!Character) return;
	if (FBoolProperty* Property = TVAvianFinisher::FindPropertyLoose<FBoolProperty>(Character->GetClass(), TEXT("IsFinisher"), TEXT("Finisher")))
	{
		Property->SetPropertyValue_InContainer(Character, bValue);
	}
}

ACharacter* UTVAvianFinisherSubsystem::ReadFinisherTarget(ACharacter* Character) const
{
	if (!Character) return nullptr;
	if (const FObjectPropertyBase* Property = TVAvianFinisher::FindPropertyLoose<FObjectPropertyBase>(Character->GetClass(), TEXT("EnemyActor"), TEXT("EnemyActor")))
	{
		return Cast<ACharacter>(Property->GetObjectPropertyValue_InContainer(Character));
	}
	return nullptr;
}

UAnimSequenceBase* UTVAvianFinisherSubsystem::LoadVictimSequence(ACharacter* InVictim, bool bFinalImpact) const
{
	if (!InVictim || !InVictim->GetMesh() || !InVictim->GetMesh()->GetSkeletalMeshAsset()) return nullptr;
	const FString MeshPath = InVictim->GetMesh()->GetSkeletalMeshAsset()->GetPathName();
	if (ActiveController)
	{
		const FTVAvianFinisherReaction* Reaction = nullptr;
		if (MeshPath.Contains(TEXT("Cobra"))) Reaction = &ActiveController->Cobra;
		else if (MeshPath.Contains(TEXT("Ghoul"))) Reaction = &ActiveController->Ghoul;
		return Reaction ? (bFinalImpact ? Reaction->FinalImpact.Get() : Reaction->Contact.Get()) : nullptr;
	}
	if (MeshPath.Contains(TEXT("Cobra")))
	{
		const TCHAR* Path = bFinalImpact
			? TEXT("/Game/ThirdPerson/Blueprints/Monster/Cobra/Animation/Cobra_hitGet__Hit.Cobra_hitGet__Hit")
			: TEXT("/Game/ThirdPerson/Blueprints/Monster/Cobra/Animation/Cobra_hitBreak_Heavy_Hit.Cobra_hitBreak_Heavy_Hit");
		return LoadObject<UAnimSequenceBase>(nullptr, Path);
	}
	if (MeshPath.Contains(TEXT("Ghoul")))
	{
		const TCHAR* Path = bFinalImpact
			? TEXT("/Game/ThirdPerson/Blueprints/Monster/Ghoul/Ghoul_anim_Taking_Damage_F.Ghoul_anim_Taking_Damage_F")
			: TEXT("/Game/ThirdPerson/Blueprints/Monster/Ghoul/Ghoul_anim_Taking_Damage_D.Ghoul_anim_Taking_Damage_D");
		return LoadObject<UAnimSequenceBase>(nullptr, Path);
	}
	return nullptr;
}

void UTVAvianFinisherSubsystem::PlayVictimReaction(ACharacter* InVictim, bool bFinalImpact)
{
	UAnimInstance* Anim = InVictim && InVictim->GetMesh() ? InVictim->GetMesh()->GetAnimInstance() : nullptr;
	UAnimSequenceBase* Sequence = LoadVictimSequence(InVictim, bFinalImpact);
	if (!Anim || !Sequence) return;
	Anim->PlaySlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"), 0.05f, 0.12f, PlayRate * (bFinalImpact ? 1.15f : 0.82f), 1, -1.f, 0.f);
}

bool UTVAvianFinisherSubsystem::BeginFinisher(ACharacter* InHero, ACharacter* InVictim, UTVAvianFinisherController* Controller)
{
	if (!IsValid(InVictim) || InHero == InVictim) return false;
	APlayerController* PC = Cast<APlayerController>(InHero->GetController());
	UAnimInstance* HeroAnim = InHero->GetMesh()->GetAnimInstance();
	if (!PC || !HeroAnim) return false;
	const UTVAvianFinisherController& Settings = Controller ? *Controller : *GetDefault<UTVAvianFinisherController>();
	UAnimSequenceBase* Animation = Settings.AvianAnimation;
	if (!Animation) Animation = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Characters/LacHong/Mesh/LH/Form/Avian/Anim/Finisher/AS_LH18_Avian_Deathblow.AS_LH18_Avian_Deathblow"));
	if (!Animation || Animation->GetPlayLength() <= UE_KINDA_SMALL_NUMBER) return false;
	UCharacterMovementComponent* HeroMove = InHero->GetCharacterMovement();
	UCharacterMovementComponent* VictimMove = InVictim->GetCharacterMovement();
	if (!HeroMove || !VictimMove || !HeroMove->IsMovingOnGround()) return false;

	Hero = InHero;
	Victim = InVictim;
	PlayerController = PC;
	SequenceTime = 0.f;
	bPlayedContactReaction = false;
	bDamageApplied = false;
	OriginalHeroRotation = InHero->GetActorRotation();
	OriginalControlRotation = PC->GetControlRotation();
	OriginalVictimRotation = InVictim->GetActorRotation();
	HeroMovementMode = HeroMove->MovementMode;
	HeroCustomMovementMode = HeroMove->CustomMovementMode;
	VictimMovementMode = VictimMove->MovementMode;
	VictimCustomMovementMode = VictimMove->CustomMovementMode;
	bRestoreActorInput = InHero->InputEnabled();

	FVector FlatDelta = InVictim->GetActorLocation() - InHero->GetActorLocation();
	FlatDelta.Z = 0.f;
	PushDirection = FlatDelta.GetSafeNormal();
	if (PushDirection.IsNearlyZero()) PushDirection = InHero->GetActorForwardVector().GetSafeNormal2D();

	VictimContactLocation = InVictim->GetActorLocation();
	HeroContactLocation = VictimContactLocation - PushDirection * FMath::Max(1.f, Settings.StartingDistance);
	HeroContactLocation.Z = InHero->GetActorLocation().Z;

	const FVector Start = InHero->GetActorLocation();
	FHitResult AlignHit;
	UCapsuleComponent* HeroCapsule = InHero->GetCapsuleComponent();
	const bool bNeedVictimIgnore = HeroCapsule && !HeroCapsule->GetMoveIgnoreActors().Contains(InVictim);
	if (bNeedVictimIgnore) HeroCapsule->IgnoreActorWhenMoving(InVictim, true);
	InHero->SetActorLocation(HeroContactLocation, true, &AlignHit, ETeleportType::None);
	if (bNeedVictimIgnore) HeroCapsule->IgnoreActorWhenMoving(InVictim, false);
	if (AlignHit.bBlockingHit)
	{
		InHero->SetActorLocation(Start, false, nullptr, ETeleportType::TeleportPhysics);
		return false;
	}
	PlayRate = FMath::Clamp(Settings.PlayRate, 0.1f, 4.f);
	EndTime = Animation->GetPlayLength();
	Timing = Settings.Timing;
	const float LastMarker = FMath::Max(0.f, EndTime - 0.001f);
	Timing.Contact = FMath::Clamp(Timing.Contact, 0.f, LastMarker);
	Timing.PushEnd = FMath::Clamp(Timing.PushEnd, Timing.Contact, LastMarker);
	Timing.FinalImpact = FMath::Clamp(Timing.FinalImpact, Timing.PushEnd, LastMarker);
	Timing.Recovery = FMath::Clamp(Timing.Recovery, Timing.FinalImpact, LastMarker);
	PushDistance = FMath::Max(0.f, Settings.PushDistance);
	ActiveMontage = HeroAnim->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), 0.10f, 0.16f, PlayRate);
	if (!ActiveMontage)
	{
		InHero->SetActorLocation(Start, false, nullptr, ETeleportType::TeleportPhysics);
		return false;
	}
	ActiveController = Controller;
	bActive = true;
	// BP_LH18 lock-on writes ControlRotation on Tick even while look input is ignored.
	// This execution owns the victim through its weak reference and can release normal lock-on.
	if (UFunction* Unlock = InHero->FindFunction(TEXT("UnlockEvent")); Unlock && Unlock->ParmsSize == 0)
	{
		InHero->ProcessEvent(Unlock, nullptr);
	}
	if (FObjectPropertyBase* Target = FindFProperty<FObjectPropertyBase>(InHero->GetClass(), TEXT("EnemyActor")))
	{
		Target->SetObjectPropertyValue_InContainer(InHero, nullptr);
	}
	bWasUsingControllerYaw = InHero->bUseControllerRotationYaw;
	bWasOrientingToMovement = HeroMove->bOrientRotationToMovement;
	bWasUsingControllerDesiredRotation = HeroMove->bUseControllerDesiredRotation;
	PC->SetControlRotation(OriginalControlRotation);
	// Keep the arm in world-space while the character turns under the camera.
	CameraBoom = InHero->FindComponentByClass<USpringArmComponent>();
	if (USpringArmComponent* Boom = CameraBoom.Get())
	{
		OriginalBoomRelativeRotation = Boom->GetRelativeRotation();
		OriginalBoomLength = Boom->TargetArmLength;
		bBoomHadAbsoluteRotation = Boom->IsUsingAbsoluteRotation();
		bBoomUsedPawnControlRotation = Boom->bUsePawnControlRotation;
		OriginalBoomAim = Boom->GetTargetRotation();
		Boom->SetAbsolute(Boom->IsUsingAbsoluteLocation(), true, Boom->IsUsingAbsoluteScale());
		Boom->bUsePawnControlRotation = false;
		Boom->SetWorldRotation(OriginalBoomAim);
		if (Boom->IsRegistered()) Boom->TickComponent(0.f, LEVELTICK_All, &Boom->PrimaryComponentTick);
	}
	WriteFinisherFlag(InHero, true);
	InHero->bUseControllerRotationYaw = false;
	HeroMove->bOrientRotationToMovement = false;
	HeroMove->bUseControllerDesiredRotation = false;
	InHero->SetActorRotation(PushDirection.Rotation());
	InVictim->SetActorRotation((-PushDirection).Rotation());

	if (AController* VictimController = InVictim->GetController()) VictimController->StopMovement();
	HeroMove->DisableMovement();
	VictimMove->DisableMovement();
	if (bRestoreActorInput) InHero->DisableInput(PC);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);

	if (UCapsuleComponent* Capsule = InHero->GetCapsuleComponent())
	{
		HeroPawnResponse = Capsule->GetCollisionResponseToChannel(ECC_Pawn);
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	if (UCapsuleComponent* Capsule = InVictim->GetCapsuleComponent())
	{
		VictimPawnResponse = Capsule->GetCollisionResponseToChannel(ECC_Pawn);
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}

	if (UAnimInstance* VictimAnim = InVictim->GetMesh() ? InVictim->GetMesh()->GetAnimInstance() : nullptr)
	{
		VictimAnim->StopAllMontages(0.03f);
	}
	UE_LOG(LogTemp, Display, TEXT("TV_AVIAN_FINISHER_BEGIN Hero=%s Victim=%s Animation=%s Controller=%s"), *InHero->GetName(), *InVictim->GetName(), *Animation->GetName(), *GetNameSafe(ActiveController.Get()));
	return true;
}

void UTVAvianFinisherSubsystem::ApplyFinisherDamage()
{
	ACharacter* InHero = Hero.Get();
	ACharacter* InVictim = Victim.Get();
	if (!InHero || !InVictim || bDamageApplied) return;
	bDamageApplied = true;

	// Drive the receiver's own HP function first. This bypasses dodge/parry state while still
	// preserving BP_StatsComponent's OnDied delegates, rewards and enemy cleanup.
	bool bCalledStatsDamage = false;
	TInlineComponentArray<UActorComponent*> VictimComponents(InVictim);
	for (UActorComponent* Component : VictimComponents)
	{
		if (!Component || !Component->GetClass()->GetName().Contains(TEXT("StatsComponent"))) continue;
		UFunction* CalculateHP = Component->FindFunction(TEXT("CalculateHP"));
		if (!CalculateHP) CalculateHP = Component->FindFunction(TEXT("Calculate HP"));
		if (!CalculateHP) continue;

		FStructOnScope Params(CalculateHP);
		uint8* Memory = Params.GetStructMemory();
		for (TFieldIterator<FProperty> It(CalculateHP); It; ++It)
		{
			FProperty* Property = *It;
			if (!Property->HasAnyPropertyFlags(CPF_Parm) || Property->HasAnyPropertyFlags(CPF_ReturnParm | CPF_OutParm)) continue;
			if (FNumericProperty* NumericProperty = CastField<FNumericProperty>(Property))
			{
				if (Property->GetName().Contains(TEXT("Dmg"), ESearchCase::IgnoreCase) || Property->GetName().Contains(TEXT("Damage"), ESearchCase::IgnoreCase))
				{
					void* Value = Property->ContainerPtrToValuePtr<void>(Memory);
					if (NumericProperty->IsFloatingPoint()) NumericProperty->SetFloatingPointPropertyValue(Value, 1000000.0);
					else if (NumericProperty->IsInteger()) NumericProperty->SetIntPropertyValue(Value, int64(1000000));
				}
			}
			else if (FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property))
			{
				if (Property->GetName().Contains(TEXT("Finisher"), ESearchCase::IgnoreCase)) BoolProperty->SetPropertyValue_InContainer(Memory, true);
			}
		}
		Component->ProcessEvent(CalculateHP, Memory);
		bCalledStatsDamage = true;
		break;
	}

	// Fallback for variants that expose only the dealer-side ApplyDamage function.
	TInlineComponentArray<UActorComponent*> Components(InHero);
	for (UActorComponent* Component : Components)
	{
		if (bCalledStatsDamage) break;
		if (!Component || !Component->GetClass()->GetName().Contains(TEXT("StatsComponent"))) continue;
		UFunction* DamageFunction = nullptr;
		for (TFieldIterator<UFunction> It(Component->GetClass()); It; ++It)
		{
			if (It->GetName().Equals(TEXT("ApplyDamage"), ESearchCase::IgnoreCase) || It->GetName().Contains(TEXT("ApplyDamage"), ESearchCase::IgnoreCase))
			{
				DamageFunction = *It;
				break;
			}
		}
		if (!DamageFunction) continue;

		FStructOnScope Params(DamageFunction);
		uint8* Memory = Params.GetStructMemory();
		for (TFieldIterator<FProperty> It(DamageFunction); It; ++It)
		{
			FProperty* Property = *It;
			if (!Property->HasAnyPropertyFlags(CPF_Parm)) continue;
			if (FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(Property))
			{
				if (Property->GetName().Contains(TEXT("Receiver"), ESearchCase::IgnoreCase) || Property->GetName().Contains(TEXT("Target"), ESearchCase::IgnoreCase))
				{
					ObjectProperty->SetObjectPropertyValue_InContainer(Memory, InVictim);
				}
			}
			else if (FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property))
			{
				if (Property->GetName().Contains(TEXT("Finisher"), ESearchCase::IgnoreCase)
					|| Property->GetName().Contains(TEXT("Heavy"), ESearchCase::IgnoreCase)
					|| Property->GetName().Contains(TEXT("Unparryable"), ESearchCase::IgnoreCase))
				{
					BoolProperty->SetPropertyValue_InContainer(Memory, true);
				}
			}
			else if (FNumericProperty* NumericProperty = CastField<FNumericProperty>(Property))
			{
				if (Property->GetName().Contains(TEXT("Scale"), ESearchCase::IgnoreCase))
				{
					void* Value = Property->ContainerPtrToValuePtr<void>(Memory);
					if (NumericProperty->IsFloatingPoint()) NumericProperty->SetFloatingPointPropertyValue(Value, 1000000.0);
					else if (NumericProperty->IsInteger()) NumericProperty->SetIntPropertyValue(Value, int64(1000000));
				}
			}
		}
		Component->ProcessEvent(DamageFunction, Memory);
		bCalledStatsDamage = true;
		break;
	}

	if (!bCalledStatsDamage)
	{
		FDamageEvent DamageEvent;
		InVictim->TakeDamage(1000000.f, DamageEvent, InHero->GetController(), InHero);
	}
	UE_LOG(LogTemp, Display, TEXT("TV_AVIAN_FINISHER_IMPACT Victim=%s StatsDamage=%s"), *InVictim->GetName(), bCalledStatsDamage ? TEXT("true") : TEXT("false"));
}

void UTVAvianFinisherSubsystem::UpdateFinisher(float DeltaTime)
{
	ACharacter* InHero = Hero.Get();
	ACharacter* InVictim = Victim.Get();
	if (!InHero || (!InVictim && !bDamageApplied))
	{
		FinishFinisher(true);
		return;
	}

	const float PreviousTime = SequenceTime;
	SequenceTime += DeltaTime * PlayRate;
	if (!bPlayedContactReaction && SequenceTime >= Timing.Contact && InVictim)
	{
		bPlayedContactReaction = true;
		PlayVictimReaction(InVictim, false);
	}

	if (SequenceTime >= Timing.Contact && PreviousTime <= Timing.PushEnd && InVictim)
	{
		float Alpha = 1.f;
		if (SequenceTime < Timing.PushEnd)
		{
			const float Progress = (SequenceTime - Timing.Contact) / (Timing.PushEnd - Timing.Contact);
			Alpha = FMath::InterpEaseInOut(0.f, 1.f, Progress, 2.f);
			if (ActiveController && TVAvianFinisher::HasKeys(ActiveController->PushProgress))
			{
				Alpha = FMath::Clamp(ActiveController->PushProgress.GetRichCurveConst()->Eval(Progress), 0.f, 1.f);
			}
		}
		const FVector Offset = PushDirection * PushDistance * Alpha;
		InVictim->SetActorLocation(VictimContactLocation + Offset, true, nullptr, ETeleportType::None);
		const FVector ActualVictimOffset = InVictim->GetActorLocation() - VictimContactLocation;
		InHero->SetActorLocation(HeroContactLocation + ActualVictimOffset, false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (!bDamageApplied && SequenceTime >= Timing.FinalImpact && InVictim)
	{
		PlayVictimReaction(InVictim, true);
		ApplyFinisherDamage();
	}

	float RecoveryAlpha = 0.f;
	if (SequenceTime >= Timing.Recovery)
	{
		RecoveryAlpha = FMath::SmoothStep(Timing.Recovery, EndTime, SequenceTime);
		InHero->SetActorRotation(FQuat::Slerp(PushDirection.Rotation().Quaternion(), OriginalHeroRotation.Quaternion(), RecoveryAlpha));
	}
	UpdateCamera(FMath::SmoothStep(0.f, 0.12f, SequenceTime) * (1.f - RecoveryAlpha));
	if (SequenceTime >= EndTime) FinishFinisher(false);
}

void UTVAvianFinisherSubsystem::UpdateCamera(float Influence)
{
	USpringArmComponent* Boom = CameraBoom.Get();
	if (!Boom || !ActiveController) return;
	if (TVAvianFinisher::HasKeys(ActiveController->PitchOffset) || TVAvianFinisher::HasKeys(ActiveController->YawOffset))
	{
		const float Pitch = ActiveController->PitchOffset.GetRichCurveConst()->Eval(SequenceTime, 0.f);
		const float Yaw = ActiveController->YawOffset.GetRichCurveConst()->Eval(SequenceTime, 0.f);
		Boom->SetWorldRotation(OriginalBoomAim + FRotator(Pitch * Influence, Yaw * Influence, 0.f));
	}
	if (TVAvianFinisher::HasKeys(ActiveController->ZoomOffset))
	{
		const float Zoom = ActiveController->ZoomOffset.GetRichCurveConst()->Eval(SequenceTime, 0.f);
		Boom->TargetArmLength = FMath::Max(0.f, OriginalBoomLength + Zoom * Influence);
	}
}

void UTVAvianFinisherSubsystem::FinishFinisher(bool bInterrupted)
{
	ACharacter* InHero = Hero.Get();
	ACharacter* InVictim = Victim.Get();
	if (InHero)
	{
		WriteFinisherFlag(InHero, false);
		if (UAnimInstance* Anim = InHero->GetMesh()->GetAnimInstance(); Anim && ActiveMontage) Anim->Montage_Stop(0.12f, ActiveMontage);
		InHero->SetActorRotation(OriginalHeroRotation);
		InHero->bUseControllerRotationYaw = bWasUsingControllerYaw;
		if (UCharacterMovementComponent* Move = InHero->GetCharacterMovement())
		{
			Move->bOrientRotationToMovement = bWasOrientingToMovement;
			Move->bUseControllerDesiredRotation = bWasUsingControllerDesiredRotation;
			Move->SetMovementMode(static_cast<EMovementMode>(HeroMovementMode), HeroCustomMovementMode);
		}
		if (UCapsuleComponent* Capsule = InHero->GetCapsuleComponent()) Capsule->SetCollisionResponseToChannel(ECC_Pawn, HeroPawnResponse);
	}
	if (InVictim)
	{
		if (UCapsuleComponent* Capsule = InVictim->GetCapsuleComponent()) Capsule->SetCollisionResponseToChannel(ECC_Pawn, VictimPawnResponse);
		// Only restore the victim when the sequence was interrupted before lethal impact.
		if (!bDamageApplied)
		{
			InVictim->SetActorRotation(OriginalVictimRotation);
			if (UCharacterMovementComponent* Move = InVictim->GetCharacterMovement()) Move->SetMovementMode(static_cast<EMovementMode>(VictimMovementMode), VictimCustomMovementMode);
		}
	}
	if (USpringArmComponent* Boom = CameraBoom.Get())
	{
		Boom->TargetArmLength = OriginalBoomLength;
		Boom->SetAbsolute(Boom->IsUsingAbsoluteLocation(), bBoomHadAbsoluteRotation, Boom->IsUsingAbsoluteScale());
		Boom->SetRelativeRotation(OriginalBoomRelativeRotation);
		Boom->bUsePawnControlRotation = bBoomUsedPawnControlRotation;
		// Rebuild the socket in its restored frame before the camera can sample it.
		if (Boom->IsRegistered()) Boom->TickComponent(0.f, LEVELTICK_All, &Boom->PrimaryComponentTick);
	}
	if (APlayerController* PC = PlayerController.Get())
	{
		PC->SetControlRotation(OriginalControlRotation);
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		if (InHero && bRestoreActorInput) InHero->EnableInput(PC);
	}

	UE_LOG(LogTemp, Display, TEXT("TV_AVIAN_FINISHER_END Interrupted=%s Damage=%s"), bInterrupted ? TEXT("true") : TEXT("false"), bDamageApplied ? TEXT("true") : TEXT("false"));
	bActive = false;
	ActiveMontage = nullptr;
	ActiveController = nullptr;
	Hero.Reset();
	Victim.Reset();
	PlayerController.Reset();
	CameraBoom.Reset();
}

void UTVAvianFinisherSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld()) return;
	if (bActive) UpdateFinisher(DeltaTime);
}
