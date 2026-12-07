#pragma once

#include "AnimNotifyState_MotionWarping.h"
#include "ANS_RotateOnlyToAITarget.generated.h"

/**
 * Turns toward the AI's combat target during a Motion Warping window.
 * Unlike Rotate To AI Target, it never moves the character toward the target:
 * the montage's own root motion translation is kept as authored.
 */
UCLASS(meta=(DisplayName="Rotate To AI Target (Rotate Only)"))
class TANVIENPREVIEW_API UANS_RotateOnlyToAITarget : public UAnimNotifyState_MotionWarping
{
	GENERATED_BODY()

public:
	UANS_RotateOnlyToAITarget(const FObjectInitializer& ObjectInitializer);

	/** Blackboard object key used by BP_AI_Monster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rotate To Target")
	FName TargetKey = TEXT("TargetActor");

	virtual URootMotionModifier* AddRootMotionModifier_Implementation(
		UMotionWarpingComponent* MotionWarpingComp, const UAnimSequenceBase* Animation,
		float StartTime, float EndTime) const override;
	virtual FString GetNotifyName_Implementation() const override;
};
