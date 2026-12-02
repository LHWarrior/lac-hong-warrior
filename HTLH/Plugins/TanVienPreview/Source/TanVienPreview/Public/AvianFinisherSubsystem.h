#pragma once

#include "CoreMinimal.h"
#include "AvianFinisherController.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "AvianFinisherSubsystem.generated.h"

class ACharacter;
class APlayerController;
class UAnimMontage;
class UAnimSequenceBase;
class USpringArmComponent;

/**
 * Replaces BP_LH18's incompatible base-skeleton finisher while the Avian form is active.
 * The existing Blueprint still owns targeting, resource cost and the CanExecute check.
 */
UCLASS()
class TANVIENPREVIEW_API UTVAvianFinisherSubsystem final : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableInEditor() const override { return false; }

	UFUNCTION(BlueprintCallable, Category="LH18|Finisher")
	static bool TryStartAvianDeathblow(ACharacter* Character);

	UFUNCTION(BlueprintCallable, Category="LH18|Finisher", meta=(DisplayName="Play Avian Deathblow"))
	static bool TryStartAvianDeathblowWithController(ACharacter* Character, UTVAvianFinisherController* Controller);

private:
	TWeakObjectPtr<ACharacter> Hero;
	TWeakObjectPtr<ACharacter> Victim;
	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<USpringArmComponent> CameraBoom;

	bool bActive = false;
	bool bPlayedContactReaction = false;
	bool bDamageApplied = false;
	bool bRestoreActorInput = false;
	bool bWasOrientingToMovement = false;
	bool bWasUsingControllerDesiredRotation = false;
	bool bWasUsingControllerYaw = false;
	bool bBoomHadAbsoluteRotation = false;
	bool bBoomUsedPawnControlRotation = false;
	float SequenceTime = 0.f;
	float EndTime = 0.f;
	float PlayRate = 1.f;
	float PushDistance = 125.f;
	float OriginalBoomLength = 0.f;
	FTVAvianFinisherTiming Timing;
	FRotator OriginalHeroRotation = FRotator::ZeroRotator;
	FRotator OriginalControlRotation = FRotator::ZeroRotator;
	FRotator OriginalVictimRotation = FRotator::ZeroRotator;
	FRotator OriginalBoomRelativeRotation = FRotator::ZeroRotator;
	FRotator OriginalBoomAim = FRotator::ZeroRotator;
	uint8 HeroMovementMode = 0;
	uint8 HeroCustomMovementMode = 0;
	uint8 VictimMovementMode = 0;
	uint8 VictimCustomMovementMode = 0;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveMontage;
	UPROPERTY(Transient)
	TObjectPtr<UTVAvianFinisherController> ActiveController;
	FVector PushDirection = FVector::ForwardVector;
	FVector HeroContactLocation = FVector::ZeroVector;
	FVector VictimContactLocation = FVector::ZeroVector;
	TEnumAsByte<ECollisionResponse> HeroPawnResponse = ECR_Block;
	TEnumAsByte<ECollisionResponse> VictimPawnResponse = ECR_Block;

	bool IsAvian(ACharacter* Character) const;
	void WriteFinisherFlag(ACharacter* Character, bool bValue) const;
	ACharacter* ReadFinisherTarget(ACharacter* Character) const;
	bool BeginFinisher(ACharacter* InHero, ACharacter* InVictim, UTVAvianFinisherController* Controller);
	void UpdateFinisher(float DeltaTime);
	void UpdateCamera(float Influence);
	void FinishFinisher(bool bInterrupted);
	void PlayVictimReaction(ACharacter* InVictim, bool bFinalImpact);
	void ApplyFinisherDamage();
	UAnimSequenceBase* LoadVictimSequence(ACharacter* InVictim, bool bFinalImpact) const;
};
