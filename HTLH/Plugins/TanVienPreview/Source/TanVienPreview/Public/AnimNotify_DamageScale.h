#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AnimNotify_DamageScale.generated.h"

UCLASS()
class TANVIENPREVIEW_API UTVCombatDamageScaleLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Set the character's DmgScale. Target can be Self in a character BP or its AnimBP. */
	UFUNCTION(BlueprintCallable, Category="LH|Combat", meta=(DefaultToSelf="Target"))
	static bool SetMontageDamageScale(UObject* Target, double DamageScale);

	/** Read the character's DmgScale. Returns 1 if the property is unavailable. */
	UFUNCTION(BlueprintPure, Category="LH|Combat", meta=(DefaultToSelf="Target"))
	static double GetMontageDamageScale(UObject* Target);
};

UCLASS(meta=(DisplayName="Set Damage Scale"))
class TANVIENPREVIEW_API UAnimNotify_DamageScale : public UAnimNotify
{
	GENERATED_BODY()

public:
	explicit UAnimNotify_DamageScale(const FObjectInitializer& ObjectInitializer);

	/** Multiplier written to the character's DmgScale when this marker fires. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Damage", meta=(ClampMin="0.0"))
	double DamageScale = 1.0;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;
};
