#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MuseumPhase.generated.h"
class ATVGate;
class ACharacter;
class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;

UCLASS()
class TANVIENPREVIEW_API ATVMuseumPhase : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumPhase();
 UPROPERTY(EditAnywhere,Category="Story") FVector CollapseCenter=FVector(-5350,-650,0);
 UPROPERTY(EditAnywhere,Category="Story") FVector CollapseHalfSize=FVector(240,240,200);
 UPROPERTY(EditAnywhere,Category="Story") FVector CaveRespawn=FVector(-5350,-650,-790);
 UPROPERTY(EditAnywhere,Category="Story") ATVGate* ReturnDoor=nullptr;
 UPROPERTY(EditAnywhere,Category="Story") ATVGate* OfficeDoor=nullptr;
 UPROPERTY(EditAnywhere,Category="Story") FVector ReturnRespawn=FVector(-5400,800,110);
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Story") bool EarthquakeOccurred=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Story") bool ReturnedFromCave=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Story") bool SawLockedDoor=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Story") bool CaveEventSeen=false;
 UPROPERTY(EditAnywhere,Category="Story") FVector SealLocation=FVector(-7900,-2000,-1000);
 UFUNCTION(BlueprintCallable,Category="Story") void TriggerEarthquake();
 UFUNCTION(BlueprintCallable,Category="Story") void ForceAfterForQA();
 UFUNCTION(BlueprintCallable,Category="Story") void RefreshMonsterState();
 virtual void BeginPlay() override;
 virtual void Tick(float D) override;
private:
 void SetLayer(FName Tag,bool Visible);
 void SetMonsters(bool Visible);
 float Time=0,QuakeTime=-1;bool FreezeRefreshed=false,ForcedQA=false;
 TArray<TWeakObjectPtr<ACharacter>> Monsters;
 TArray<TWeakObjectPtr<AActor>> Panels;TArray<FVector> PanelStarts;FRotator SavedView;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumCave : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumCave();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Cave") UProceduralMeshComponent* Shell;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Cave") UHierarchicalInstancedStaticMeshComponent* Rocks;
 UPROPERTY(EditAnywhere,Category="Cave") TArray<FVector> FloorPath;
 UPROPERTY(EditAnywhere,Category="Cave") TArray<float> HalfWidths;
 UPROPERTY(EditAnywhere,Category="Cave") TArray<float> Heights;
 UPROPERTY(EditAnywhere,Category="Cave") TArray<FVector4> CeilingOpenings;
 UFUNCTION(BlueprintCallable,Category="Cave") void BuildCave();
 virtual void OnConstruction(const FTransform& T) override;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumIntroQA : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumIntroQA();
 UPROPERTY(EditAnywhere,Category="QA") TArray<FVector> BeforeRoute;
 UPROPERTY(EditAnywhere,Category="QA") TArray<FVector> CaveRoute;
 UPROPERTY(EditAnywhere,Category="QA") TArray<FVector> ReturnRoute;
 virtual void Tick(float D) override;
private:float Time=0,Since=0;int Stage=0,Index=0;FVector Previous;int Jumps=0;bool InitialSceneCaptured=false;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumEnemyZone : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumEnemyZone();
 UPROPERTY(EditAnywhere,Category="Encounter") TArray<ACharacter*> Enemies;
 UPROPERTY(EditAnywhere,Category="Encounter") FVector HalfSize=FVector(1500,1500,200);
 UPROPERTY(EditAnywhere,Category="Encounter") int32 RequiredStage=0;
 UPROPERTY(VisibleAnywhere,Category="Encounter") bool Activated=false;
 virtual void Tick(float D) override;
};
