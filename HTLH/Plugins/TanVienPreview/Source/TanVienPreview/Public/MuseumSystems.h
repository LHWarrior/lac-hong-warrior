#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/HUD.h"
#include "MuseumSystems.generated.h"
class ATVObjective;
class ATVGate;
class ATVKey;
class ATVGameMode;
class UAnimSequence;
class UAnimInstance;
class UStaticMeshComponent;
class UTextRenderComponent;
class APawn;

UCLASS()
class TANVIENPREVIEW_API ATVMuseumLift : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumLift();
 UPROPERTY(VisibleAnywhere,Category="Lift") UStaticMeshComponent* Platform;
 UPROPERTY(VisibleAnywhere,Category="Lift") UStaticMeshComponent* BottomGate;
 UPROPERTY(VisibleAnywhere,Category="Lift") UStaticMeshComponent* TopGate;
 UPROPERTY(VisibleAnywhere,Category="Lift") UStaticMeshComponent* RearGate;
 UPROPERTY(EditAnywhere,Category="Lift") bool RearGroundAccess=false;
 UPROPERTY(EditAnywhere,Category="Lift") float TravelHeight=1200;
 UPROPERTY(EditAnywhere,Category="Lift") float Duration=7;
 UPROPERTY(EditAnywhere,Category="Lift") int32 RequiredStage=2;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Lift") bool IsMoving=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Lift") float CurrentHeight=0;
 UFUNCTION(BlueprintCallable,Category="Lift") FVector InteractionPoint(FVector Position) const;
 UFUNCTION(BlueprintCallable,Category="Lift") bool RequestRide(APlayerController* PC);
 virtual void Tick(float D) override;
 virtual void OnConstruction(const FTransform& T) override;
private:
 float FromHeight=0,ToHeight=0,Elapsed=0;
 TWeakObjectPtr<APawn> Rider;TWeakObjectPtr<APlayerController> RiderPC;FVector RiderStart;
 void UpdateCar();
};

UCLASS(Blueprintable)
class TANVIENPREVIEW_API ATVMuseumLadder : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumLadder();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UStaticMeshComponent* Hatch;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ladder") FVector BottomStand;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ladder") FVector TopStand;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ladder") int32 RequiredStage=2;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ladder") float Duration=4;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Ladder") UAnimSequence* ClimbAnimation=nullptr;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Ladder") bool IsClimbing=false;
 UFUNCTION(BlueprintCallable,Category="Ladder") bool StartClimb(APlayerController* PC);
 virtual void Tick(float DeltaSeconds) override;
private:
 TWeakObjectPtr<APawn> Rider;
 TWeakObjectPtr<APlayerController> RiderPC;
 UPROPERTY(Transient) TSubclassOf<UAnimInstance> PreviousAnimClass;
 FVector From,To,HatchClosedLocation;float Elapsed=0;bool ChangedAnimation=false;
};

UCLASS(Blueprintable)
class TANVIENPREVIEW_API ATVMuseumEncounter : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumEncounter();
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Encounter") AActor* Enemy=nullptr;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Encounter") int32 RequiredStage=2;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Encounter") int32 CompletesStage=3;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Encounter") ATVObjective* Awakening=nullptr;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Encounter") bool RespawnSecondPhase=true;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Encounter") bool Completed=false;
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
private:
 UPROPERTY(Transient) TSubclassOf<AActor> EnemyClass;
 TArray<TWeakObjectPtr<ACharacter>> ReferenceActors;
 void InitializeMapReferences();
 FTransform EnemyStart;float InitialPlayerHealth=0;bool SecondPhase=false;bool SeenAlive=false;bool PreparedStats=false;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumCheckpoint : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumCheckpoint();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UStaticMeshComponent* Marker;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UTextRenderComponent* Sign;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") int32 RequiredStage=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") FVector RespawnLocation;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumSession : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumSession();
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") TSubclassOf<APawn> QuanClass;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") TSubclassOf<APawn> LacHongClass;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") FVector ActiveSpawn=FVector(-550,-4300,110);
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") ATVMuseumCheckpoint* ActiveCheckpoint=nullptr;
 virtual void Tick(float D) override;
 UFUNCTION(BlueprintCallable,Category="Museum") bool ActivateCheckpoint(ATVMuseumCheckpoint* Point);
private:bool SeenPawn=false;float DeathDelay=-1;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumHUD : public AHUD {
 GENERATED_BODY()
public: virtual void DrawHUD() override;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumQA : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumQA();
 UPROPERTY(EditAnywhere,Category="QA") ATVGate* TechnicalDoor=nullptr;
 UPROPERTY(EditAnywhere,Category="QA") ATVGate* ReturnDoor=nullptr;
 UPROPERTY(EditAnywhere,Category="QA") ATVGate* ExitDoor=nullptr;
 UPROPERTY(EditAnywhere,Category="QA") ATVKey* Key=nullptr;
 UPROPERTY(EditAnywhere,Category="QA") TArray<ATVObjective*> Objectives;
 UPROPERTY(EditAnywhere,Category="QA") ATVMuseumLadder* Ladder=nullptr;
 UPROPERTY(EditAnywhere,Category="QA") ATVMuseumEncounter* Ant=nullptr;
 UPROPERTY(EditAnywhere,Category="QA") ATVMuseumEncounter* Cobra=nullptr;
 virtual void Tick(float DeltaSeconds) override;
private: float Time=0;int32 Step=0;FVector WalkStart;
};


