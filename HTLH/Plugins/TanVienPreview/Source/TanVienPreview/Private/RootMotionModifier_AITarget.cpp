#include "RootMotionModifier_AITarget.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "MotionWarpingAdapter.h"
#include "MotionWarpingComponent.h"

namespace
{
	const AActor* FindAITarget(const AActor* Owner, FName TargetKey)
	{
		const APawn* Pawn = Cast<APawn>(Owner);
		const AAIController* Controller = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
		if (!Controller)
		{
			return nullptr;
		}

		if (const UBlackboardComponent* Blackboard = Controller->GetBlackboardComponent())
		{
			for (const FName Key : {TargetKey, FName(TEXT("TargetActor")), FName(TEXT("Target"))})
			{
				if (const AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(Key)); IsValid(Target) && Target != Owner)
				{
					return Target;
				}
			}
		}

		const AActor* Focus = Controller->GetFocusActor();
		return IsValid(Focus) && Focus != Owner ? Focus : nullptr;
	}

	float GetApproachRadius(const AActor& Actor)
	{
		if (const ACharacter* Character = Cast<ACharacter>(&Actor))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				return Capsule->GetScaledCapsuleRadius();
			}
		}
		return Actor.GetSimpleCollisionRadius();
	}

	struct FAITargetWarpSwapState : FRootMotionModifier_WarpSwapState
	{
		double RemainingTravelDistance = 0.0;
	};
}

void URootMotionModifier_AITarget::Update(const FMotionWarpingUpdateContext& Context)
{
	// Replaying the same montage can rewind its position without a tick
	// between instances. Discard the spent window before the new one starts.
	if (GetState() == ERootMotionModifierState::Active && Context.Animation == Animation &&
		Context.PreviousPosition < PreviousPosition - UE_KINDA_SMALL_NUMBER)
	{
		SetState(ERootMotionModifierState::MarkedForRemoval);
		return;
	}

	// This modifier resolves its own AI target. It doesn't need a named target
	// on the component, which could be shared by a different notify.
	URootMotionModifier::Update(Context);
}

FTransform URootMotionModifier_AITarget::ProcessRootMotion(const FTransform& InRootMotion, float DeltaSeconds)
{
	const UMotionWarpingBaseAdapter* Adapter = GetOwnerAdapter();
	USkeletalMeshComponent* Mesh = Adapter ? Adapter->GetMesh() : nullptr;
	const AActor* Owner = GetActorOwner();
	if (!Mesh || !Owner || CurrentPosition <= PreviousPosition)
	{
		return InRootMotion;
	}

	const AActor* Target = FindAITarget(Owner, TargetKey);
	const float WindowEndPosition = FMath::Min(CurrentPosition, EndTime);
	const FTransform ExtraRootMotion = CurrentPosition > EndTime
		? UMotionWarpingUtilities::ExtractRootMotionFromAnimation(Animation.Get(), EndTime, CurrentPosition)
		: FTransform::Identity;

	FTransform Result = InRootMotion;
	FVector WarpStep = FVector::ZeroVector;
	if (Target)
	{
		FVector ToTarget = Target->GetActorLocation() - Adapter->GetCurrentTransform().GetLocation();
		ToTarget.Z = 0.0;
		const double TargetDistance = ToTarget.Size();
		if (TargetDistance > UE_KINDA_SMALL_NUMBER)
		{
			const FVector Direction = ToTarget / TargetDistance;
			const double StopDistance = FMath::Max(1.0f, GetApproachRadius(*Owner) + GetApproachRadius(*Target));
			const double AvailableDistance = FMath::Clamp(TargetDistance - StopDistance, 0.0, RemainingTravelDistance);

			// Spend part of the remaining path budget based on this frame's
			// progress through the animation. A moving target can steer the
			// window but cannot replenish the distance it has already spent.
			const double Duration = FMath::Max(EndTime - ActualStartTime, UE_SMALL_NUMBER);
			const double PreviousAlpha = FMath::SmoothStep(0.0, 1.0, (PreviousPosition - ActualStartTime) / Duration);
			const double CurrentAlpha = FMath::SmoothStep(0.0, 1.0, (WindowEndPosition - ActualStartTime) / Duration);
			const double StepFraction = PreviousAlpha < 1.0 ? (CurrentAlpha - PreviousAlpha) / (1.0 - PreviousAlpha) : 0.0;
			const double StepDistance = AvailableDistance * FMath::Clamp(StepFraction, 0.0, 1.0);
			WarpStep = Direction * StepDistance;
			RemainingTravelDistance -= StepDistance;

			CachedTargetTransform.SetRotation(Direction.ToOrientationQuat());
			const FTransform RootDelta = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(Animation.Get(), PreviousPosition, WindowEndPosition);
			const FTransform RootRemaining = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(Animation.Get(), PreviousPosition, EndTime);
			Result.SetRotation(ExtraRootMotion.GetRotation() * WarpRotation(RootDelta, RootRemaining, DeltaSeconds));
		}
	}

	// Rotate-only windows keep the montage's authored translation. Root motion
	// is applied in the actor's local space, so it follows the new facing.
	if (!bWarpTranslation)
	{
		return Result;
	}

	// Set the horizontal root motion in world units even for rotated or
	// scaled meshes. Keep the authored vertical motion and the part of the
	// frame that may fall after the notify window.
	const FVector WorldDelta = Mesh->ConvertLocalRootMotionToWorld(Result).GetTranslation();
	const FTransform MeshToWorld = Mesh->GetComponentTransform();
	FVector WorldCorrection = WarpStep + MeshToWorld.TransformVector(ExtraRootMotion.GetTranslation()) - WorldDelta;
	WorldCorrection.Z = 0.0;
	Result.AddToTranslation(MeshToWorld.InverseTransformVector(WorldCorrection));
	return Result;
}

TSharedPtr<FRootMotionModifierSwapState> URootMotionModifier_AITarget::GetSwapState() const
{
	TSharedPtr<FRootMotionModifierSwapState> Snapshot = MakeShared<FAITargetWarpSwapState>();
	PopulateSwapState(Snapshot);
	return Snapshot;
}

void URootMotionModifier_AITarget::PopulateSwapState(TSharedPtr<FRootMotionModifierSwapState> InSwapState) const
{
	Super::PopulateSwapState(InSwapState);
	StaticCastSharedPtr<FAITargetWarpSwapState>(InSwapState)->RemainingTravelDistance = RemainingTravelDistance;
}

void URootMotionModifier_AITarget::RestoreFromSwapState(TSharedPtr<FRootMotionModifierSwapState> InSwapState)
{
	Super::RestoreFromSwapState(InSwapState);
	RemainingTravelDistance = StaticCastSharedPtr<FAITargetWarpSwapState>(InSwapState)->RemainingTravelDistance;
}
