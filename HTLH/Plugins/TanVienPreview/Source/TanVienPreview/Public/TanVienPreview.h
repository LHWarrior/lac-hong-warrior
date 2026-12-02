#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TanVienPreview.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UTextRenderComponent;
UCLASS()
class TANVIENPREVIEW_API UTVEditorTools : public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Testing") static bool StartMuseumPIE();
 UFUNCTION(BlueprintCallable, Category="Testing") static void MuseumQAInteract(APlayerController* PC,bool Pressed);
 UFUNCTION(BlueprintCallable, Category="Testing") static void MuseumQAKey(APlayerController* PC,FName Key,bool Pressed);
 UFUNCTION(BlueprintCallable, Category="Testing") static bool MuseumQASetHP(AActor* Actor,float Value);
 UFUNCTION(BlueprintCallable, Category="Testing") static void MuseumQAWalk(APlayerController* PC,FVector Destination);
 UFUNCTION(BlueprintCallable, Category="Testing") static FString MuseumQAState(UObject* Object);
 UFUNCTION(BlueprintCallable, Category="Testing") static FString MuseumQABlueprintGraph(UObject* BlueprintAsset);
 UFUNCTION(BlueprintCallable, Category="Testing") static int32 RepairLHFormInput(UObject* BlueprintAsset);
 UFUNCTION(BlueprintCallable, Category="Navigation",meta=(WorldContext="WorldContext")) static AActor* CreateNavigationBounds(UObject* WorldContext,FVector Center,FVector HalfSize);
};

UCLASS(Blueprintable)
class TANVIENPREVIEW_API ATVGate : public AActor {
 GENERATED_BODY()
public:
 ATVGate();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") UStaticMeshComponent* Panel;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") UTextRenderComponent* Sign;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") bool NeedsKey=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") bool BackSideOnly=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") FVector UnlockSide=FVector(1,0,0);
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") FString GateName=TEXT("Gate");
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") float LiftHeight=380.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") int32 RequiredStage=0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") bool SwingDoor=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate") float SwingAngle=95.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gate") bool IsOpen=false;
 UFUNCTION(BlueprintCallable, Category="Gate") bool CanOpenFrom(FVector Position, bool HasKey) const;
 UFUNCTION(BlueprintCallable, Category="Gate") FString RequestOpen(FVector Position, bool HasKey);
 UFUNCTION(BlueprintCallable, Category="Gate") void AdvanceGate(float DeltaSeconds);
 UFUNCTION(BlueprintCallable, Category="Gate") void CloseGate();
 virtual void Tick(float DeltaSeconds) override;
 virtual void OnConstruction(const FTransform& Transform) override;
private:
 float Lift=0.f;
};

UCLASS(Blueprintable)
class TANVIENPREVIEW_API ATVKey : public AActor {
 GENERATED_BODY()
public:
 ATVKey();
 UPROPERTY(VisibleAnywhere, Category="Preview") UStaticMeshComponent* KeyMesh;
};

UCLASS(Blueprintable)
class TANVIENPREVIEW_API ATVObjective : public AActor {
 GENERATED_BODY()
public:
 ATVObjective();
 UPROPERTY(VisibleAnywhere, Category="Objective") UStaticMeshComponent* Marker;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") FString ObjectiveName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") int32 RequiredStage=1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") int32 CompletesStage=2;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") TSubclassOf<APawn> TransformPawnClass;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") bool RequiresAwakening=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Objective") bool IsCompleted=false;
};

UCLASS(Blueprintable)
class TANVIENPREVIEW_API ATVProgressRegion : public AActor {
 GENERATED_BODY()
public:
 ATVProgressRegion();
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Progress") FVector HalfSize=FVector(500);
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Progress") int32 RequiredStage=1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Progress") FVector SafeReturn=FVector(0,0,110);
};

UCLASS()
class TANVIENPREVIEW_API ATVWalker : public ACharacter {
 GENERATED_BODY()
public:
 ATVWalker();
 UPROPERTY(VisibleAnywhere, Category="Preview") USpringArmComponent* Boom;
 UPROPERTY(VisibleAnywhere, Category="Preview") UCameraComponent* Camera;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") bool HasTechKey=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") FString Prompt;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") FString Feedback;
 virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
 virtual void Tick(float DeltaSeconds) override;
 void Interact();
 void Forward(float V); void Backward(float V); void Right(float V); void Left(float V);
 void Turn(float V); void Look(float V); void StartCrouch(); void EndCrouch();
private:
 TWeakObjectPtr<AActor> Focus;
 float MessageTime=0.f;
 float QATime=0.f;
 int32 QAStage=0;
 FVector SpawnPoint;
 virtual void BeginPlay() override;
};

UCLASS()
class TANVIENPREVIEW_API ATVHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};

UCLASS()
class TANVIENPREVIEW_API ATVGameMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ATVGameMode();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Progress") int32 ProgressStage=0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Progress") bool HasAwakened=false;
 UFUNCTION(BlueprintCallable, Category="Progress") bool ActivateObjective(ATVObjective* Objective, APlayerController* PC);
 virtual void Tick(float DeltaSeconds) override;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") bool HasTechKey=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") FString Prompt;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preview") FString Feedback;
private:
 float FeedbackTime=0;
 float InputQATime=0;
 int32 InputQAStage=0;
 FVector InputQAStart;
};

