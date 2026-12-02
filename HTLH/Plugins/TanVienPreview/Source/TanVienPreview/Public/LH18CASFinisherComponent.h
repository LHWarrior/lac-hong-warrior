#pragma once

#include "Components/ActorComponent.h"
#include "LH18CASFinisherComponent.generated.h"

class ACharacter;
class APlayerController;
class UAnimMontage;
class UContextualAnimSceneActorComponent;
class UContextualAnimSceneAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLH18CASFinisherNotify, AActor*, Target, FName, NotifyName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLH18CASFinisherEnded, AActor*, Target, bool, bInterrupted);

/** Boots the chosen CAS and forwards its lifecycle to BP_LH18. */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class TANVIENPREVIEW_API ULH18CASFinisherComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Handled is true for Avian. Started reports whether the chosen CAS could bind and play. */
	UFUNCTION(BlueprintCallable, Category="LH18|Finisher", meta=(DisplayName="Play Avian CAS Finisher", ReturnDisplayName="Handled", AdvancedDisplay="StartSection"))
	static bool PlayAvianCASFinisher(ACharacter* Character, AActor* Target, UContextualAnimSceneAsset* SceneAsset,
		bool& bStarted, ULH18CASFinisherComponent*& Finisher, FName StartSection = NAME_None);

	/** Broadcast for the primary role's Montage Notify markers. */
	UPROPERTY(BlueprintAssignable, Category="LH18|Finisher")
	FLH18CASFinisherNotify OnCASFinisherNotify;

	UPROPERTY(BlueprintAssignable, Category="LH18|Finisher")
	FLH18CASFinisherEnded OnCASFinisherEnded;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool StartFinisher(AActor* Target, UContextualAnimSceneAsset* SceneAsset, FName StartSection);
	void FinishFinisher(bool bInterrupted);

	UFUNCTION()
	void HandleNotify(UContextualAnimSceneActorComponent* Component, FName NotifyName);
	UFUNCTION()
	void HandleBlendOut(UContextualAnimSceneActorComponent* Component, UAnimMontage* Montage, bool bInterrupted);
	UFUNCTION()
	void HandleLeftScene(UContextualAnimSceneActorComponent* Component);

	TWeakObjectPtr<UContextualAnimSceneActorComponent> PrimaryComponent;
	TWeakObjectPtr<UContextualAnimSceneActorComponent> TargetComponent;
	TWeakObjectPtr<AActor> ActiveTarget;
	TWeakObjectPtr<APlayerController> InputController;
	bool bActive = false;
	bool bStarting = false;
	bool bWasInterrupted = false;
};
