// AnimNotifyState_FaceTarget.cpp

#include "AnimNotifyState_FaceTarget.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

void UAnimNotifyState_FaceTarget::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!MeshComp)
	{
		return;
	}

	APawn* OwnerPawn = Cast<APawn>(MeshComp->GetOwner());
	if (!OwnerPawn)
	{
		return; // Preview trong editor hoặc owner không phải Pawn
	}

	const UWorld* World = OwnerPawn->GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return; // Không xoay actor preview trong Montage editor
	}

	AActor* Target = FindTarget(OwnerPawn);
	if (!Target || Target == OwnerPawn)
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - OwnerPawn->GetActorLocation();
	ToTarget.Z = 0.f;
	if (ToTarget.IsNearlyZero())
	{
		return;
	}

	const FRotator Current = OwnerPawn->GetActorRotation();
	const FRotator Goal(Current.Pitch, ToTarget.Rotation().Yaw, Current.Roll);

	FRotator NewRot = (InterpSpeed > 0.f)
		? FMath::RInterpTo(Current, Goal, FrameDeltaTime, InterpSpeed)
		: Goal;

	if (MaxTurnRateDegPerSec > 0.f)
	{
		const float MaxStep = MaxTurnRateDegPerSec * FrameDeltaTime;
		const float Delta = FMath::Clamp(FMath::FindDeltaAngleDegrees(Current.Yaw, NewRot.Yaw), -MaxStep, MaxStep);
		NewRot.Yaw = Current.Yaw + Delta;
	}

	NewRot.Pitch = Current.Pitch;
	NewRot.Roll = Current.Roll;
	OwnerPawn->SetActorRotation(NewRot);
}

AActor* UAnimNotifyState_FaceTarget::FindTarget(APawn* OwnerPawn) const
{
	if (const AAIController* AI = Cast<AAIController>(OwnerPawn->GetController()))
	{
		// 1) AI đang Focus vào ai thì quay về người đó
		if (AActor* FocusActor = AI->GetFocusActor())
		{
			return FocusActor;
		}

		// 2) Target trên Blackboard (nếu có key)
		if (!BlackboardTargetKey.IsNone())
		{
			if (const UBlackboardComponent* BB = AI->GetBlackboardComponent())
			{
				if (BB->GetKeyID(BlackboardTargetKey) != FBlackboard::InvalidKey)
				{
					if (AActor* BBTarget = Cast<AActor>(BB->GetValueAsObject(BlackboardTargetKey)))
					{
						return BBTarget;
					}
				}
			}
		}
	}

	// 3) Fallback: người chơi
	return bFallbackToPlayer ? UGameplayStatics::GetPlayerPawn(OwnerPawn, 0) : nullptr;
}

FString UAnimNotifyState_FaceTarget::GetNotifyName_Implementation() const
{
	return TEXT("Face Target");
}
