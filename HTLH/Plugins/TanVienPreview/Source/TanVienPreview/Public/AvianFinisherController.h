#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "AvianFinisherController.generated.h"

class UAnimSequence;

USTRUCT(BlueprintType)
struct FTVAvianFinisherTiming
{
	GENERATED_BODY()

	/** First blade contact and start of the push, in seconds on the Avian clip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Timing", meta=(ClampMin="0"))
	float Contact = 15.f / 30.f;

	/** End of the push, in seconds on the Avian clip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Timing", meta=(ClampMin="0"))
	float PushEnd = 36.f / 30.f;

	/** Final hit and defeat, in seconds on the Avian clip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Timing", meta=(ClampMin="0"))
	float FinalImpact = 50.f / 30.f;

	/** Start of the turn back to the original facing and camera handoff. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Timing", meta=(ClampMin="0"))
	float Recovery = 56.f / 30.f;
};

USTRUCT(BlueprintType)
struct FTVAvianFinisherReaction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reaction")
	TObjectPtr<UAnimSequence> Contact;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reaction")
	TObjectPtr<UAnimSequence> FinalImpact;
};

/** Editor-facing settings for the LH18 Avian finisher played by BP_LH18. */
UCLASS(BlueprintType)
class TANVIENPREVIEW_API UTVAvianFinisherController : public UDataAsset
{
	GENERATED_BODY()

public:
	/** In-place Avian clip. The finisher returns control at the end of this clip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Avian")
	TObjectPtr<UAnimSequence> AvianAnimation;

	/** Scales the clip and all four timing markers together. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Avian", meta=(ClampMin="0.1", ClampMax="4.0"))
	float PlayRate = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Timing", meta=(ShowOnlyInnerProperties))
	FTVAvianFinisherTiming Timing;

	/** Capsule spacing in centimeters at the start of the finisher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Push", meta=(ClampMin="1", ForceUnits="cm"))
	float StartingDistance = 108.f;

	/** Total shove distance in centimeters. World collision can shorten it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Push", meta=(ClampMin="0", ForceUnits="cm"))
	float PushDistance = 125.f;

	/** Optional curve from 0 to 1 across the push. Empty uses the original eased push. */
	UPROPERTY(EditAnywhere, Category="Push")
	FRuntimeFloatCurve PushProgress;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Victim Reactions")
	FTVAvianFinisherReaction Cobra;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Victim Reactions")
	FTVAvianFinisherReaction Ghoul;

	/** Offset from the player's incoming yaw in degrees. Curve X is clip time in seconds. */
	UPROPERTY(EditAnywhere, Category="Camera")
	FRuntimeFloatCurve YawOffset;

	/** Offset from the player's incoming pitch in degrees. Curve X is clip time in seconds. */
	UPROPERTY(EditAnywhere, Category="Camera")
	FRuntimeFloatCurve PitchOffset;

	/** Additive spring-arm length in centimeters. Curve X is clip time in seconds. */
	UPROPERTY(EditAnywhere, Category="Camera")
	FRuntimeFloatCurve ZoomOffset;
};
