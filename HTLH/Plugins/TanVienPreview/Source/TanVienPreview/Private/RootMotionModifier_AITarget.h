#pragma once

#include "RootMotionModifier.h"
#include "RootMotionModifier_AITarget.generated.h"

/** Runtime state is owned by one Motion Warping component for one window. */
UCLASS()
class URootMotionModifier_AITarget final : public URootMotionModifier_Warp
{
	GENERATED_BODY()

public:
	FName TargetKey = TEXT("TargetActor");
	double RemainingTravelDistance = 0.0;

	virtual void Update(const FMotionWarpingUpdateContext& Context) override;
	virtual FTransform ProcessRootMotion(const FTransform& InRootMotion, float DeltaSeconds) override;
	virtual TSharedPtr<FRootMotionModifierSwapState> GetSwapState() const override;
	virtual void PopulateSwapState(TSharedPtr<FRootMotionModifierSwapState> InSwapState) const override;
	virtual void RestoreFromSwapState(TSharedPtr<FRootMotionModifierSwapState> InSwapState) override;
};
