#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "InputCoreTypes.h"
#include "LHBuffTypes.h"
#include "LHBuffComponent.generated.h"

class ULHBuffDefinition;
class ULHTalismanDefinition;
class ULHQuickItemDefinition;
class ULHSkillTreeDefinition;
class UInputComponent;
class APlayerController;
class FNumericProperty;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLHOnBuffsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLHOnBuffApplied, ULHBuffDefinition*, Buff, int32, Stacks);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLHOnBuffRemoved, ULHBuffDefinition*, Buff);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLHOnBuffEvent, FName, EventName, float, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLHOnQuickItemUsed, int32, SlotIndex, ULHQuickItemDefinition*, Item);

// Last value pushed into an owner property and the base it was derived from.
struct FLHTrackedValue { double Base = 0.0; double Written = 0.0; bool bValid = false; };

// Owns every buff source of the hero (talismans, skill tree, quick items, timed buffs), computes final stats
// and pushes them into BP_StatsComponent / BP_FormCombat / CharacterMovement each tick.
UCLASS(ClassGroup=(LacHong), meta=(BlueprintSpawnableComponent))
class TANVIENPREVIEW_API ULHBuffComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	ULHBuffComponent();

	// ---------- Talismans ----------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LH Buffs|Talisman", meta=(ClampMin="0")) int32 TalismanSlots = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LH Buffs|Talisman") TArray<TObjectPtr<ULHTalismanDefinition>> OwnedTalismans;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LH Buffs|Talisman") TArray<TObjectPtr<ULHTalismanDefinition>> EquippedTalismans;
	// When false, EquipTalisman also works for talismans not in OwnedTalismans (handy while testing).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LH Buffs|Talisman") bool bRequireOwnership = false;

	// ---------- Skill tree ----------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LH Buffs|Skill Tree") TObjectPtr<ULHSkillTreeDefinition> SkillTree = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LH Buffs|Skill Tree", meta=(ClampMin="0")) int32 SkillPoints = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LH Buffs|Skill Tree") TMap<FName, int32> SkillRanks;

	// ---------- Quick items ----------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LH Buffs|Quick Items") TArray<FLHQuickItemSlot> QuickItems;
	// Optional keys, one per quick slot (e.g. Z, X, C). Leave empty to call UseQuickItem from your own input.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LH Buffs|Quick Items") TArray<FKey> QuickItemKeys;

	// ---------- Runtime ----------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LH Buffs") TArray<FLHActiveBuff> ActiveBuffs;
	// Switching through all 4 forms inside this window fires the All 4 Forms Cycled trigger.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LH Buffs|Forms", meta=(ClampMin="1")) float FormCycleWindow = 20.f;
	// Push final stats into BP_StatsComponent.MaxStat, StaminaRegenRate, BP_FormCombat windows and MaxWalkSpeed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LH Buffs") bool bApplyToOwnerStats = true;

	UPROPERTY(BlueprintAssignable, Category="LH Buffs") FLHOnBuffsChanged OnBuffsChanged;
	UPROPERTY(BlueprintAssignable, Category="LH Buffs") FLHOnBuffApplied OnBuffApplied;
	UPROPERTY(BlueprintAssignable, Category="LH Buffs") FLHOnBuffRemoved OnBuffRemoved;
	// FireEvent actions land here: play VFX, spawn projectiles, show text...
	UPROPERTY(BlueprintAssignable, Category="LH Buffs") FLHOnBuffEvent OnBuffEvent;
	UPROPERTY(BlueprintAssignable, Category="LH Buffs") FLHOnQuickItemUsed OnQuickItemUsed;

	// Talismans
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Talisman") bool CanEquipTalisman(ULHTalismanDefinition* Talisman, FText& OutReason) const;
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Talisman") bool EquipTalisman(ULHTalismanDefinition* Talisman);
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Talisman") bool UnequipTalisman(ULHTalismanDefinition* Talisman);
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Talisman") void AddOwnedTalisman(ULHTalismanDefinition* Talisman);
	UFUNCTION(BlueprintPure, Category="LH Buffs|Talisman") int32 GetUsedTalismanSlots() const;

	// Skill tree
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Skill Tree") bool CanUnlockSkillNode(FName NodeId, FText& OutReason) const;
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Skill Tree") bool UnlockSkillNode(FName NodeId);
	UFUNCTION(BlueprintPure, Category="LH Buffs|Skill Tree") int32 GetSkillRank(FName NodeId) const;
	// Refunds every spent point.
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Skill Tree") void ResetSkillTree();

	// Quick items
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Quick Items") bool UseQuickItem(int32 SlotIndex);
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Quick Items") void RefillQuickItems(bool bSavePointOnly = true);
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Quick Items") void SetQuickItem(int32 SlotIndex, ULHQuickItemDefinition* Item);
	UFUNCTION(BlueprintPure, Category="LH Buffs|Quick Items") int32 GetQuickItemMaxCharges(int32 SlotIndex) const;

	// Timed buffs
	UFUNCTION(BlueprintCallable, Category="LH Buffs") void ApplyBuff(ULHBuffDefinition* Buff, int32 Stacks = 1);
	UFUNCTION(BlueprintCallable, Category="LH Buffs") void RemoveBuff(ULHBuffDefinition* Buff, bool bAllStacks = true);
	UFUNCTION(BlueprintPure, Category="LH Buffs") int32 GetBuffStacks(ULHBuffDefinition* Buff) const;

	// Stats. Form: 0 Avian, 1 Elephant, 2 Rooster, 3 Horse.
	UFUNCTION(BlueprintPure, Category="LH Buffs") float GetStatValue(ELHBuffStat Stat, float BaseValue) const;
	UFUNCTION(BlueprintPure, Category="LH Buffs") float GetStatValueForForm(ELHBuffStat Stat, float BaseValue, int32 Form) const;
	UFUNCTION(BlueprintPure, Category="LH Buffs") FLHStatBreakdown GetStatBreakdown(ELHBuffStat Stat, int32 Form) const;
	UFUNCTION(BlueprintPure, Category="LH Buffs") int32 GetCurrentFormIndex() const;

	// Call from Blueprint when something happens (hit landed, kill, knife thrown...).
	UFUNCTION(BlueprintCallable, Category="LH Buffs") void NotifyTrigger(ELHBuffTrigger Trigger, FName CustomName = NAME_None);

	// Save / load
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Save") FLHBuffSaveData MakeSaveData() const;
	UFUNCTION(BlueprintCallable, Category="LH Buffs|Save") void LoadSaveData(const FLHBuffSaveData& Data);

	// Resolved sources (talismans + skill nodes + timed buffs). Used by the editor simulator too.
	void GatherSources(TArray<FLHSpecRef>& Out) const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TMap<FName, FLHTrackedValue> Tracked;
	TMap<const void*, double> EffectReadyTime;
	TArray<TPair<int32, double>> FormHistory;
	int32 LastForm = INDEX_NONE;
	int32 SwitchFromForm = INDEX_NONE;
	int32 TriggerDepth = 0;
	float Age = 0.f;
	bool bElephantWasFull = false;
	bool bHorseWasFull = false;

	UPROPERTY(Transient) TObjectPtr<UInputComponent> QuickInput = nullptr;
	// Runtime-only buff objects built from a quick item's built-in buff fields (never saved as assets).
	UPROPERTY(Transient) TMap<TObjectPtr<ULHQuickItemDefinition>, TObjectPtr<ULHBuffDefinition>> ItemBuffs;
	ULHBuffDefinition* GetItemBuff(ULHQuickItemDefinition* Item);
	TWeakObjectPtr<APlayerController> BoundController;

	void MarkChanged();
	void TickBuffs(float DeltaTime);
	void TickFormTracking();
	void TickResourceTriggers();
	void SyncOwnerStats();
	void UpdateQuickInput();
	void QuickKeyPressed(FKey Key);
	bool SyncNumber(FName Key, FNumericProperty* Prop, void* ValuePtr, TFunctionRef<double(double)> Compute);
	void RunActions(const TArray<FLHEffectAction>& Actions, bool bIsQuickItem);
	void RunAction(const FLHEffectAction& Action, bool bIsQuickItem);
	float GetHealthPercent() const;
	UActorComponent* FindOwnerComponent(const TCHAR* ClassPrefix) const;
};

UCLASS()
class TANVIENPREVIEW_API ULHBuffLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	// Source can be the hero or any of its components (self in BP_FormCombat / BP_StatsComponent works).
	UFUNCTION(BlueprintPure, Category="LH Buffs", meta=(DefaultToSelf="Source")) static ULHBuffComponent* GetBuffComponent(UObject* Source);
	// Returns BaseValue unchanged if the owner has no LHBuffComponent.
	UFUNCTION(BlueprintPure, Category="LH Buffs", meta=(DefaultToSelf="Source")) static float GetBuffedStat(UObject* Source, ELHBuffStat Stat, float BaseValue);
	UFUNCTION(BlueprintCallable, Category="LH Buffs", meta=(DefaultToSelf="Source")) static void NotifyBuffTrigger(UObject* Source, ELHBuffTrigger Trigger, FName CustomName = NAME_None);

	UFUNCTION(BlueprintPure, Category="LH Buffs|Text") static FText GetStatLabel(ELHBuffStat Stat);
	// Vietnamese label: Dong / Bac / Vang.
	UFUNCTION(BlueprintPure, Category="LH Buffs|Text") static FText GetTierLabel(ELHTier Tier);
	UFUNCTION(BlueprintPure, Category="LH Buffs|Text") static FText GetTriggerLabel(ELHBuffTrigger Trigger);
	UFUNCTION(BlueprintPure, Category="LH Buffs|Text") static FText DescribeModifier(const FLHStatModifier& Modifier, int32 Stacks = 1);
	UFUNCTION(BlueprintPure, Category="LH Buffs|Text") static FText DescribeEffect(const FLHTriggeredEffect& Effect);
	UFUNCTION(BlueprintPure, Category="LH Buffs|Text") static FText DescribeAction(const FLHEffectAction& Action);
	// Multi-line auto description of every modifier and triggered effect.
	UFUNCTION(BlueprintPure, Category="LH Buffs|Text") static FText DescribeSpec(const FLHBuffSpec& Spec, int32 Stacks = 1);

	// Base value the game uses today for a stat (from DT_CharacterStats LH row and BP_FormCombat defaults). Used by the simulator.
	UFUNCTION(BlueprintPure, Category="LH Buffs") static float GetDefaultBaseValue(ELHBuffStat Stat, int32 Form);
	// True when the stat is a seconds/multiplier value (formatted with decimals).
	static bool IsFractionalStat(ELHBuffStat Stat);

	static bool FormMatches(ELHFormFilter Filter, int32 Form);
	static FLHStatBreakdown Accumulate(const TArray<FLHSpecRef>& Sources, ELHBuffStat Stat, int32 Form);
	static FText FormLabel(ELHFormFilter Filter);
};
