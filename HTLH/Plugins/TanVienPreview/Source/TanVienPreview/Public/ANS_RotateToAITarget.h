#pragma once

#include "AnimNotifyState_MotionWarping.h"
#include "ANS_RotateToAITarget.generated.h"

/**
 * Turns and advances toward the AI's combat target during a Motion Warping window.
 */
UCLASS(meta=(DisplayName="Rotate To AI Target"))
class TANVIENPREVIEW_API UANS_RotateToAITarget : public UAnimNotifyState_MotionWarping
{
	GENERATED_BODY()

public:
	UANS_RotateToAITarget(const FObjectInitializer& ObjectInitializer);

	/** Blackboard object key used by BP_AI_Monster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rotate To Target")
	FName TargetKey = TEXT("TargetActor");

	/** Maximum horizontal travel in this window, in Unreal units. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rotate To Target",
		meta=(ClampMin="0.0", ClampMax="700.0", UIMin="0.0", UIMax="700.0", Units="cm"))
	float MaxTravelDistance = 700.0f;

	virtual URootMotionModifier* AddRootMotionModifier_Implementation(
		UMotionWarpingComponent* MotionWarpingComp, const UAnimSequenceBase* Animation,
		float StartTime, float EndTime) const override;
	virtual FString GetNotifyName_Implementation() const override;
};
