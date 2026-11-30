#pragma once
#include "CoreMinimal.h"
#include "LHBuffTypes.generated.h"

class ULHBuffDefinition;
class ULHTalismanDefinition;
class ULHQuickItemDefinition;
class UTexture2D;

// Every number a talisman, quick item, skill node or timed buff can change.
// Base stats map onto ST_VisibleStats (MaxStat) of BP_StatsComponent; the rest feed form mechanics.
UENUM(BlueprintType)
enum class ELHBuffStat : uint8
{
	None UMETA(Hidden),
	Vitality UMETA(DisplayName="Vitality (Max HP)"),
	Strength UMETA(DisplayName="Strength (Attack)"),
	SpecialAtk UMETA(DisplayName="Special Attack"),
	AttackSpeed UMETA(DisplayName="Attack Speed"),
	Defense UMETA(DisplayName="Defense"),
	SpecialDefense UMETA(DisplayName="Special Defense"),
	Speed UMETA(DisplayName="Speed (stat)"),
	Stamina UMETA(DisplayName="Max Stamina"),
	DamageDealt UMETA(DisplayName="Damage Dealt (multiplier)"),
	DamageTaken UMETA(DisplayName="Damage Taken (multiplier)"),
	HealingReceived UMETA(DisplayName="Healing Received (multiplier)"),
	StaminaRegen UMETA(DisplayName="Stamina Regen"),
	MoveSpeed UMETA(DisplayName="Move Speed"),
	FormSwitchCooldown UMETA(DisplayName="Form Switch Cooldown (s)"),
	SwitchAttackDamage UMETA(DisplayName="Switch Attack Damage (multiplier)"),
	DodgeIFrame UMETA(DisplayName="Dodge I-Frame (s)"),
	DeflectWindow UMETA(DisplayName="Deflect Window (s)"),
	DodgeDistance UMETA(DisplayName="Dodge Distance (multiplier)"),
	ElephantStackMax UMETA(DisplayName="Elephant: Max Stacks"),
	ElephantStackDamage UMETA(DisplayName="Elephant: Damage per Stack"),
	ElephantStackGain UMETA(DisplayName="Elephant: Stacks per Deflect"),
	ElephantStackDecayTime UMETA(DisplayName="Elephant: Stack Hold Time (s)"),
	RoosterKnifeMax UMETA(DisplayName="Rooster: Max Knives"),
	RoosterKnifeDamage UMETA(DisplayName="Rooster: Knife Damage (multiplier)"),
	RoosterKnifeRefund UMETA(DisplayName="Rooster: Knives per Perfect Dodge"),
	HorseMomentumMax UMETA(DisplayName="Horse: Max Momentum"),
	HorseMomentumDamage UMETA(DisplayName="Horse: Damage per Momentum"),
	HorseMomentumGain UMETA(DisplayName="Horse: Momentum per Hit"),
	AvianEmpowerDamage UMETA(DisplayName="Avian: Empowered Damage (multiplier)"),
	QuickItemPotency UMETA(DisplayName="Quick Item Potency (multiplier)"),
	QuickItemCharges UMETA(DisplayName="Quick Item Charges"),
	QuickItemCooldown UMETA(DisplayName="Quick Item Cooldown (s)"),
	MAX UMETA(Hidden)
};

// How a modifier combines. Final = Override ? Value : (Base + Sum(Add)) * (1 + Sum(AddPercent)/100) * Product(Multiply).
UENUM(BlueprintType)
enum class ELHModOp : uint8
{
	Add UMETA(DisplayName="Add (+X)"),
	AddPercent UMETA(DisplayName="Add Percent (+X%)"),
	Multiply UMETA(DisplayName="Multiply (xX)"),
	Override UMETA(DisplayName="Override (=X)")
};

// Which form a modifier or effect applies in. Matches ETVLHForm order (Avian, Elephant, Rooster, Horse).
UENUM(BlueprintType)
enum class ELHFormFilter : uint8
{
	Any,
	Avian,
	Elephant,
	Rooster,
	Horse
};

UENUM(BlueprintType)
enum class ELHBuffTrigger : uint8
{
	None UMETA(Hidden),
	FormSwitched UMETA(DisplayName="Form Switched"),
	AllFormsCycled UMETA(DisplayName="All 4 Forms Cycled"),
	SwitchAttackHit UMETA(DisplayName="Switch Attack Hit"),
	HitLanded UMETA(DisplayName="Hit Landed"),
	PerfectDodge UMETA(DisplayName="Perfect Dodge"),
	Deflect UMETA(DisplayName="Deflect"),
	ParryHit UMETA(DisplayName="Parry Hit"),
	Damaged UMETA(DisplayName="Damaged"),
	Kill UMETA(DisplayName="Kill"),
	KnifeThrown UMETA(DisplayName="Knife Thrown"),
	ElephantStacksFull UMETA(DisplayName="Elephant Stacks Full"),
	HorseMomentumFull UMETA(DisplayName="Horse Momentum Full"),
	QuickItemUsed UMETA(DisplayName="Quick Item Used"),
	Custom UMETA(DisplayName="Custom (by name)")
};

UENUM(BlueprintType)
enum class ELHEffectAction : uint8
{
	ApplyBuff UMETA(DisplayName="Apply Timed Buff"),
	RemoveBuff UMETA(DisplayName="Remove Timed Buff"),
	HealFlat UMETA(DisplayName="Heal (flat)"),
	HealPercent UMETA(DisplayName="Heal (% Max HP)"),
	RestoreStamina UMETA(DisplayName="Restore Stamina"),
	GainDivineEnergy UMETA(DisplayName="Gain Divine Energy"),
	ReduceSwitchCooldown UMETA(DisplayName="Reduce Switch Cooldown (s)"),
	ResetSwitchCooldown UMETA(DisplayName="Reset Switch Cooldown"),
	AddRoosterKnives UMETA(DisplayName="Add Rooster Knives"),
	AddElephantStacks UMETA(DisplayName="Add Elephant Stacks"),
	AddHorseMomentum UMETA(DisplayName="Add Horse Momentum"),
	EmpowerAvian UMETA(DisplayName="Empower Avian"),
	RefillQuickItems UMETA(DisplayName="Refill Quick Item Charges"),
	FireEvent UMETA(DisplayName="Fire Blueprint Event")
};

UENUM(BlueprintType)
enum class ELHBuffStacking : uint8
{
	Refresh UMETA(DisplayName="Refresh duration"),
	Stack UMETA(DisplayName="Add stack + refresh"),
	Ignore UMETA(DisplayName="Ignore while active")
};

UENUM(BlueprintType)
enum class ELHRarity : uint8
{
	Common,
	Rare,
	Epic,
	Legendary
};

// Bronze / Silver / Gold tier for quick items and talismans. Decides the slot frame (background) in UI.
UENUM(BlueprintType)
enum class ELHTier : uint8
{
	Bronze UMETA(DisplayName="Bronze"),
	Silver UMETA(DisplayName="Silver"),
	Gold UMETA(DisplayName="Gold")
};

UENUM(BlueprintType)
enum class ELHSkillBranch : uint8
{
	General,
	Avian,
	Elephant,
	Rooster,
	Horse,
	Rotation UMETA(DisplayName="Rotation (form switching)")
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHStatModifier
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") ELHBuffStat Stat = ELHBuffStat::Strength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") ELHModOp Op = ELHModOp::AddPercent;
	// Per stack / per skill rank. Percent ops use whole numbers: 15 means +15%.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") float Value = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") ELHFormFilter Form = ELHFormFilter::Any;
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHEffectAction
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") ELHEffectAction Action = ELHEffectAction::ApplyBuff;
	// Amount for heal / stamina / energy / seconds / knives / stacks / momentum / charges.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") float Value = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") TObjectPtr<ULHBuffDefinition> Buff = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(ClampMin="1")) int32 Stacks = 1;
	// Name broadcast by OnBuffEvent for FireEvent, so Blueprint can play VFX, spawn projectiles, etc.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") FName EventName;
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHTriggeredEffect
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") ELHBuffTrigger Trigger = ELHBuffTrigger::FormSwitched;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(EditCondition="Trigger==ELHBuffTrigger::Custom", EditConditionHides)) FName CustomTrigger;
	// Form the hero is in when the trigger fires (for Form Switched: the form switched INTO).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") ELHFormFilter InForm = ELHFormFilter::Any;
	// Only for Form Switched: the form switched FROM. Lets you build "Elephant -> Horse" combos.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(EditCondition="Trigger==ELHBuffTrigger::FormSwitched", EditConditionHides)) ELHFormFilter FromForm = ELHFormFilter::Any;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(ClampMin="0", ClampMax="1")) float Chance = 1.f;
	// Internal cooldown in seconds between activations of this effect.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(ClampMin="0")) float Cooldown = 0.f;
	// 0 = ignore. Otherwise only fires while HP is below this percent.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(ClampMin="0", ClampMax="100")) float HealthBelowPercent = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff") TArray<FLHEffectAction> Actions;
};

// Shared payload of talismans, skill nodes, quick-item buffs and timed buffs.
USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHBuffSpec
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(TitleProperty="Stat")) TArray<FLHStatModifier> Modifiers;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Buff", meta=(TitleProperty="Trigger")) TArray<FLHTriggeredEffect> Effects;
	bool IsEmpty() const { return Modifiers.Num() == 0 && Effects.Num() == 0; }
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHStatBreakdown
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category="Buff") float Add = 0.f;
	UPROPERTY(BlueprintReadOnly, Category="Buff") float Percent = 0.f;
	UPROPERTY(BlueprintReadOnly, Category="Buff") float Multiplier = 1.f;
	UPROPERTY(BlueprintReadOnly, Category="Buff") bool bOverride = false;
	UPROPERTY(BlueprintReadOnly, Category="Buff") float OverrideValue = 0.f;
	float Apply(float Base) const
	{
		return bOverride ? OverrideValue : (Base + Add) * FMath::Max(0.f, 1.f + Percent / 100.f) * Multiplier;
	}
	bool IsIdentity() const { return !bOverride && Add == 0.f && Percent == 0.f && Multiplier == 1.f; }
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHSkillNode
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") FName NodeId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill", meta=(MultiLine=true)) FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") TSoftObjectPtr<UTexture2D> Icon;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") ELHSkillBranch Branch = ELHSkillBranch::General;
	// Layout position for the skill tree UI (grid units).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") FVector2D Position = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill", meta=(ClampMin="0")) int32 Cost = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill", meta=(ClampMin="1")) int32 MaxRank = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") TArray<FName> Prerequisites;
	// false = any one prerequisite is enough.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") bool bRequireAllPrerequisites = true;
	// Modifiers scale with rank. Triggered effects apply once the node has rank 1+.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Skill") FLHBuffSpec PerRank;
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHActiveBuff
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Buff") TObjectPtr<ULHBuffDefinition> Buff = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Buff") int32 Stacks = 1;
	// Seconds left; negative = until removed.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Buff") float Remaining = 0.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Buff") float Duration = 0.f;
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHQuickItemSlot
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quick Item") TObjectPtr<ULHQuickItemDefinition> Item = nullptr;
	// -1 = full on BeginPlay.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quick Item") int32 Charges = -1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quick Item") float CooldownRemaining = 0.f;
};

USTRUCT(BlueprintType)
struct TANVIENPREVIEW_API FLHBuffSaveData
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save") TArray<TSoftObjectPtr<ULHTalismanDefinition>> OwnedTalismans;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save") TArray<TSoftObjectPtr<ULHTalismanDefinition>> EquippedTalismans;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save") TMap<FName, int32> SkillRanks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save") int32 SkillPoints = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save") TArray<TSoftObjectPtr<ULHQuickItemDefinition>> QuickItems;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Save") TArray<int32> QuickItemCharges;
};

// A resolved source of modifiers/effects (talisman, skill node at rank N, timed buff with N stacks). C++ only.
struct TANVIENPREVIEW_API FLHSpecRef
{
	const FLHBuffSpec* Spec = nullptr;
	int32 Stacks = 1;
	FString SourceName;
};
