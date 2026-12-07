#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MuseumWorld.generated.h"
class UProceduralMeshComponent;
class UStaticMeshComponent;
class ATVObjective;
class ATVGate;
class UHierarchicalInstancedStaticMeshComponent;

UCLASS()
class TANVIENPREVIEW_API ATVMuseumFoliage : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumFoliage();
 UFUNCTION(BlueprintCallable,Category="Museum") void FinishPopulation();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UHierarchicalInstancedStaticMeshComponent* Trunks;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UHierarchicalInstancedStaticMeshComponent* Crowns;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UHierarchicalInstancedStaticMeshComponent* Rocks;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UHierarchicalInstancedStaticMeshComponent* Understory;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumTerrain : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumTerrain();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UProceduralMeshComponent* Terrain;
 UFUNCTION(BlueprintPure,Category="Museum") static float SurfaceHeight(float X,float Y);
 UFUNCTION(BlueprintCallable,Category="Museum") void BuildTerrain();
 UPROPERTY(EditAnywhere,Category="Museum") TArray<FVector4> SurfaceCutouts;
 virtual void OnConstruction(const FTransform& Transform) override;
};

UCLASS()
class TANVIENPREVIEW_API ATVMuseumBridge : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumBridge();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UStaticMeshComponent* Deck;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UStaticMeshComponent* LeftRail;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") UStaticMeshComponent* RightRail;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") ATVObjective* Control=nullptr;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") ATVGate* GateControl=nullptr;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") float Length=1200;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") float Width=500;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") float ClosedPitch=-80;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Museum") float FinalPitch=0;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Museum") bool IsLowered=false;
 virtual void OnConstruction(const FTransform& Transform) override;
 virtual void Tick(float D) override;
private:float Progress=0;
};

