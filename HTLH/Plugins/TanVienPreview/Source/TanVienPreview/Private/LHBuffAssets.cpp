#include "LHBuffAssets.h"

bool ULHQuickItemDefinition::HasBuiltInBuff() const
{
	return !FMath::IsNearlyZero(AtkBonusPercent)
		|| !FMath::IsNearlyZero(DamageDealtBonusPercent)
		|| !FMath::IsNearlyZero(DefenseBonusPercent);
}

void ULHQuickItemDefinition::BuildBuffSpec(FLHBuffSpec& OutSpec) const
{
	OutSpec.Modifiers.Reset();
	OutSpec.Effects.Reset();
	auto Add = [&OutSpec](ELHBuffStat Stat, float Percent)
	{
		if (FMath::IsNearlyZero(Percent)) return;
		FLHStatModifier& M = OutSpec.Modifiers.AddDefaulted_GetRef();
		M.Stat = Stat;
		M.Op = ELHModOp::AddPercent;
		M.Value = Percent;
		M.Form = ELHFormFilter::Any;
	};
	Add(ELHBuffStat::Strength, AtkBonusPercent);
	Add(ELHBuffStat::DamageDealt, DamageDealtBonusPercent);
	Add(ELHBuffStat::Defense, DefenseBonusPercent);
}

const FLHSkillNode* ULHSkillTreeDefinition::FindNodePtr(FName NodeId) const
{
	for (const FLHSkillNode& Node : Nodes)
	{
		if (Node.NodeId == NodeId)
		{
			return &Node;
		}
	}
	return nullptr;
}

bool ULHSkillTreeDefinition::FindNode(FName NodeId, FLHSkillNode& OutNode) const
{
	if (const FLHSkillNode* Node = FindNodePtr(NodeId))
	{
		OutNode = *Node;
		return true;
	}
	return false;
}
