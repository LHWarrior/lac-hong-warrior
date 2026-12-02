#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MuseumCampusQA.generated.h"
UCLASS()
class TANVIENPREVIEW_API ATVMuseumCampusQA : public AActor {
 GENERATED_BODY()
public:
 ATVMuseumCampusQA();
 UPROPERTY(EditAnywhere,Category="QA") TArray<FVector> Route;
 UPROPERTY(EditAnywhere,Category="QA") TArray<FString> Labels;
 UPROPERTY(EditAnywhere,Category="QA") FVector LookTarget=FVector(1500,500,400);
 virtual void Tick(float D) override;
private:float Time=0,WaypointTime=0;int Index=-1;bool Prepared=false,Finishing=false;FVector Previous;int Jumps=0;
};
