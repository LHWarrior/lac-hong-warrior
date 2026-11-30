#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LHBuffTypes.h"
#include "LHBuffAssets.generated.h"

class UTexture2D;
class UAnimMontage;

// Temporary status: potion effects, "after switching into Horse, +20% damage for 4s", etc.
UCLASS(BlueprintType)
class TANVIENPREVIEW_API ULHBuffDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display", meta=(MultiLine=true)) FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") TSoftObjectPtr<UTexture2D> Icon;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") bool bIsDebuff = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") bool bHiddenInHUD = false;
	// Seconds. 0 or less = stays until removed.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff") float Duration = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff", meta=(ClampMin="1")) int32 MaxStacks = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff") ELHBuffStacking Stacking = ELHBuffStacking::Refresh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff", meta=(ShowOnlyInnerProperties)) FLHBuffSpec Spec;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("LHBuff"), GetFName()); }
};

// Equippable passive. Takes SlotCost of the hero's talisman slots.
UCLASS(BlueprintType)
class TANVIENPREVIEW_API ULHTalismanDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display", meta=(MultiLine=true)) FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") TSoftObjectPtr<UTexture2D> Icon;
	// Bronze / Silver / Gold: decides the slot frame in UI.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") ELHTier Tier = ELHTier::Bronze;
	// Legacy, replaced by Tier. Kept so existing Blueprints reading it still compile.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display", AdvancedDisplay) ELHRarity Rarity = ELHRarity::Common;
	// Display hint only: which form this talisman is built around.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") ELHFormFilter Affinity = ELHFormFilter::Any;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Talisman", meta=(ClampMin="0")) int32 SlotCost = 1;
	// Talismans that cannot be equipped together with this one.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Talisman") TArray<TSoftObjectPtr<ULHTalismanDefinition>> ExclusiveWith;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Talisman", meta=(ShowOnlyInnerProperties)) FLHBuffSpec Passive;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("LHTalisman"), GetFName()); }
};

// Consumable bound to a quick slot: charges, cooldown, instant actions (heal, stamina...) and/or a timed buff.
UCLASS(BlueprintType)
class TANVIENPREVIEW_API ULHQuickItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display", meta=(MultiLine=true)) FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") TSoftObjectPtr<UTexture2D> Icon;
	// Bronze / Silver / Gold: decides the slot frame in UI.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") ELHTier Tier = ELHTier::Bronze;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quick Item", meta=(ClampMin="1")) int32 MaxCharges = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quick Item", meta=(ClampMin="0")) float Cooldown = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quick Item") bool bRefillAtSavePoint = true;
	// Optional montage played on use (e.g. drink). Empty = instant.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quick Item") TObjectPtr<UAnimMontage> UseMontage = nullptr;
	// Instant actions. Heal / stamina / energy values are scaled by Quick Item Potency.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quick Item") TArray<FLHEffectAction> OnUse;
	// Row in the legacy DT_Item table this item replaces or mirrors (optional).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quick Item") FName LegacyItemRow;

	// ---------- Timed buff (built in, no separate buff asset needed) ----------
	// Percent bonuses applied on use for BuffDuration seconds. 15 = +15%. 0 = not used.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff", meta=(DisplayName="ATK (%)")) float AtkBonusPercent = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff", meta=(DisplayName="Damage Dealt (%)")) float DamageDealtBonusPercent = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff", meta=(DisplayName="Defense (%)")) float DefenseBonusPercent = 0.f;
	// Seconds the buff lasts. 0 = stays until removed.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff", meta=(ClampMin="0", Units="s")) float BuffDuration = 10.f;
	// Using the item again while its buff is active: Refresh = restart timer, Stack = add a stack, Ignore = nothing.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff") ELHBuffStacking BuffStacking = ELHBuffStacking::Refresh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Buff", meta=(ClampMin="1")) int32 BuffMaxStacks = 1;

	// True when any built-in buff bonus is non-zero.
	UFUNCTION(BlueprintPure, Category="LH Buffs|Quick Items") bool HasBuiltInBuff() const;
	// Modifiers for the built-in buff (Strength / DamageDealt / Defense, AddPercent, any form).
	void BuildBuffSpec(FLHBuffSpec& OutSpec) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("LHQuickItem"), GetFName()); }
};

UCLASS(BlueprintType)
class TANVIENPREVIEW_API ULHSkillTreeDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skill Tree", meta=(TitleProperty="NodeId")) TArray<FLHSkillNode> Nodes;

	UFUNCTION(BlueprintPure, Category="LH Buffs") bool FindNode(FName NodeId, FLHSkillNode& OutNode) const;
	const FLHSkillNode* FindNodePtr(FName NodeId) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("LHSkillTree"), GetFName()); }
};
