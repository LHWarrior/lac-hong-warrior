#include "LHBuffComponent.h"
#include "LHBuffAssets.h"
#include "LHForms.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"

namespace LHBuffPrivate
{
	// Source strings are UTF-8 (octal-escaped so the compiler code page does not matter).
	static FString LHU8(const char* Utf8) { return FString(reinterpret_cast<const UTF8CHAR*>(Utf8)); }
	static FText LHT8(const char* Utf8) { return FText::FromString(LHU8(Utf8)); }

	static AActor* LHResolveActor(UObject* Source)
	{
		if (AActor* Actor = Cast<AActor>(Source)) return Actor;
		if (UActorComponent* Comp = Cast<UActorComponent>(Source)) return Comp->GetOwner();
		return nullptr;
	}

	static FNumericProperty* LHFindNumeric(UObject* Obj, FName Name)
	{
		return Obj ? FindFProperty<FNumericProperty>(Obj->GetClass(), Name) : nullptr;
	}

	static double LHReadNumeric(FNumericProperty* Prop, const void* Ptr)
	{
		return Prop->IsFloatingPoint() ? Prop->GetFloatingPointPropertyValue(Ptr) : double(Prop->GetSignedIntPropertyValue(Ptr));
	}

	static void LHWriteNumeric(FNumericProperty* Prop, void* Ptr, double Value)
	{
		if (Prop->IsFloatingPoint()) Prop->SetFloatingPointPropertyValue(Ptr, Value);
		else Prop->SetIntPropertyValue(Ptr, int64(FMath::RoundToDouble(Value)));
	}

	static bool LHReadNumber(UObject* Obj, FName Name, double& Out)
	{
		if (FNumericProperty* Prop = LHFindNumeric(Obj, Name))
		{
			Out = LHReadNumeric(Prop, Prop->ContainerPtrToValuePtr<void>(Obj));
			return true;
		}
		return false;
	}

	static bool LHWriteNumber(UObject* Obj, FName Name, double Value)
	{
		if (FNumericProperty* Prop = LHFindNumeric(Obj, Name))
		{
			LHWriteNumeric(Prop, Prop->ContainerPtrToValuePtr<void>(Obj), Value);
			return true;
		}
		return false;
	}

	static ELHBuffStat LHStatForField(const FString& AuthoredName)
	{
		const FString N = AuthoredName.ToLower();
		if (N == TEXT("vitality")) return ELHBuffStat::Vitality;
		if (N == TEXT("strength")) return ELHBuffStat::Strength;
		if (N == TEXT("special atk")) return ELHBuffStat::SpecialAtk;
		if (N == TEXT("attack speed")) return ELHBuffStat::AttackSpeed;
		if (N == TEXT("defense")) return ELHBuffStat::Defense;
		if (N == TEXT("special defense")) return ELHBuffStat::SpecialDefense;
		if (N == TEXT("speed")) return ELHBuffStat::Speed;
		if (N == TEXT("stamina")) return ELHBuffStat::Stamina;
		return ELHBuffStat::None;
	}

	// Reads one field of BP_StatsComponent.MaxStat (ST_VisibleStats).
	static bool LHReadMaxStat(UObject* Stats, ELHBuffStat Stat, double& Out)
	{
		FStructProperty* SP = Stats ? FindFProperty<FStructProperty>(Stats->GetClass(), TEXT("MaxStat")) : nullptr;
		if (!SP) return false;
		void* StructPtr = SP->ContainerPtrToValuePtr<void>(Stats);
		for (TFieldIterator<FProperty> It(SP->Struct); It; ++It)
		{
			FNumericProperty* Num = CastField<FNumericProperty>(*It);
			if (Num && LHStatForField(SP->Struct->GetAuthoredNameForField(*It)) == Stat)
			{
				Out = LHReadNumeric(Num, Num->ContainerPtrToValuePtr<void>(StructPtr));
				return true;
			}
		}
		return false;
	}

	// Calls a Blueprint function whose first input is a number (e.g. BP_StatsComponent.Heal(Amount)).
	static bool LHCallNumberFunction(UObject* Obj, FName FunctionName, double Value)
	{
		UFunction* Fn = Obj ? Obj->FindFunction(FunctionName) : nullptr;
		if (!Fn) return false;
		if (Fn->ParmsSize == 0)
		{
			Obj->ProcessEvent(Fn, nullptr);
			return true;
		}
		uint8* Params = static_cast<uint8*>(FMemory_Alloca_Aligned(Fn->ParmsSize, Fn->GetMinAlignment()));
		FMemory::Memzero(Params, Fn->ParmsSize);
		for (TFieldIterator<FProperty> It(Fn); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->InitializeValue_InContainer(Params);
		}
		for (TFieldIterator<FProperty> It(Fn); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm | CPF_OutParm)) continue;
			if (FNumericProperty* Num = CastField<FNumericProperty>(*It))
			{
				LHWriteNumeric(Num, Num->ContainerPtrToValuePtr<void>(Params), Value);
				break;
			}
		}
		Obj->ProcessEvent(Fn, Params);
		for (TFieldIterator<FProperty> It(Fn); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->DestroyValue_InContainer(Params);
		}
		return true;
	}

	static FString LHNum(float V)
	{
		if (FMath::IsNearlyEqual(V, FMath::RoundToFloat(V), 0.001f))
		{
			return FString::Printf(TEXT("%d"), FMath::RoundToInt(V));
		}
		FString S = FString::Printf(TEXT("%.2f"), V);
		while (S.EndsWith(TEXT("0"))) S.LeftChopInline(1);
		if (S.EndsWith(TEXT("."))) S.LeftChopInline(1);
		return S;
	}

	static FString LHSigned(float V) { return (V >= 0.f ? TEXT("+") : TEXT("")) + LHNum(V); }
}
using namespace LHBuffPrivate;

// ======================================================================
// Library
// ======================================================================

ULHBuffComponent* ULHBuffLibrary::GetBuffComponent(UObject* Source)
{
	AActor* Actor = LHResolveActor(Source);
	return Actor ? Actor->FindComponentByClass<ULHBuffComponent>() : nullptr;
}

float ULHBuffLibrary::GetBuffedStat(UObject* Source, ELHBuffStat Stat, float BaseValue)
{
	const ULHBuffComponent* Comp = GetBuffComponent(Source);
	return Comp ? Comp->GetStatValue(Stat, BaseValue) : BaseValue;
}

void ULHBuffLibrary::NotifyBuffTrigger(UObject* Source, ELHBuffTrigger Trigger, FName CustomName)
{
	if (ULHBuffComponent* Comp = GetBuffComponent(Source))
	{
		Comp->NotifyTrigger(Trigger, CustomName);
	}
}

bool ULHBuffLibrary::FormMatches(ELHFormFilter Filter, int32 Form)
{
	return Filter == ELHFormFilter::Any || int32(Filter) - 1 == Form;
}

FLHStatBreakdown ULHBuffLibrary::Accumulate(const TArray<FLHSpecRef>& Sources, ELHBuffStat Stat, int32 Form)
{
	FLHStatBreakdown B;
	for (const FLHSpecRef& Src : Sources)
	{
		if (!Src.Spec) continue;
		const int32 N = FMath::Max(1, Src.Stacks);
		for (const FLHStatModifier& M : Src.Spec->Modifiers)
		{
			if (M.Stat != Stat || !FormMatches(M.Form, Form)) continue;
			switch (M.Op)
			{
			case ELHModOp::Add: B.Add += M.Value * N; break;
			case ELHModOp::AddPercent: B.Percent += M.Value * N; break;
			case ELHModOp::Multiply: B.Multiplier *= FMath::Pow(M.Value, float(N)); break;
			case ELHModOp::Override: B.bOverride = true; B.OverrideValue = M.Value; break;
			}
		}
	}
	return B;
}

bool ULHBuffLibrary::IsFractionalStat(ELHBuffStat Stat)
{
	switch (Stat)
	{
	case ELHBuffStat::DamageDealt: case ELHBuffStat::DamageTaken: case ELHBuffStat::HealingReceived:
	case ELHBuffStat::StaminaRegen: case ELHBuffStat::FormSwitchCooldown: case ELHBuffStat::SwitchAttackDamage:
	case ELHBuffStat::DodgeIFrame: case ELHBuffStat::DeflectWindow: case ELHBuffStat::DodgeDistance:
	case ELHBuffStat::ElephantStackDamage: case ELHBuffStat::ElephantStackDecayTime: case ELHBuffStat::RoosterKnifeDamage:
	case ELHBuffStat::HorseMomentumDamage: case ELHBuffStat::AvianEmpowerDamage: case ELHBuffStat::QuickItemPotency:
	case ELHBuffStat::QuickItemCooldown:
		return true;
	default:
		return false;
	}
}

float ULHBuffLibrary::GetDefaultBaseValue(ELHBuffStat Stat, int32 Form)
{
	static const float IFrame[4] = {0.3f, 0.2f, 0.45f, 0.25f};
	static const float Deflect[4] = {0.2f, 0.35f, 0.12f, 0.15f};
	const int32 F = FMath::Clamp(Form, 0, 3);
	switch (Stat)
	{
	case ELHBuffStat::Vitality: return 5000.f;
	case ELHBuffStat::Strength: return 200.f;
	case ELHBuffStat::SpecialAtk: return 300.f;
	case ELHBuffStat::AttackSpeed: return 200.f;
	case ELHBuffStat::Defense: return 200.f;
	case ELHBuffStat::SpecialDefense: return 200.f;
	case ELHBuffStat::Speed: return 200.f;
	case ELHBuffStat::Stamina: return 200.f;
	case ELHBuffStat::DamageDealt: return 1.f;
	case ELHBuffStat::DamageTaken: return 1.f;
	case ELHBuffStat::HealingReceived: return 1.f;
	case ELHBuffStat::StaminaRegen: return 20.f;
	case ELHBuffStat::MoveSpeed: return 600.f;
	case ELHBuffStat::FormSwitchCooldown: return 5.f;
	case ELHBuffStat::SwitchAttackDamage: return 1.f;
	case ELHBuffStat::DodgeIFrame: return IFrame[F];
	case ELHBuffStat::DeflectWindow: return Deflect[F];
	case ELHBuffStat::DodgeDistance: return F == 2 ? 1.8f : 1.f;
	case ELHBuffStat::ElephantStackMax: return 6.f;
	case ELHBuffStat::ElephantStackDamage: return 0.5f;
	case ELHBuffStat::ElephantStackGain: return 1.f;
	case ELHBuffStat::ElephantStackDecayTime: return 9.f;
	case ELHBuffStat::RoosterKnifeMax: return 6.f;
	case ELHBuffStat::RoosterKnifeDamage: return 1.f;
	case ELHBuffStat::RoosterKnifeRefund: return 3.f;
	case ELHBuffStat::HorseMomentumMax: return 6.f;
	case ELHBuffStat::HorseMomentumDamage: return 0.08f;
	case ELHBuffStat::HorseMomentumGain: return 1.f;
	case ELHBuffStat::AvianEmpowerDamage: return 1.25f;
	case ELHBuffStat::QuickItemPotency: return 1.f;
	case ELHBuffStat::QuickItemCharges: return 3.f;
	case ELHBuffStat::QuickItemCooldown: return 1.f;
	default: return 0.f;
	}
}

FText ULHBuffLibrary::FormLabel(ELHFormFilter Filter)
{
	switch (Filter)
	{
	case ELHFormFilter::Avian: return FText::FromString(TEXT("Avian"));
	case ELHFormFilter::Elephant: return FText::FromString(TEXT("Elephant"));
	case ELHFormFilter::Rooster: return FText::FromString(TEXT("Rooster"));
	case ELHFormFilter::Horse: return FText::FromString(TEXT("Horse"));
	default: return LHT8("m\341\273\215i form");
	}
}

FText ULHBuffLibrary::GetTierLabel(ELHTier Tier)
{
	switch (Tier)
	{
	case ELHTier::Gold: return LHT8("V\303\240ng");
	case ELHTier::Silver: return LHT8("B\341\272\241c");
	default: return LHT8("\304\220\341\273\223ng");
	}
}

FText ULHBuffLibrary::GetStatLabel(ELHBuffStat Stat)
{
	switch (Stat)
	{
	case ELHBuffStat::Vitality: return LHT8("M\303\241u t\341\273\221i \304\221a");
	case ELHBuffStat::Strength: return LHT8("C\303\264ng");
	case ELHBuffStat::SpecialAtk: return LHT8("C\303\264ng \304\221\341\272\267c bi\341\273\207t");
	case ELHBuffStat::AttackSpeed: return LHT8("T\341\273\221c \304\221\303\241nh");
	case ELHBuffStat::Defense: return LHT8("Th\341\273\247");
	case ELHBuffStat::SpecialDefense: return LHT8("Th\341\273\247 \304\221\341\272\267c bi\341\273\207t");
	case ELHBuffStat::Speed: return LHT8("T\341\273\221c \304\221\341\273\231 (ch\341\273\211 s\341\273\221)");
	case ELHBuffStat::Stamina: return LHT8("Th\341\273\203 l\341\273\261c t\341\273\221i \304\221a");
	case ELHBuffStat::DamageDealt: return LHT8("S\303\241t th\306\260\306\241ng g\303\242y ra");
	case ELHBuffStat::DamageTaken: return LHT8("S\303\241t th\306\260\306\241ng nh\341\272\255n v\303\240o");
	case ELHBuffStat::HealingReceived: return LHT8("L\306\260\341\273\243ng h\341\273\223i m\303\241u nh\341\272\255n");
	case ELHBuffStat::StaminaRegen: return LHT8("H\341\273\223i th\341\273\203 l\341\273\261c");
	case ELHBuffStat::MoveSpeed: return LHT8("T\341\273\221c ch\341\272\241y");
	case ELHBuffStat::FormSwitchCooldown: return LHT8("H\341\273\223i chi\303\252u \304\221\341\273\225i form (s)");
	case ELHBuffStat::SwitchAttackDamage: return LHT8("S\303\241t th\306\260\306\241ng \304\221\303\262n \304\221\341\273\225i form");
	case ELHBuffStat::DodgeIFrame: return LHT8("I-frame khi n\303\251 (s)");
	case ELHBuffStat::DeflectWindow: return LHT8("C\341\273\255a s\341\273\225 deflect (s)");
	case ELHBuffStat::DodgeDistance: return LHT8("Qu\303\243ng l\306\260\341\273\233t khi n\303\251");
	case ELHBuffStat::ElephantStackMax: return LHT8("Elephant: c\341\273\231ng d\341\273\223n t\341\273\221i \304\221a");
	case ELHBuffStat::ElephantStackDamage: return LHT8("Elephant: s\303\241t th\306\260\306\241ng m\341\273\227i c\341\273\231ng d\341\273\223n");
	case ELHBuffStat::ElephantStackGain: return LHT8("Elephant: c\341\273\231ng d\341\273\223n m\341\273\227i l\341\272\247n deflect");
	case ELHBuffStat::ElephantStackDecayTime: return LHT8("Elephant: th\341\273\235i gian gi\341\273\257 c\341\273\231ng d\341\273\223n (s)");
	case ELHBuffStat::RoosterKnifeMax: return LHT8("Rooster: s\341\273\221 dao t\341\273\221i \304\221a");
	case ELHBuffStat::RoosterKnifeDamage: return LHT8("Rooster: s\303\241t th\306\260\306\241ng dao");
	case ELHBuffStat::RoosterKnifeRefund: return LHT8("Rooster: dao h\341\273\223i khi n\303\251 ho\303\240n h\341\272\243o");
	case ELHBuffStat::HorseMomentumMax: return LHT8("Horse: \304\221\303\240 t\341\273\221i \304\221a");
	case ELHBuffStat::HorseMomentumDamage: return LHT8("Horse: s\303\241t th\306\260\306\241ng m\341\273\227i \304\221i\341\273\203m \304\221\303\240");
	case ELHBuffStat::HorseMomentumGain: return LHT8("Horse: \304\221\303\240 m\341\273\227i \304\221\303\262n tr\303\272ng");
	case ELHBuffStat::AvianEmpowerDamage: return LHT8("Avian: h\341\273\207 s\341\273\221 khi c\306\260\341\273\235ng h\303\263a");
	case ELHBuffStat::QuickItemPotency: return LHT8("Hi\341\273\207u l\341\273\261c v\341\272\255t ph\341\272\251m");
	case ELHBuffStat::QuickItemCharges: return LHT8("S\341\273\221 l\341\272\247n d\303\271ng v\341\272\255t ph\341\272\251m");
	case ELHBuffStat::QuickItemCooldown: return LHT8("H\341\273\223i chi\303\252u v\341\272\255t ph\341\272\251m (s)");
	default: return FText::FromString(TEXT("?"));
	}
}

FText ULHBuffLibrary::GetTriggerLabel(ELHBuffTrigger Trigger)
{
	switch (Trigger)
	{
	case ELHBuffTrigger::FormSwitched: return LHT8("\304\221\341\273\225i form");
	case ELHBuffTrigger::AllFormsCycled: return LHT8("xoay \304\221\341\273\247 4 form");
	case ELHBuffTrigger::SwitchAttackHit: return LHT8("\304\221\303\262n \304\221\341\273\225i form tr\303\272ng \304\221\341\273\213ch");
	case ELHBuffTrigger::HitLanded: return LHT8("\304\221\303\241nh tr\303\272ng");
	case ELHBuffTrigger::PerfectDodge: return LHT8("n\303\251 ho\303\240n h\341\272\243o");
	case ELHBuffTrigger::Deflect: return LHT8("deflect");
	case ELHBuffTrigger::ParryHit: return LHT8("\304\221\341\273\241 \304\221\303\262n");
	case ELHBuffTrigger::Damaged: return LHT8("b\341\273\213 tr\303\272ng \304\221\303\262n");
	case ELHBuffTrigger::Kill: return LHT8("h\341\272\241 g\341\273\245c k\341\272\273 \304\221\341\273\213ch");
	case ELHBuffTrigger::KnifeThrown: return LHT8("n\303\251m dao");
	case ELHBuffTrigger::ElephantStacksFull: return LHT8("Elephant \304\221\341\272\247y c\341\273\231ng d\341\273\223n");
	case ELHBuffTrigger::HorseMomentumFull: return LHT8("Horse \304\221\341\272\247y \304\221\303\240");
	case ELHBuffTrigger::QuickItemUsed: return LHT8("d\303\271ng v\341\272\255t ph\341\272\251m");
	case ELHBuffTrigger::Custom: return LHT8("s\341\273\261 ki\341\273\207n");
	default: return FText::GetEmpty();
	}
}

FText ULHBuffLibrary::DescribeModifier(const FLHStatModifier& M, int32 Stacks)
{
	const int32 N = FMath::Max(1, Stacks);
	FString S;
	if (M.Form != ELHFormFilter::Any)
	{
		S += TEXT("[") + FormLabel(M.Form).ToString() + TEXT("] ");
	}
	S += GetStatLabel(M.Stat).ToString() + TEXT(" ");
	switch (M.Op)
	{
	case ELHModOp::Add: S += LHSigned(M.Value * N); break;
	case ELHModOp::AddPercent: S += LHSigned(M.Value * N) + TEXT("%"); break;
	case ELHModOp::Multiply: S += LHU8("\303\227") + LHNum(FMath::Pow(M.Value, float(N))); break;
	case ELHModOp::Override: S += TEXT("= ") + LHNum(M.Value); break;
	}
	return FText::FromString(S);
}

FText ULHBuffLibrary::DescribeAction(const FLHEffectAction& A)
{
	const FString BuffName = A.Buff ? (A.Buff->DisplayName.IsEmpty() ? A.Buff->GetName() : A.Buff->DisplayName.ToString()) : LHU8("(ch\306\260a ch\341\273\215n buff)");
	switch (A.Action)
	{
	case ELHEffectAction::ApplyBuff: return FText::FromString(LHU8("nh\341\272\255n buff \"") + BuffName + TEXT("\"") + (A.Stacks > 1 ? FString::Printf(TEXT(" x%d"), A.Stacks) : FString()));
	case ELHEffectAction::RemoveBuff: return FText::FromString(LHU8("x\303\263a buff \"") + BuffName + TEXT("\""));
	case ELHEffectAction::HealFlat: return FText::FromString(LHU8("h\341\273\223i ") + LHNum(A.Value) + LHU8(" m\303\241u"));
	case ELHEffectAction::HealPercent: return FText::FromString(LHU8("h\341\273\223i ") + LHNum(A.Value) + LHU8("% m\303\241u t\341\273\221i \304\221a"));
	case ELHEffectAction::RestoreStamina: return FText::FromString(LHU8("h\341\273\223i ") + LHNum(A.Value) + LHU8(" th\341\273\203 l\341\273\261c"));
	case ELHEffectAction::GainDivineEnergy: return FText::FromString(LHSigned(A.Value) + LHU8(" th\341\272\247n n\304\203ng"));
	case ELHEffectAction::ReduceSwitchCooldown: return FText::FromString(LHU8("gi\341\272\243m ") + LHNum(A.Value) + LHU8("s h\341\273\223i chi\303\252u \304\221\341\273\225i form"));
	case ELHEffectAction::ResetSwitchCooldown: return LHT8("l\303\240m m\341\273\233i h\341\273\223i chi\303\252u \304\221\341\273\225i form");
	case ELHEffectAction::AddRoosterKnives: return FText::FromString(LHSigned(A.Value) + LHU8(" dao (Rooster)"));
	case ELHEffectAction::AddElephantStacks: return FText::FromString(LHSigned(A.Value) + LHU8(" c\341\273\231ng d\341\273\223n (Elephant)"));
	case ELHEffectAction::AddHorseMomentum: return FText::FromString(LHSigned(A.Value) + LHU8(" \304\221\303\240 (Horse)"));
	case ELHEffectAction::EmpowerAvian: return LHT8("c\306\260\341\273\235ng h\303\263a Avian");
	case ELHEffectAction::RefillQuickItems: return A.Value > 0.f ? FText::FromString(LHU8("n\341\272\241p l\341\272\241i ") + LHNum(A.Value) + LHU8(" l\341\272\247n d\303\271ng v\341\272\255t ph\341\272\251m")) : LHT8("n\341\272\241p \304\221\341\272\247y v\341\272\255t ph\341\272\251m");
	case ELHEffectAction::FireEvent: return FText::FromString(LHU8("ph\303\241t s\341\273\261 ki\341\273\207n '") + A.EventName.ToString() + TEXT("'"));
	default: return FText::GetEmpty();
	}
}

FText ULHBuffLibrary::DescribeEffect(const FLHTriggeredEffect& E)
{
	FString S = LHU8("Khi ");
	S += E.Trigger == ELHBuffTrigger::Custom ? (LHU8("s\341\273\261 ki\341\273\207n '") + E.CustomTrigger.ToString() + TEXT("'")) : GetTriggerLabel(E.Trigger).ToString();
	if (E.Trigger == ELHBuffTrigger::FormSwitched)
	{
		if (E.FromForm != ELHFormFilter::Any) S += LHU8(" t\341\273\253 ") + FormLabel(E.FromForm).ToString();
		if (E.InForm != ELHFormFilter::Any) S += LHU8(" sang ") + FormLabel(E.InForm).ToString();
	}
	else if (E.InForm != ELHFormFilter::Any)
	{
		S += LHU8(" (\341\273\237 ") + FormLabel(E.InForm).ToString() + TEXT(")");
	}
	if (E.HealthBelowPercent > 0.f) S += LHU8(", m\303\241u d\306\260\341\273\233i ") + LHNum(E.HealthBelowPercent) + TEXT("%");
	if (E.Chance < 1.f) S += LHU8(", t\341\273\211 l\341\273\207 ") + LHNum(E.Chance * 100.f) + TEXT("%");
	if (E.Cooldown > 0.f) S += LHU8(", h\341\273\223i ") + LHNum(E.Cooldown) + TEXT("s");
	S += TEXT(": ");
	if (E.Actions.Num() == 0)
	{
		S += LHU8("(ch\306\260a c\303\263 h\303\240nh \304\221\341\273\231ng)");
	}
	for (int32 I = 0; I < E.Actions.Num(); ++I)
	{
		if (I > 0) S += TEXT("; ");
		S += DescribeAction(E.Actions[I]).ToString();
	}
	return FText::FromString(S);
}

FText ULHBuffLibrary::DescribeSpec(const FLHBuffSpec& Spec, int32 Stacks)
{
	TArray<FString> Lines;
	for (const FLHStatModifier& M : Spec.Modifiers)
	{
		Lines.Add(LHU8("\342\200\242 ") + DescribeModifier(M, Stacks).ToString());
	}
	for (const FLHTriggeredEffect& E : Spec.Effects)
	{
		Lines.Add(LHU8("\342\200\242 ") + DescribeEffect(E).ToString());
	}
	return FText::FromString(FString::Join(Lines, TEXT("\n")));
}

// ======================================================================
// Component
// ======================================================================

ULHBuffComponent::ULHBuffComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void ULHBuffComponent::BeginPlay()
{
	Super::BeginPlay();
	for (int32 I = 0; I < QuickItems.Num(); ++I)
	{
		if (QuickItems[I].Item && QuickItems[I].Charges < 0)
		{
			QuickItems[I].Charges = GetQuickItemMaxCharges(I);
		}
	}
	MarkChanged();
}

void ULHBuffComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (APlayerController* PC = BoundController.Get())
	{
		if (QuickInput) PC->PopInputComponent(QuickInput);
	}
	Super::EndPlay(Reason);
}

void ULHBuffComponent::MarkChanged()
{
	OnBuffsChanged.Broadcast();
}

int32 ULHBuffComponent::GetCurrentFormIndex() const
{
	const AActor* Owner = GetOwner();
	const UTVLHFormsComponent* Forms = Owner ? Owner->FindComponentByClass<UTVLHFormsComponent>() : nullptr;
	return Forms ? int32(Forms->CurrentForm) : INDEX_NONE;
}

UActorComponent* ULHBuffComponent::FindOwnerComponent(const TCHAR* ClassPrefix) const
{
	AActor* Owner = GetOwner();
	if (!Owner) return nullptr;
	TInlineComponentArray<UActorComponent*> Comps(Owner);
	for (UActorComponent* Comp : Comps)
	{
		if (Comp && Comp->GetClass()->GetName().StartsWith(ClassPrefix))
		{
			return Comp;
		}
	}
	return nullptr;
}

void ULHBuffComponent::GatherSources(TArray<FLHSpecRef>& Out) const
{
	for (const ULHTalismanDefinition* T : EquippedTalismans)
	{
		if (T) Out.Add({&T->Passive, 1, T->GetName()});
	}
	if (SkillTree)
	{
		for (const TPair<FName, int32>& Pair : SkillRanks)
		{
			if (Pair.Value <= 0) continue;
			if (const FLHSkillNode* Node = SkillTree->FindNodePtr(Pair.Key))
			{
				Out.Add({&Node->PerRank, Pair.Value, Pair.Key.ToString()});
			}
		}
	}
	for (const FLHActiveBuff& B : ActiveBuffs)
	{
		if (B.Buff) Out.Add({&B.Buff->Spec, B.Stacks, B.Buff->GetName()});
	}
}

FLHStatBreakdown ULHBuffComponent::GetStatBreakdown(ELHBuffStat Stat, int32 Form) const
{
	TArray<FLHSpecRef> Sources;
	GatherSources(Sources);
	return ULHBuffLibrary::Accumulate(Sources, Stat, Form);
}

float ULHBuffComponent::GetStatValueForForm(ELHBuffStat Stat, float BaseValue, int32 Form) const
{
	return GetStatBreakdown(Stat, Form).Apply(BaseValue);
}

float ULHBuffComponent::GetStatValue(ELHBuffStat Stat, float BaseValue) const
{
	return GetStatValueForForm(Stat, BaseValue, GetCurrentFormIndex());
}

// ---------------- Talismans ----------------

int32 ULHBuffComponent::GetUsedTalismanSlots() const
{
	int32 Used = 0;
	for (const ULHTalismanDefinition* T : EquippedTalismans)
	{
		if (T) Used += T->SlotCost;
	}
	return Used;
}

bool ULHBuffComponent::CanEquipTalisman(ULHTalismanDefinition* Talisman, FText& OutReason) const
{
	if (!Talisman) { OutReason = LHT8("Kh\303\264ng c\303\263 talisman."); return false; }
	if (EquippedTalismans.Contains(Talisman)) { OutReason = LHT8("\304\220\303\243 trang b\341\273\213."); return false; }
	if (bRequireOwnership && !OwnedTalismans.Contains(Talisman)) { OutReason = LHT8("Ch\306\260a s\341\273\237 h\341\273\257u talisman n\303\240y."); return false; }
	if (GetUsedTalismanSlots() + Talisman->SlotCost > TalismanSlots) { OutReason = LHT8("Kh\303\264ng \304\221\341\273\247 \303\264 talisman."); return false; }
	const FSoftObjectPath NewPath(Talisman);
	for (const ULHTalismanDefinition* E : EquippedTalismans)
	{
		if (!E) continue;
		const FSoftObjectPath OldPath(E);
		bool bConflict = false;
		for (const TSoftObjectPtr<ULHTalismanDefinition>& X : Talisman->ExclusiveWith) bConflict |= X.ToSoftObjectPath() == OldPath;
		for (const TSoftObjectPtr<ULHTalismanDefinition>& X : E->ExclusiveWith) bConflict |= X.ToSoftObjectPath() == NewPath;
		if (bConflict)
		{
			OutReason = FText::FromString(LHU8("Xung kh\341\272\257c v\341\273\233i ") + (E->DisplayName.IsEmpty() ? E->GetName() : E->DisplayName.ToString()) + TEXT("."));
			return false;
		}
	}
	OutReason = FText::GetEmpty();
	return true;
}

bool ULHBuffComponent::EquipTalisman(ULHTalismanDefinition* Talisman)
{
	FText Reason;
	if (!CanEquipTalisman(Talisman, Reason)) return false;
	EquippedTalismans.Add(Talisman);
	MarkChanged();
	return true;
}

bool ULHBuffComponent::UnequipTalisman(ULHTalismanDefinition* Talisman)
{
	if (EquippedTalismans.Remove(Talisman) == 0) return false;
	MarkChanged();
	return true;
}

void ULHBuffComponent::AddOwnedTalisman(ULHTalismanDefinition* Talisman)
{
	if (Talisman)
	{
		OwnedTalismans.AddUnique(Talisman);
		MarkChanged();
	}
}

// ---------------- Skill tree ----------------

int32 ULHBuffComponent::GetSkillRank(FName NodeId) const
{
	const int32* Rank = SkillRanks.Find(NodeId);
	return Rank ? *Rank : 0;
}

bool ULHBuffComponent::CanUnlockSkillNode(FName NodeId, FText& OutReason) const
{
	const FLHSkillNode* Node = SkillTree ? SkillTree->FindNodePtr(NodeId) : nullptr;
	if (!Node) { OutReason = LHT8("Kh\303\264ng t\303\254m th\341\272\245y node."); return false; }
	if (GetSkillRank(NodeId) >= Node->MaxRank) { OutReason = LHT8("\304\220\303\243 \304\221\341\272\241t c\341\272\245p t\341\273\221i \304\221a."); return false; }
	if (SkillPoints < Node->Cost) { OutReason = LHT8("Kh\303\264ng \304\221\341\273\247 \304\221i\341\273\203m k\341\273\271 n\304\203ng."); return false; }
	if (Node->Prerequisites.Num() > 0)
	{
		int32 Met = 0;
		for (const FName& Pre : Node->Prerequisites)
		{
			if (GetSkillRank(Pre) > 0) ++Met;
		}
		const bool bOk = Node->bRequireAllPrerequisites ? Met == Node->Prerequisites.Num() : Met > 0;
		if (!bOk) { OutReason = LHT8("Ch\306\260a m\341\273\237 node y\303\252u c\341\272\247u."); return false; }
	}
	OutReason = FText::GetEmpty();
	return true;
}

bool ULHBuffComponent::UnlockSkillNode(FName NodeId)
{
	FText Reason;
	if (!CanUnlockSkillNode(NodeId, Reason)) return false;
	SkillPoints -= SkillTree->FindNodePtr(NodeId)->Cost;
	SkillRanks.FindOrAdd(NodeId) += 1;
	MarkChanged();
	return true;
}

void ULHBuffComponent::ResetSkillTree()
{
	if (SkillTree)
	{
		for (const TPair<FName, int32>& Pair : SkillRanks)
		{
			if (const FLHSkillNode* Node = SkillTree->FindNodePtr(Pair.Key))
			{
				SkillPoints += Node->Cost * Pair.Value;
			}
		}
	}
	SkillRanks.Empty();
	MarkChanged();
}

// ---------------- Quick items ----------------

int32 ULHBuffComponent::GetQuickItemMaxCharges(int32 SlotIndex) const
{
	if (!QuickItems.IsValidIndex(SlotIndex) || !QuickItems[SlotIndex].Item) return 0;
	return FMath::Max(1, FMath::RoundToInt(GetStatValue(ELHBuffStat::QuickItemCharges, float(QuickItems[SlotIndex].Item->MaxCharges))));
}

void ULHBuffComponent::SetQuickItem(int32 SlotIndex, ULHQuickItemDefinition* Item)
{
	if (SlotIndex < 0) return;
	if (QuickItems.Num() <= SlotIndex) QuickItems.SetNum(SlotIndex + 1);
	QuickItems[SlotIndex].Item = Item;
	QuickItems[SlotIndex].CooldownRemaining = 0.f;
	QuickItems[SlotIndex].Charges = GetQuickItemMaxCharges(SlotIndex);
	MarkChanged();
}

void ULHBuffComponent::RefillQuickItems(bool bSavePointOnly)
{
	for (int32 I = 0; I < QuickItems.Num(); ++I)
	{
		const ULHQuickItemDefinition* Item = QuickItems[I].Item;
		if (Item && (!bSavePointOnly || Item->bRefillAtSavePoint))
		{
			QuickItems[I].Charges = GetQuickItemMaxCharges(I);
		}
	}
	MarkChanged();
}

bool ULHBuffComponent::UseQuickItem(int32 SlotIndex)
{
	if (!QuickItems.IsValidIndex(SlotIndex)) return false;
	FLHQuickItemSlot& Slot = QuickItems[SlotIndex];
	ULHQuickItemDefinition* Item = Slot.Item;
	if (!Item || Slot.Charges == 0 || Slot.CooldownRemaining > 0.f) return false;
	if (Slot.Charges > 0) --Slot.Charges;
	Slot.CooldownRemaining = FMath::Max(0.f, GetStatValue(ELHBuffStat::QuickItemCooldown, Item->Cooldown));
	if (Item->UseMontage)
	{
		if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			Character->PlayAnimMontage(Item->UseMontage);
		}
	}
	RunActions(Item->OnUse, true);
	if (Item->HasBuiltInBuff())
	{
		ApplyBuff(GetItemBuff(Item), 1);
	}
	OnQuickItemUsed.Broadcast(SlotIndex, Item);
	NotifyTrigger(ELHBuffTrigger::QuickItemUsed);
	MarkChanged();
	return true;
}

// ---------------- Timed buffs ----------------

ULHBuffDefinition* ULHBuffComponent::GetItemBuff(ULHQuickItemDefinition* Item)
{
	if (!Item) return nullptr;
	TObjectPtr<ULHBuffDefinition>& Buff = ItemBuffs.FindOrAdd(Item);
	if (!Buff)
	{
		const FName Name = MakeUniqueObjectName(this, ULHBuffDefinition::StaticClass(), FName(*(TEXT("ItemBuff_") + Item->GetName())));
		Buff = NewObject<ULHBuffDefinition>(this, Name, RF_Transient);
	}
	// Refresh every use so edits to the item asset show up without restarting.
	Buff->DisplayName = Item->DisplayName;
	Buff->Description = Item->Description;
	Buff->Icon = Item->Icon;
	Buff->bIsDebuff = false;
	Buff->bHiddenInHUD = false;
	Buff->Duration = Item->BuffDuration;
	Buff->MaxStacks = FMath::Max(1, Item->BuffMaxStacks);
	Buff->Stacking = Item->BuffStacking;
	Item->BuildBuffSpec(Buff->Spec);
	return Buff;
}

void ULHBuffComponent::ApplyBuff(ULHBuffDefinition* Buff, int32 Stacks)
{
	if (!Buff) return;
	const int32 Add = FMath::Max(1, Stacks);
	const float Remaining = Buff->Duration > 0.f ? Buff->Duration : -1.f;
	for (FLHActiveBuff& Active : ActiveBuffs)
	{
		if (Active.Buff != Buff) continue;
		switch (Buff->Stacking)
		{
		case ELHBuffStacking::Ignore:
			return;
		case ELHBuffStacking::Refresh:
			Active.Remaining = Remaining;
			break;
		case ELHBuffStacking::Stack:
			Active.Stacks = FMath::Min(Buff->MaxStacks, Active.Stacks + Add);
			Active.Remaining = Remaining;
			break;
		}
		OnBuffApplied.Broadcast(Buff, Active.Stacks);
		MarkChanged();
		return;
	}
	FLHActiveBuff New;
	New.Buff = Buff;
	New.Stacks = FMath::Min(Buff->MaxStacks, Add);
	New.Remaining = Remaining;
	New.Duration = Buff->Duration;
	ActiveBuffs.Add(New);
	OnBuffApplied.Broadcast(Buff, New.Stacks);
	MarkChanged();
}

void ULHBuffComponent::RemoveBuff(ULHBuffDefinition* Buff, bool bAllStacks)
{
	for (int32 I = ActiveBuffs.Num() - 1; I >= 0; --I)
	{
		if (ActiveBuffs[I].Buff != Buff) continue;
		if (bAllStacks || ActiveBuffs[I].Stacks <= 1)
		{
			ActiveBuffs.RemoveAt(I);
			OnBuffRemoved.Broadcast(Buff);
		}
		else
		{
			--ActiveBuffs[I].Stacks;
		}
		MarkChanged();
		return;
	}
}

int32 ULHBuffComponent::GetBuffStacks(ULHBuffDefinition* Buff) const
{
	for (const FLHActiveBuff& Active : ActiveBuffs)
	{
		if (Active.Buff == Buff) return Active.Stacks;
	}
	return 0;
}

// ---------------- Triggers & actions ----------------

float ULHBuffComponent::GetHealthPercent() const
{
	UObject* Stats = FindOwnerComponent(TEXT("BP_StatsComponent"));
	double HP = 0.0, MaxHP = 0.0;
	if (LHReadNumber(Stats, TEXT("CurrentHP"), HP) && LHReadMaxStat(Stats, ELHBuffStat::Vitality, MaxHP) && MaxHP > 0.0)
	{
		return float(HP / MaxHP);
	}
	return 1.f;
}

void ULHBuffComponent::NotifyTrigger(ELHBuffTrigger Trigger, FName CustomName)
{
	if (Trigger == ELHBuffTrigger::None || TriggerDepth > 4) return;
	++TriggerDepth;
	const int32 Form = GetCurrentFormIndex();
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const float HealthPct = GetHealthPercent() * 100.f;

	TArray<FLHSpecRef> Sources;
	GatherSources(Sources);
	TArray<const FLHTriggeredEffect*> Matched;
	for (const FLHSpecRef& Src : Sources)
	{
		for (const FLHTriggeredEffect& E : Src.Spec->Effects)
		{
			if (E.Trigger != Trigger) continue;
			if (Trigger == ELHBuffTrigger::Custom && E.CustomTrigger != CustomName) continue;
			if (!ULHBuffLibrary::FormMatches(E.InForm, Form)) continue;
			if (Trigger == ELHBuffTrigger::FormSwitched && !ULHBuffLibrary::FormMatches(E.FromForm, SwitchFromForm)) continue;
			if (E.HealthBelowPercent > 0.f && HealthPct >= E.HealthBelowPercent) continue;
			if (Now < EffectReadyTime.FindRef(&E)) continue;
			if (E.Chance < 1.f && FMath::FRand() > E.Chance) continue;
			Matched.Add(&E);
		}
	}
	for (const FLHTriggeredEffect* E : Matched)
	{
		if (E->Cooldown > 0.f) EffectReadyTime.Add(E, Now + E->Cooldown);
		RunActions(E->Actions, false);
	}
	--TriggerDepth;
}

void ULHBuffComponent::RunActions(const TArray<FLHEffectAction>& Actions, bool bIsQuickItem)
{
	// Copy: an action may change ActiveBuffs, which can own the array being iterated.
	const TArray<FLHEffectAction> Copy = Actions;
	for (const FLHEffectAction& A : Copy)
	{
		RunAction(A, bIsQuickItem);
	}
}

void ULHBuffComponent::RunAction(const FLHEffectAction& A, bool bIsQuickItem)
{
	UObject* Stats = FindOwnerComponent(TEXT("BP_StatsComponent"));
	UObject* FormCombat = FindOwnerComponent(TEXT("BP_FormCombat"));
	AActor* Owner = GetOwner();
	UTVLHFormsComponent* Forms = Owner ? Owner->FindComponentByClass<UTVLHFormsComponent>() : nullptr;
	const float Potency = bIsQuickItem ? GetStatValue(ELHBuffStat::QuickItemPotency, 1.f) : 1.f;
	const float Healing = GetStatValue(ELHBuffStat::HealingReceived, 1.f);

	auto AddClamped = [this](UObject* Obj, FName Prop, float Delta, ELHBuffStat MaxStat, float DefaultMax)
	{
		double Cur = 0.0;
		if (!LHReadNumber(Obj, Prop, Cur)) return;
		const double Max = FMath::RoundToDouble(GetStatValue(MaxStat, DefaultMax));
		LHWriteNumber(Obj, Prop, FMath::Clamp(Cur + Delta, 0.0, Max));
	};

	switch (A.Action)
	{
	case ELHEffectAction::ApplyBuff:
		ApplyBuff(A.Buff, A.Stacks);
		break;
	case ELHEffectAction::RemoveBuff:
		RemoveBuff(A.Buff, true);
		break;
	case ELHEffectAction::HealFlat:
		LHCallNumberFunction(Stats, TEXT("Heal"), A.Value * Potency * Healing);
		break;
	case ELHEffectAction::HealPercent:
	{
		double MaxHP = 0.0;
		if (LHReadMaxStat(Stats, ELHBuffStat::Vitality, MaxHP))
		{
			LHCallNumberFunction(Stats, TEXT("Heal"), MaxHP * A.Value / 100.0 * Potency * Healing);
		}
		break;
	}
	case ELHEffectAction::RestoreStamina:
	{
		double Cur = 0.0, Max = 0.0;
		if (LHReadNumber(Stats, TEXT("CurrentStamina"), Cur) && LHReadMaxStat(Stats, ELHBuffStat::Stamina, Max))
		{
			LHWriteNumber(Stats, TEXT("CurrentStamina"), FMath::Clamp(Cur + A.Value * Potency, 0.0, Max));
		}
		break;
	}
	case ELHEffectAction::GainDivineEnergy:
	{
		double Cur = 0.0, Max = 0.0;
		if (LHReadNumber(Stats, TEXT("DivineEnergyCurrent"), Cur))
		{
			const bool bHasMax = LHReadNumber(Stats, TEXT("DivineEnergyMax"), Max);
			LHWriteNumber(Stats, TEXT("DivineEnergyCurrent"), bHasMax ? FMath::Clamp(Cur + A.Value * Potency, 0.0, Max) : Cur + A.Value * Potency);
		}
		break;
	}
	case ELHEffectAction::ReduceSwitchCooldown:
		if (Forms) Forms->ReduceSwitchCooldown(A.Value);
		break;
	case ELHEffectAction::ResetSwitchCooldown:
		if (Forms) Forms->ResetSwitchCooldown();
		break;
	case ELHEffectAction::AddRoosterKnives:
		AddClamped(FormCombat, TEXT("RoosterKnives"), A.Value, ELHBuffStat::RoosterKnifeMax, 6.f);
		break;
	case ELHEffectAction::AddElephantStacks:
		AddClamped(FormCombat, TEXT("ElephantStacks"), A.Value, ELHBuffStat::ElephantStackMax, 6.f);
		LHWriteNumber(FormCombat, TEXT("StackIdleTime"), 0.0);
		break;
	case ELHEffectAction::AddHorseMomentum:
		AddClamped(FormCombat, TEXT("HorseMomentum"), A.Value, ELHBuffStat::HorseMomentumMax, 6.f);
		break;
	case ELHEffectAction::EmpowerAvian:
		if (FormCombat)
		{
			if (FBoolProperty* Prop = FindFProperty<FBoolProperty>(FormCombat->GetClass(), TEXT("AvianEmpowered")))
			{
				Prop->SetPropertyValue_InContainer(FormCombat, true);
			}
		}
		break;
	case ELHEffectAction::RefillQuickItems:
		for (int32 I = 0; I < QuickItems.Num(); ++I)
		{
			const int32 Max = GetQuickItemMaxCharges(I);
			const int32 Gain = A.Value > 0.f ? FMath::Max(1, FMath::RoundToInt(A.Value)) : Max;
			QuickItems[I].Charges = FMath::Min(Max, FMath::Max(0, QuickItems[I].Charges) + Gain);
		}
		MarkChanged();
		break;
	case ELHEffectAction::FireEvent:
		OnBuffEvent.Broadcast(A.EventName, A.Value);
		break;
	}
}

// ---------------- Tick ----------------

void ULHBuffComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Age += DeltaTime;
	TickBuffs(DeltaTime);
	// LHFormsComponent applies the initial form ~0.25s after spawn; do not count that as a switch.
	if (Age > 0.5f)
	{
		TickFormTracking();
		TickResourceTriggers();
	}
	if (bApplyToOwnerStats)
	{
		SyncOwnerStats();
	}
	UpdateQuickInput();
}

void ULHBuffComponent::TickBuffs(float DeltaTime)
{
	bool bChanged = false;
	for (int32 I = ActiveBuffs.Num() - 1; I >= 0; --I)
	{
		FLHActiveBuff& B = ActiveBuffs[I];
		if (!B.Buff)
		{
			ActiveBuffs.RemoveAt(I);
			bChanged = true;
			continue;
		}
		if (B.Remaining < 0.f) continue;
		B.Remaining -= DeltaTime;
		if (B.Remaining <= 0.f)
		{
			ULHBuffDefinition* Expired = B.Buff;
			ActiveBuffs.RemoveAt(I);
			OnBuffRemoved.Broadcast(Expired);
			bChanged = true;
		}
	}
	for (FLHQuickItemSlot& Slot : QuickItems)
	{
		Slot.CooldownRemaining = FMath::Max(0.f, Slot.CooldownRemaining - DeltaTime);
	}
	if (bChanged) MarkChanged();
}

void ULHBuffComponent::TickFormTracking()
{
	const int32 Form = GetCurrentFormIndex();
	if (Form == INDEX_NONE) return;
	if (LastForm == INDEX_NONE)
	{
		LastForm = Form;
		return;
	}
	if (Form == LastForm) return;

	SwitchFromForm = LastForm;
	LastForm = Form;
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	FormHistory.Add(TPair<int32, double>(Form, Now));
	FormHistory.RemoveAll([this, Now](const TPair<int32, double>& Entry) { return Now - Entry.Value > FormCycleWindow; });

	NotifyTrigger(ELHBuffTrigger::FormSwitched);

	TSet<int32> Distinct;
	for (const TPair<int32, double>& Entry : FormHistory) Distinct.Add(Entry.Key);
	if (Distinct.Num() >= 4)
	{
		FormHistory.Reset();
		NotifyTrigger(ELHBuffTrigger::AllFormsCycled);
	}
	SwitchFromForm = INDEX_NONE;
}

void ULHBuffComponent::TickResourceTriggers()
{
	UObject* FormCombat = FindOwnerComponent(TEXT("BP_FormCombat"));
	if (!FormCombat) return;
	double Value = 0.0;
	if (LHReadNumber(FormCombat, TEXT("ElephantStacks"), Value))
	{
		const double Max = FMath::RoundToDouble(GetStatValue(ELHBuffStat::ElephantStackMax, 6.f));
		const bool bFull = Max > 0.0 && Value >= Max;
		if (bFull && !bElephantWasFull) NotifyTrigger(ELHBuffTrigger::ElephantStacksFull);
		bElephantWasFull = bFull;
	}
	if (LHReadNumber(FormCombat, TEXT("HorseMomentum"), Value))
	{
		const double Max = FMath::RoundToDouble(GetStatValue(ELHBuffStat::HorseMomentumMax, 6.f));
		const bool bFull = Max > 0.0 && Value >= Max;
		if (bFull && !bHorseWasFull) NotifyTrigger(ELHBuffTrigger::HorseMomentumFull);
		bHorseWasFull = bFull;
	}
}

bool ULHBuffComponent::SyncNumber(FName Key, FNumericProperty* Prop, void* ValuePtr, TFunctionRef<double(double)> Compute)
{
	if (!Prop || !ValuePtr) return false;
	const double Current = LHReadNumeric(Prop, ValuePtr);
	FLHTrackedValue& T = Tracked.FindOrAdd(Key);
	// Anything that changed the value since our last write (level up, sprint toggle...) becomes the new base.
	if (!T.bValid || !FMath::IsNearlyEqual(Current, T.Written, 1e-4))
	{
		T.Base = Current;
	}
	const double Final = Compute(T.Base);
	bool bChanged = false;
	if (!FMath::IsNearlyEqual(Final, Current, 1e-6))
	{
		LHWriteNumeric(Prop, ValuePtr, Final);
		bChanged = true;
	}
	T.Written = LHReadNumeric(Prop, ValuePtr);
	T.bValid = true;
	return bChanged;
}

void ULHBuffComponent::SyncOwnerStats()
{
	const int32 Form = GetCurrentFormIndex();
	TArray<FLHSpecRef> Sources;
	GatherSources(Sources);
	auto StatFor = [&Sources](ELHBuffStat Stat, double Base, int32 InForm)
	{
		return double(ULHBuffLibrary::Accumulate(Sources, Stat, InForm).Apply(float(Base)));
	};
	const double DamageDealt = StatFor(ELHBuffStat::DamageDealt, 1.0, Form);
	const double DamageTaken = FMath::Max(0.05, StatFor(ELHBuffStat::DamageTaken, 1.0, Form));

	// BP_StatsComponent.MaxStat: damage = strength * scale, taken = 100 / (defense + 100).
	if (UObject* Stats = FindOwnerComponent(TEXT("BP_StatsComponent")))
	{
		if (FStructProperty* SP = FindFProperty<FStructProperty>(Stats->GetClass(), TEXT("MaxStat")))
		{
			void* StructPtr = SP->ContainerPtrToValuePtr<void>(Stats);
			for (TFieldIterator<FProperty> It(SP->Struct); It; ++It)
			{
				FNumericProperty* NumProp = CastField<FNumericProperty>(*It);
				const FString Authored = SP->Struct->GetAuthoredNameForField(*It);
				const ELHBuffStat Stat = LHStatForField(Authored);
				if (!NumProp || Stat == ELHBuffStat::None) continue;
				const FName Key(*(TEXT("MaxStat.") + Authored));
				void* ValuePtr = NumProp->ContainerPtrToValuePtr<void>(StructPtr);
				SyncNumber(Key, NumProp, ValuePtr, [&](double Base)
				{
					double V = StatFor(Stat, Base, Form);
					if (Stat == ELHBuffStat::Strength || Stat == ELHBuffStat::SpecialAtk)
					{
						V *= DamageDealt;
					}
					else if (Stat == ELHBuffStat::Defense || Stat == ELHBuffStat::SpecialDefense)
					{
						V = FMath::Max(0.0, (V + 100.0) / DamageTaken - 100.0);
					}
					return V;
				});
				if (Stat == ELHBuffStat::Vitality)
				{
					double HP = 0.0;
					const double MaxHP = LHReadNumeric(NumProp, ValuePtr);
					if (LHReadNumber(Stats, TEXT("CurrentHP"), HP) && HP > MaxHP)
					{
						LHWriteNumber(Stats, TEXT("CurrentHP"), MaxHP);
					}
				}
			}
		}
		if (FNumericProperty* Regen = LHFindNumeric(Stats, TEXT("StaminaRegenRate")))
		{
			SyncNumber(TEXT("StaminaRegenRate"), Regen, Regen->ContainerPtrToValuePtr<void>(Stats),
				[&](double Base) { return StatFor(ELHBuffStat::StaminaRegen, Base, Form); });
		}
	}

	// BP_FormCombat per-form defense windows.
	if (UObject* FormCombat = FindOwnerComponent(TEXT("BP_FormCombat")))
	{
		static const TCHAR* FormNames[4] = {TEXT("Avian"), TEXT("Elephant"), TEXT("Rooster"), TEXT("Horse")};
		for (int32 F = 0; F < 4; ++F)
		{
			const FName IFrameName(*FString::Printf(TEXT("DodgeIFrame_%s"), FormNames[F]));
			if (FNumericProperty* P = LHFindNumeric(FormCombat, IFrameName))
			{
				SyncNumber(IFrameName, P, P->ContainerPtrToValuePtr<void>(FormCombat),
					[&](double Base) { return FMath::Max(0.0, StatFor(ELHBuffStat::DodgeIFrame, Base, F)); });
			}
			const FName DeflectName(*FString::Printf(TEXT("DeflectWindow_%s"), FormNames[F]));
			if (FNumericProperty* P = LHFindNumeric(FormCombat, DeflectName))
			{
				SyncNumber(DeflectName, P, P->ContainerPtrToValuePtr<void>(FormCombat),
					[&](double Base) { return FMath::Max(0.0, StatFor(ELHBuffStat::DeflectWindow, Base, F)); });
			}
		}
	}

	// Move speed (BP toggles 400/600 for sprint; whatever it sets becomes the base).
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			if (FNumericProperty* P = FindFProperty<FNumericProperty>(UCharacterMovementComponent::StaticClass(), TEXT("MaxWalkSpeed")))
			{
				SyncNumber(TEXT("MaxWalkSpeed"), P, P->ContainerPtrToValuePtr<void>(Move),
					[&](double Base) { return FMath::Max(0.0, StatFor(ELHBuffStat::MoveSpeed, Base, Form)); });
			}
		}
	}
}

// ---------------- Input ----------------

void ULHBuffComponent::UpdateQuickInput()
{
	if (QuickItemKeys.Num() == 0) return;
	APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC && !PC->IsLocalController()) PC = nullptr;
	if (BoundController.Get() == PC) return;
	if (APlayerController* Old = BoundController.Get())
	{
		if (QuickInput) Old->PopInputComponent(QuickInput);
	}
	BoundController = PC;
	if (!PC) return;
	if (!QuickInput)
	{
		QuickInput = NewObject<UInputComponent>(this, TEXT("LHQuickItemInput"));
		QuickInput->Priority = 100;
		QuickInput->RegisterComponent();
		for (const FKey& Key : QuickItemKeys)
		{
			if (Key.IsValid())
			{
				QuickInput->BindKey(Key, IE_Pressed, this, &ULHBuffComponent::QuickKeyPressed);
			}
		}
	}
	PC->PushInputComponent(QuickInput);
}

void ULHBuffComponent::QuickKeyPressed(FKey Key)
{
	const int32 Index = QuickItemKeys.IndexOfByKey(Key);
	if (Index != INDEX_NONE)
	{
		UseQuickItem(Index);
	}
}

// ---------------- Save ----------------

FLHBuffSaveData ULHBuffComponent::MakeSaveData() const
{
	FLHBuffSaveData Data;
	for (ULHTalismanDefinition* T : OwnedTalismans) if (T) Data.OwnedTalismans.Add(TSoftObjectPtr<ULHTalismanDefinition>(T));
	for (ULHTalismanDefinition* T : EquippedTalismans) if (T) Data.EquippedTalismans.Add(TSoftObjectPtr<ULHTalismanDefinition>(T));
	Data.SkillRanks = SkillRanks;
	Data.SkillPoints = SkillPoints;
	for (const FLHQuickItemSlot& Slot : QuickItems)
	{
		Data.QuickItems.Add(TSoftObjectPtr<ULHQuickItemDefinition>(Slot.Item.Get()));
		Data.QuickItemCharges.Add(Slot.Charges);
	}
	return Data;
}

void ULHBuffComponent::LoadSaveData(const FLHBuffSaveData& Data)
{
	OwnedTalismans.Reset();
	EquippedTalismans.Reset();
	for (const TSoftObjectPtr<ULHTalismanDefinition>& T : Data.OwnedTalismans)
	{
		if (ULHTalismanDefinition* Loaded = T.LoadSynchronous()) OwnedTalismans.AddUnique(Loaded);
	}
	for (const TSoftObjectPtr<ULHTalismanDefinition>& T : Data.EquippedTalismans)
	{
		if (ULHTalismanDefinition* Loaded = T.LoadSynchronous()) EquippedTalismans.AddUnique(Loaded);
	}
	SkillRanks = Data.SkillRanks;
	SkillPoints = Data.SkillPoints;
	QuickItems.SetNum(Data.QuickItems.Num());
	for (int32 I = 0; I < Data.QuickItems.Num(); ++I)
	{
		QuickItems[I].Item = Data.QuickItems[I].LoadSynchronous();
		QuickItems[I].Charges = Data.QuickItemCharges.IsValidIndex(I) ? Data.QuickItemCharges[I] : GetQuickItemMaxCharges(I);
		QuickItems[I].CooldownRemaining = 0.f;
	}
	MarkChanged();
}
