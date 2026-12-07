#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MuseumStealth.generated.h"
class ACharacter;
class ATVMuseumPhase;
class UPoseableMeshComponent;
class USkeletalMeshComponent;
class UTextRenderComponent;
UENUM(BlueprintType)
enum class ETVStealthState:uint8 { Patrol, Suspicious, Chase, Search, Return };
UCLASS()
class TANVIENPREVIEW_API ATVMuseumStealth : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumStealth();
 UPROPERTY(EditAnywhere,Category="Stealth") ACharacter* Guard=nullptr;
 // One director owns player input/pose; the other directors only control their own guards.
 UPROPERTY(EditAnywhere,Category="Stealth") bool ManagePlayer=true;
 UPROPERTY(EditAnywhere,Category="Stealth") float VerticalTolerance=160;
 UPROPERTY(EditAnywhere,Category="Stealth") TArray<FVector> PatrolPoints;
 UPROPERTY(EditAnywhere,Category="Stealth") float SightRange=1000;
 UPROPERTY(EditAnywhere,Category="Stealth") float SightHalfAngle=55;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") ETVStealthState State=ETVStealthState::Patrol;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") float Awareness=0;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") bool GuardDefeated=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") bool CanSeePlayer=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") bool HeardPlayer=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") FVector LastKnownPosition;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") int32 DetectionCount=0;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") int32 PatrolIndex=1;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Stealth") bool CrouchPoseActive=false;
 UPROPERTY(Transient,VisibleAnywhere,BlueprintReadOnly,Category="Stealth") UPoseableMeshComponent* PoseMesh=nullptr;
 UPROPERTY(VisibleAnywhere,Category="Stealth") UTextRenderComponent* AlertSign;
 UFUNCTION(BlueprintPure,Category="Stealth") FString StateLabel() const;
 virtual void BeginPlay() override;
 virtual void Tick(float D) override;
private:
 TWeakObjectPtr<ACharacter> Hero;
 TWeakObjectPtr<ATVMuseumPhase> Phase;
 bool InputBound=false,Initialized=false,CrouchRequested=false;
 float SuspicionPeak=0;
 float PoseAlpha=0,Clock=0,StateTime=0,Pause=0,LostTime=0,MoveClock=0,NoiseClock=0;
 FVector LastMoveGoal=FVector(1e8);
 void ToggleCrouch();
 void UpdatePlayer(float D);
 void UpdatePose(ACharacter* C,float D);
 void ChangeState(ETVStealthState Next);
 void StopBlueprintChase();
 void StartBlueprintChase(ACharacter* P);
 bool Visible(ACharacter* P) const;
 void MoveGuard(FVector Goal,float Speed);
};
