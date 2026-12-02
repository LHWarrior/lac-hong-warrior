#include "ANS_RotateToAITarget.h"

#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "MotionWarpingComponent.h"
#include "RootMotionModifier_AITarget.h"

UANS_RotateToAITarget::UANS_RotateToAITarget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsNativeBranchingPoint = false;

	if (URootMotionModifier_Warp* Warp = Cast<URootMotionModifier_Warp>(RootMotionModifier))
	{
		Warp->WarpTargetName = TEXT("Target");
		Warp->WarpPointAnimProvider = EWarpPointAnimProvider::None;
		Warp->bWarpTranslation = true;
		Warp->bIgnoreZAxis = true;
		Warp->bWarpRotation = true;
		Warp->RotationType = EMotionWarpRotationType::Facing;
		Warp->RotationMethod = EMotionWarpRotationMethod::SlerpWithClampedRate;
		Warp->WarpMaxRotationRate = 540.0f;
	}
}

URootMotionModifier* UANS_RotateToAITarget::AddRootMotionModifier_Implementation(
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

	// Saved notify instances can still have a rotation-only Skew Warp template.
	// Use the new modifier for every playback, while preserving rotation tuning.
	URootMotionModifier_AITarget* Modifier = NewObject<URootMotionModifier_AITarget>(MotionWarpingComp);
	Modifier->Animation = Animation;
	Modifier->StartTime = StartTime;
	Modifier->EndTime = EndTime;
	Modifier->TargetKey = TargetKey;
	Modifier->RemainingTravelDistance = FMath::Clamp(MaxTravelDistance, 0.0f, 700.0f);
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

FString UANS_RotateToAITarget::GetNotifyName_Implementation() const
{
	return TEXT("Rotate To AI Target");
}
