#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LHForms.generated.h"
class USkeletalMesh;
class UAnimInstance;
class APlayerController;
class ACharacter;
class UAnimMontage;
class UCharacterMovementComponent;
UCLASS()
class TANVIENPREVIEW_API UTVLHInputLibrary : public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintPure,Category="LH Input",meta=(DefaultToSelf="Character")) static bool IsLHCharacterFalling(ACharacter* Character);
 UFUNCTION(BlueprintCallable,Category="LH Input",meta=(DefaultToSelf="Character")) static void SetLHUpperBodyBlend(ACharacter* Character,float Weight);
};
UENUM(BlueprintType)
enum class ETVLHForm : uint8 { Avian, Elephant, Rooster, Horse };
USTRUCT(BlueprintType)
struct FTVLHFormDefinition {
 GENERATED_BODY()
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LH Forms") USkeletalMesh* Mesh=nullptr;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LH Forms") TSubclassOf<UAnimInstance> Animation;
};
// Changes presentation on the existing hero so combat stats, inventory, possession and story survive.
UCLASS(ClassGroup=(LacHong),meta=(BlueprintSpawnableComponent))
class TANVIENPREVIEW_API UTVLHFormsComponent : public UActorComponent {
 GENERATED_BODY()
public:
 UTVLHFormsComponent();
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LH Forms") TArray<FTVLHFormDefinition> Forms;
 // Read weapon overrides from the form BP, so edits in its Components panel also apply when switching in game.
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LH Forms") TArray<TSoftClassPtr<ACharacter>> FormBlueprints;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LH Forms") ETVLHForm InitialForm=ETVLHForm::Horse;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="LH Forms") ETVLHForm CurrentForm=ETVLHForm::Horse;
 UFUNCTION(BlueprintCallable,Category="LH Forms") bool SelectForm(ETVLHForm Form);
 // Seconds the hero must wait between form switches. Each switch calls FC_FormSwitchAttack(int Form) on the owner if it exists.
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LH Forms") float SwitchCooldown=5.f;
 UFUNCTION(BlueprintPure,Category="LH Forms") float GetSwitchCooldownRemaining() const;
 // Effective cooldown after LH buffs (Form Switch Cooldown stat).
 UFUNCTION(BlueprintPure,Category="LH Forms") float GetEffectiveSwitchCooldown() const;
 UFUNCTION(BlueprintCallable,Category="LH Forms") void ReduceSwitchCooldown(float Seconds);
 UFUNCTION(BlueprintCallable,Category="LH Forms") void ResetSwitchCooldown();
 // Dodge moves toward the held movement direction instead of the animation's own direction (facing is kept).
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="LH Forms|Dodge") bool bDodgeFollowsInput=true;
 // Called automatically when BP_StatsComponent.IsDodge turns on; can also be called from Blueprint after playing any montage.
 UFUNCTION(BlueprintCallable,Category="LH Forms|Dodge") void BeginDodgeRedirect(UAnimMontage* Montage);
 virtual void TickComponent(float D,ELevelTick Tick,FActorComponentTickFunction* Fn) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
 bool Initialized=false;
 float Age=0;
 float LastSwitchTime=-1000.f;
 FVector DodgeDir=FVector::ZeroVector;
 TWeakObjectPtr<UAnimMontage> DodgeMontage;
 bool bRootMotionBound=false;
 bool bWasDodging=false;
 FTransform RedirectRootMotion(const FTransform& InRootMotion,UCharacterMovementComponent* Movement,float DeltaSeconds);
 bool ReadIsDodge(ACharacter* Character) const;
 void ApplyWeapon(ETVLHForm Form,ACharacter* Character);
 void ApplyHitboxes(ETVLHForm Form,ACharacter* Character);
};
