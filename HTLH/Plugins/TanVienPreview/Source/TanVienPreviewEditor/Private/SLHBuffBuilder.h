#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "LHBuffTypes.h"

class IDetailsView;
class STextBlock;
class ULHSkillTreeDefinition;
class SLHSkillTreeGraph;
struct FLHSkillNode;
struct FPropertyChangedEvent;

struct FLHBuilderEntry
{
	TWeakObjectPtr<UObject> Asset;
	int32 Kind = 0; // 1 talisman, 2 quick item, 3 buff, 4 skill tree
	FString Name;
	bool bSimulate = false;
};

struct FLHSimNode
{
	TWeakObjectPtr<ULHSkillTreeDefinition> Tree;
	FName NodeId;
	FString Label;
	int32 MaxRank = 1;
	int32 Rank = 0;
};

struct FLHStatRow
{
	ELHBuffStat Stat = ELHBuffStat::None;
	FString Label;
	float Base[4] = {0.f, 0.f, 0.f, 0.f};
	float Final[4] = {0.f, 0.f, 0.f, 0.f};
};

typedef TSharedPtr<FLHBuilderEntry> FLHEntryPtr;
typedef TSharedPtr<FLHSimNode> FLHSimNodePtr;
typedef TSharedPtr<FLHStatRow> FLHStatRowPtr;

// Window > Tools > LH Buff Builder: browse/create talismans, quick items, buffs and skill trees,
// edit them, read the auto description, simulate a build across the 4 forms and validate data.
class SLHBuffBuilder : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLHBuffBuilder) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	// Library
	TArray<FLHEntryPtr> AllEntries;
	TArray<FLHEntryPtr> FilteredEntries;
	TSharedPtr<SListView<FLHEntryPtr>> AssetList;
	TArray<TSharedPtr<FString>> KindOptions;
	TSharedPtr<FString> SelectedKind;
	FString SearchText;
	FString FolderPath = TEXT("/Game/LacHong/Buffs");

	// Editing
	TSharedPtr<IDetailsView> Details;
	TWeakObjectPtr<UObject> SelectedAsset;
	FText SelectedDescription;

	// Skill tree diagram
	TSharedPtr<SLHSkillTreeGraph> TreeGraph;
	FText NodeInfo;

	// Simulation
	TArray<FLHSimNodePtr> SimNodes;
	TSharedPtr<SListView<FLHSimNodePtr>> SimNodeList;
	TArray<FLHStatRowPtr> StatRows;
	TSharedPtr<SListView<FLHStatRowPtr>> StatList;
	int32 SimSlots = 3;
	FText SlotSummary;
	FText EffectSummary;
	FText ValidationSummary;
	FText StatusText;

	TSharedRef<SWidget> BuildLibraryPanel();
	TSharedRef<SWidget> BuildEditorPanel();
	TSharedRef<SWidget> BuildSimulatorPanel();

	TSharedRef<ITableRow> GenerateAssetRow(FLHEntryPtr Item, const TSharedRef<STableViewBase>& Owner);
	TSharedRef<ITableRow> GenerateSimNodeRow(FLHSimNodePtr Item, const TSharedRef<STableViewBase>& Owner);
	TSharedRef<ITableRow> GenerateStatRow(FLHStatRowPtr Item, const TSharedRef<STableViewBase>& Owner);

	void RefreshAssets();
	void ApplyFilter();
	void OnAssetSelected(FLHEntryPtr Item, ESelectInfo::Type Info);
	void OnPropertiesChanged(const FPropertyChangedEvent& Event);
	void UpdateDescription();
	void RebuildSimNodes();
	void Recompute();
	void Validate();

	FReply CreateAsset(UClass* Class, FString BaseName);
	FReply DuplicateSelected();
	FReply SaveAll();
	FReply BrowseToSelected();
	FReply PushToPIE();
	FReply ClearSimulation();
	void SelectAsset(UObject* Asset);

	ULHSkillTreeDefinition* GetSelectedTree() const;
	int32 GetSimRank(ULHSkillTreeDefinition* Tree, FName NodeId) const;
	void CycleSimRank(FName NodeId);
	void UpdateNodeInfo();
	FReply AddNode();
	FReply AutoLayout();
	static FString DescribeNode(const FLHSkillNode& Node);

	static FString KindName(int32 Kind);
	static FLinearColor KindColor(int32 Kind);
};
