#include "ANS_RotateOnlyToAITarget.h"

#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "MotionWarpingComponent.h"
#include "RootMotionModifier_AITarget.h"

UANS_RotateOnlyToAITarget::UANS_RotateOnlyToAITarget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsNativeBranchingPoint = false;

	if (URootMotionModifier_Warp* Warp = Cast<URootMotionModifier_Warp>(RootMotionModifier))
	{
		Warp->WarpTargetName = TEXT("Target");
		Warp->WarpPointAnimProvider = EWarpPointAnimProvider::None;
		Warp->bWarpTranslation = false;
		Warp->bIgnoreZAxis = true;
		Warp->bWarpRotation = true;
		Warp->RotationType = EMotionWarpRotationType::Facing;
		Warp->RotationMethod = EMotionWarpRotationMethod::SlerpWithClampedRate;
		Warp->WarpMaxRotationRate = 540.0f;
	}
}

URootMotionModifier* UANS_RotateOnlyToAITarget::AddRootMotionModifier_Implementation(
	UMotionWarpingComponent* MotionWarpingComp, const UAnimSequenceBase* Animation,
	float StartTime, float EndTime) const
{
	if (!MotionWarpingComp || !Animation || EndTime <= StartTime)
	{
		return nullptr;
	}
	const APawn* Pawn = Cast<APawn>(MotionWarpingComp->GetOwner());
	if (!Pawn || !Cast<AAIController>(Pawn->GetController()))
	{
		return nullptr;
	}

	// Same AI target resolution and rotation as Rotate To AI Target, but with
	// translation warping off so the montage's root motion moves the character.
	URootMotionModifier_AITarget* Modifier = NewObject<URootMotionModifier_AITarget>(MotionWarpingComp);
	Modifier->Animation = Animation;
	Modifier->StartTime = StartTime;
	Modifier->EndTime = EndTime;
	Modifier->TargetKey = TargetKey;
	Modifier->bWarpTranslation = false;
	Modifier->RemainingTravelDistance = 0.0;
	Modifier->RotationType = EMotionWarpRotationType::Default;
	Modifier->RotationMethod = EMotionWarpRotationMethod::SlerpWithClampedRate;
	Modifier->WarpMaxRotationRate = 540.0f;
	if (const URootMotionModifier_Warp* Config = Cast<URootMotionModifier_Warp>(RootMotionModifier))
	{
		Modifier->RotationMethod = Config->RotationMethod;
		Modifier->WarpMaxRotationRate = Config->WarpMaxRotationRate;
		Modifier->WarpRotationTimeMultiplier = Config->WarpRotationTimeMultiplier;
		Modifier->AdditionalRotationOffset = Config->AdditionalRotationOffset;
	}
	MotionWarpingComp->AddModifier(Modifier);
	return Modifier;
}

FString UANS_RotateOnlyToAITarget::GetNotifyName_Implementation() const
{
	return TEXT("Rotate To AI Target (Rotate Only)");
}
