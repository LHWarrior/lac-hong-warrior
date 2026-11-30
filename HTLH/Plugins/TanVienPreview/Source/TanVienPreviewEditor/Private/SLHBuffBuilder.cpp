#include "SLHBuffBuilder.h"
#include "LHBuffAssets.h"
#include "LHBuffComponent.h"
#include "SLHSkillTreeGraph.h"

#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Styling/AppStyle.h"

#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Factories/DataAssetFactory.h"
#include "FileHelpers.h"
#include "Editor.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

namespace LHBuilderPrivate
{
	// UTF-8 literals (octal-escaped so the compiler code page does not matter).
	static FString LHBU8(const char* Utf8) { return FString(reinterpret_cast<const UTF8CHAR*>(Utf8)); }
	static FText LHBT8(const char* Utf8) { return FText::FromString(LHBU8(Utf8)); }

	static FString LHBFormat(ELHBuffStat Stat, float V)
	{
		if (Stat != ELHBuffStat::None && !ULHBuffLibrary::IsFractionalStat(Stat))
		{
			return FString::Printf(TEXT("%d"), FMath::RoundToInt(V));
		}
		FString S = FString::Printf(TEXT("%.2f"), V);
		while (S.EndsWith(TEXT("0"))) S.LeftChopInline(1);
		if (S.EndsWith(TEXT("."))) S.LeftChopInline(1);
		return S;
	}

	static FString LHBName(const FText& DisplayName, const UObject* Asset)
	{
		return DisplayName.IsEmpty() ? (Asset ? Asset->GetName() : FString()) : DisplayName.ToString();
	}

	static FString LHBBranch(ELHSkillBranch B)
	{
		switch (B)
		{
		case ELHSkillBranch::Avian: return TEXT("Avian");
		case ELHSkillBranch::Elephant: return TEXT("Elephant");
		case ELHSkillBranch::Rooster: return TEXT("Rooster");
		case ELHSkillBranch::Horse: return TEXT("Horse");
		case ELHSkillBranch::Rotation: return LHBU8("Xoay form");
		default: return LHBU8("Chung");
		}
	}

	static FString LHBIndent(const FString& Text, const FString& Prefix)
	{
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		for (FString& L : Lines) L = Prefix + L;
		return FString::Join(Lines, TEXT("\n"));
	}

	static const FName ColStat(TEXT("Stat"));
	static const FName ColForm[4] = {FName(TEXT("Avian")), FName(TEXT("Elephant")), FName(TEXT("Rooster")), FName(TEXT("Horse"))};
}
using namespace LHBuilderPrivate;

// ---------------------------------------------------------------------------------------------
class SLHStatRowWidget : public SMultiColumnTableRow<FLHStatRowPtr>
{
public:
	SLATE_BEGIN_ARGS(SLHStatRowWidget) {}
		SLATE_ARGUMENT(FLHStatRowPtr, Row)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwner)
	{
		Row = InArgs._Row;
		SMultiColumnTableRow<FLHStatRowPtr>::Construct(FSuperRowType::FArguments(), InOwner);
	}

	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& Column) override
	{
		if (!Row.IsValid())
		{
			return SNullWidget::NullWidget;
		}
		if (Column == ColStat)
		{
			return SNew(SBox).Padding(FMargin(4.f, 2.f))
			[
				SNew(STextBlock).Text(FText::FromString(Row->Label))
			];
		}
		int32 F = 0;
		for (int32 I = 0; I < 4; ++I)
		{
			if (Column == ColForm[I]) F = I;
		}
		const bool bChanged = !FMath::IsNearlyEqual(Row->Base[F], Row->Final[F], 0.0001f);
		const FString Text = bChanged
			? LHBFormat(Row->Stat, Row->Base[F]) + LHBU8(" \342\206\222 ") + LHBFormat(Row->Stat, Row->Final[F])
			: LHBFormat(Row->Stat, Row->Final[F]);
		return SNew(SBox).Padding(FMargin(4.f, 2.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(Text))
			.ColorAndOpacity(bChanged ? FSlateColor(FLinearColor(0.45f, 0.9f, 0.55f)) : FSlateColor::UseSubduedForeground())
		];
	}

private:
	FLHStatRowPtr Row;
};

// ---------------------------------------------------------------------------------------------
FString SLHBuffBuilder::KindName(int32 Kind)
{
	switch (Kind)
	{
	case 1: return TEXT("Talisman");
	case 2: return TEXT("Quick Item");
	case 3: return TEXT("Buff");
	case 4: return TEXT("Skill Tree");
	default: return TEXT("?");
	}
}

FLinearColor SLHBuffBuilder::KindColor(int32 Kind)
{
	switch (Kind)
	{
	case 1: return FLinearColor(0.95f, 0.75f, 0.3f);
	case 2: return FLinearColor(0.4f, 0.85f, 0.95f);
	case 3: return FLinearColor(0.75f, 0.55f, 0.95f);
	case 4: return FLinearColor(0.5f, 0.9f, 0.5f);
	default: return FLinearColor::White;
	}
}

void SLHBuffBuilder::Construct(const FArguments& InArgs)
{
	KindOptions.Add(MakeShared<FString>(LHBU8("T\341\272\245t c\341\272\243")));
	KindOptions.Add(MakeShared<FString>(TEXT("Talisman")));
	KindOptions.Add(MakeShared<FString>(TEXT("Quick Item")));
	KindOptions.Add(MakeShared<FString>(TEXT("Buff")));
	KindOptions.Add(MakeShared<FString>(TEXT("Skill Tree")));
	SelectedKind = KindOptions[0];

	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	FDetailsViewArgs Args;
	Args.bHideSelectionTip = true;
	Args.bAllowSearch = true;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	Details = PropertyModule.CreateDetailView(Args);
	Details->OnFinishedChangingProperties().AddSP(this, &SLHBuffBuilder::OnPropertiesChanged);

	TreeGraph = SNew(SLHSkillTreeGraph);
	TreeGraph->OnNodeSelected = [this](FName) { UpdateNodeInfo(); };
	TreeGraph->GetSimRank = [this](FName Id) { return GetSimRank(TreeGraph->GetTree(), Id); };
	TreeGraph->OnNodeDoubleClicked = [this](FName Id) { CycleSimRank(Id); };
	TreeGraph->OnTreeEdited = [this]() { Details->ForceRefresh(); UpdateDescription(); UpdateNodeInfo(); };

	StatusText = LHBT8("Tick \303\264 vu\303\264ng c\341\272\241nh asset \304\221\341\273\203 \304\221\306\260a v\303\240o m\303\264 ph\341\273\217ng. S\341\273\255a thu\341\273\231c t\303\255nh \341\273\237 gi\341\273\257a, b\341\272\243ng b\303\252n ph\341\272\243i t\341\273\261 c\341\272\255p nh\341\272\255t.");

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(6.f, 4.f)
		[
			SNew(STextBlock)
			.Text_Lambda([this]() { return StatusText; })
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SSplitter)
			+ SSplitter::Slot().Value(0.24f)[BuildLibraryPanel()]
			+ SSplitter::Slot().Value(0.38f)[BuildEditorPanel()]
			+ SSplitter::Slot().Value(0.38f)[BuildSimulatorPanel()]
		]
	];

	RefreshAssets();
}

TSharedRef<SWidget> SLHBuffBuilder::BuildLibraryPanel()
{
	return SNew(SBorder)
	.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.GroupBorder")))
	.Padding(4.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(STextBlock).Text(LHBT8("Th\306\260 vi\341\273\207n")).Font(FAppStyle::GetFontStyle(TEXT("HeadingExtraSmall")))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 4.f, 0.f)
			[
				SNew(STextBlock).Text(LHBT8("Th\306\260 m\341\273\245c t\341\272\241o m\341\273\233i"))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(FolderPath); })
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type) { FolderPath = T.ToString(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SUniformGridPanel).SlotPadding(FMargin(2.f))
			+ SUniformGridPanel::Slot(0, 0)
			[
				SNew(SButton).Text(FText::FromString(TEXT("+ Talisman")))
				.OnClicked_Lambda([this]() { return CreateAsset(ULHTalismanDefinition::StaticClass(), TEXT("TAL_New")); })
			]
			+ SUniformGridPanel::Slot(1, 0)
			[
				SNew(SButton).Text(FText::FromString(TEXT("+ Quick Item")))
				.OnClicked_Lambda([this]() { return CreateAsset(ULHQuickItemDefinition::StaticClass(), TEXT("QI_New")); })
			]
			+ SUniformGridPanel::Slot(0, 1)
			[
				SNew(SButton).Text(FText::FromString(TEXT("+ Buff")))
				.OnClicked_Lambda([this]() { return CreateAsset(ULHBuffDefinition::StaticClass(), TEXT("BUFF_New")); })
			]
			+ SUniformGridPanel::Slot(1, 1)
			[
				SNew(SButton).Text(FText::FromString(TEXT("+ Skill Tree")))
				.OnClicked_Lambda([this]() { return CreateAsset(ULHSkillTreeDefinition::StaticClass(), TEXT("ST_New")); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SSearchBox)
				.OnTextChanged_Lambda([this](const FText& T) { SearchText = T.ToString(); ApplyFilter(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&KindOptions)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> Option) -> TSharedRef<SWidget> { return SNew(STextBlock).Text(FText::FromString(*Option)); })
				.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Option, ESelectInfo::Type) { if (Option.IsValid()) { SelectedKind = Option; ApplyFilter(); } })
				[
					SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(SelectedKind.IsValid() ? *SelectedKind : FString()); })
				]
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(2.f)
		[
			SAssignNew(AssetList, SListView<FLHEntryPtr>)
			.ListItemsSource(&FilteredEntries)
			.SelectionMode(ESelectionMode::Single)
			.OnGenerateRow(this, &SLHBuffBuilder::GenerateAssetRow)
			.OnSelectionChanged(this, &SLHBuffBuilder::OnAssetSelected)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SUniformGridPanel).SlotPadding(FMargin(2.f))
			+ SUniformGridPanel::Slot(0, 0)
			[
				SNew(SButton).Text(LHBT8("L\303\240m m\341\273\233i")).OnClicked_Lambda([this]() { RefreshAssets(); return FReply::Handled(); })
			]
			+ SUniformGridPanel::Slot(1, 0)
			[
				SNew(SButton).Text(LHBT8("Nh\303\242n b\341\272\243n")).OnClicked(this, &SLHBuffBuilder::DuplicateSelected)
			]
			+ SUniformGridPanel::Slot(0, 1)
			[
				SNew(SButton).Text(LHBT8("T\303\254m trong Content")).OnClicked(this, &SLHBuffBuilder::BrowseToSelected)
			]
			+ SUniformGridPanel::Slot(1, 1)
			[
				SNew(SButton).Text(LHBT8("L\306\260u t\341\272\245t c\341\272\243")).OnClicked(this, &SLHBuffBuilder::SaveAll)
			]
		]
	];
}

TSharedRef<SWidget> SLHBuffBuilder::BuildEditorPanel()
{
	return SNew(SBorder)
	.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.GroupBorder")))
	.Padding(4.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(STextBlock).Text(LHBT8("M\303\264 t\341\272\243 t\341\273\261 sinh")).Font(FAppStyle::GetFontStyle(TEXT("HeadingExtraSmall")))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SBorder)
			.Visibility_Lambda([this]() { return GetSelectedTree() ? EVisibility::Collapsed : EVisibility::Visible; })
			.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.DarkGroupBorder")))
			.Padding(6.f)
			[
				SNew(SBox).MaxDesiredHeight(240.f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SNew(STextBlock)
						.AutoWrapText(true)
						.Text_Lambda([this]() { return SelectedDescription; })
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this]() { return GetSelectedTree() ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(LHBT8("S\306\241 \304\221\341\273\223 c\303\242y")).Font(FAppStyle::GetFontStyle(TEXT("HeadingExtraSmall")))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)
				[
					SNew(SButton).Text(FText::FromString(TEXT("+ Node")))
					.ToolTipText(LHBT8("Th\303\252m node m\341\273\233i. N\341\272\277u \304\221ang ch\341\273\215n m\341\273\231t node, node m\341\273\233i s\341\272\275 n\341\272\261m b\303\252n ph\341\272\243i v\303\240 y\303\252u c\341\272\247u node \304\221\303\263."))
					.OnClicked(this, &SLHBuffBuilder::AddNode)
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)
				[
					SNew(SButton).Text(LHBT8("S\341\272\257p x\341\272\277p t\341\273\261 \304\221\341\273\231ng"))
					.ToolTipText(LHBT8("X\341\272\277p node theo t\341\272\247ng: node kh\303\264ng c\303\263 y\303\252u c\341\272\247u \341\273\237 c\341\273\231t \304\221\341\272\247u, node ph\341\273\245 thu\341\273\231c \341\273\237 c\303\241c c\341\273\231t sau."))
					.OnClicked(this, &SLHBuffBuilder::AutoLayout)
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)
				[
					SNew(SButton).Text(LHBT8("V\341\273\253a khung"))
					.OnClicked_Lambda([this]() { if (TreeGraph.IsValid()) TreeGraph->FrameAll(); return FReply::Handled(); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).HeightOverride(380.f)
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.DarkGroupBorder")))
					.Padding(1.f)
					[
						TreeGraph.ToSharedRef()
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f)
			[
				SNew(STextBlock)
				.Text(LHBT8("Click: ch\341\273\215n node \302\267 K\303\251o: di chuy\341\273\203n \302\267 Double-click: +1 c\341\272\245p m\303\264 ph\341\273\217ng \302\267 Chu\341\273\231t ph\341\272\243i k\303\251o: di chuy\341\273\203n khung \302\267 L\304\203n chu\341\273\231t: ph\303\263ng to/nh\341\273\217"))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.DarkGroupBorder")))
				.Padding(6.f)
				[
					SNew(SBox).MaxDesiredHeight(160.f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return NodeInfo; })
						]
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 6.f, 2.f, 2.f)
		[
			SNew(STextBlock).Text(LHBT8("Thu\341\273\231c t\303\255nh")).Font(FAppStyle::GetFontStyle(TEXT("HeadingExtraSmall")))
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			Details.ToSharedRef()
		]
	];
}

TSharedRef<SWidget> SLHBuffBuilder::BuildSimulatorPanel()
{
	TSharedRef<SHeaderRow> Header = SNew(SHeaderRow)
		+ SHeaderRow::Column(ColStat).DefaultLabel(LHBT8("Ch\341\273\211 s\341\273\221")).FillWidth(0.32f)
		+ SHeaderRow::Column(ColForm[0]).DefaultLabel(FText::FromString(TEXT("Avian"))).FillWidth(0.17f)
		+ SHeaderRow::Column(ColForm[1]).DefaultLabel(FText::FromString(TEXT("Elephant"))).FillWidth(0.17f)
		+ SHeaderRow::Column(ColForm[2]).DefaultLabel(FText::FromString(TEXT("Rooster"))).FillWidth(0.17f)
		+ SHeaderRow::Column(ColForm[3]).DefaultLabel(FText::FromString(TEXT("Horse"))).FillWidth(0.17f);

	return SNew(SBorder)
	.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.GroupBorder")))
	.Padding(4.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(STextBlock).Text(LHBT8("M\303\264 ph\341\273\217ng build")).Font(FAppStyle::GetFontStyle(TEXT("HeadingExtraSmall")))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(LHBT8("S\341\273\221 \303\264 talisman"))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SBox).WidthOverride(60.f)
				[
					SNew(SSpinBox<int32>)
					.MinValue(0).MaxValue(20)
					.Value_Lambda([this]() { return SimSlots; })
					.OnValueChanged_Lambda([this](int32 V) { SimSlots = V; Recompute(); })
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text_Lambda([this]() { return SlotSummary; })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 6.f, 2.f, 2.f)
		[
			SNew(STextBlock).Text(LHBT8("Node k\341\273\271 n\304\203ng (ch\341\273\215n c\341\272\245p) \342\200\224 t\341\273\253 c\303\241c Skill Tree \304\221ang tick"))
		]
		+ SVerticalBox::Slot().FillHeight(0.22f).Padding(2.f)
		[
			SAssignNew(SimNodeList, SListView<FLHSimNodePtr>)
			.ListItemsSource(&SimNodes)
			.SelectionMode(ESelectionMode::None)
			.OnGenerateRow(this, &SLHBuffBuilder::GenerateSimNodeRow)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 6.f, 2.f, 2.f)
		[
			SNew(STextBlock).Text(LHBT8("Ch\341\273\211 s\341\273\221 cu\341\273\221i theo form (g\341\273\221c \342\206\222 sau buff)"))
		]
		+ SVerticalBox::Slot().FillHeight(0.4f).Padding(2.f)
		[
			SAssignNew(StatList, SListView<FLHStatRowPtr>)
			.ListItemsSource(&StatRows)
			.SelectionMode(ESelectionMode::None)
			.HeaderRow(Header)
			.OnGenerateRow(this, &SLHBuffBuilder::GenerateStatRow)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 6.f, 2.f, 2.f)
		[
			SNew(STextBlock).Text(LHBT8("Hi\341\273\207u \341\273\251ng k\303\255ch ho\341\272\241t"))
		]
		+ SVerticalBox::Slot().FillHeight(0.19f).Padding(2.f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.DarkGroupBorder")))
			.Padding(4.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return EffectSummary; })
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 6.f, 2.f, 2.f)
		[
			SNew(STextBlock).Text(LHBT8("Ki\341\273\203m tra d\341\273\257 li\341\273\207u"))
		]
		+ SVerticalBox::Slot().FillHeight(0.19f).Padding(2.f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush(TEXT("ToolPanel.DarkGroupBorder")))
			.Padding(4.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return ValidationSummary; })
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f)
		[
			SNew(SUniformGridPanel).SlotPadding(FMargin(2.f))
			+ SUniformGridPanel::Slot(0, 0)
			[
				SNew(SButton).Text(LHBT8("B\341\273\217 ch\341\273\215n m\303\264 ph\341\273\217ng")).OnClicked(this, &SLHBuffBuilder::ClearSimulation)
			]
			+ SUniformGridPanel::Slot(1, 0)
			[
				SNew(SButton)
				.Text(LHBT8("\304\220\341\272\251y build v\303\240o nh\303\242n v\341\272\255t (PIE)"))
				.ToolTipText(LHBT8("Khi \304\221ang Play: trang b\341\273\213 talisman, \304\221\341\272\267t c\341\272\245p skill, \303\241p buff v\303\240 quick item \304\221ang tick l\303\252n LHBuffComponent c\341\273\247a nh\303\242n v\341\272\255t."))
				.OnClicked(this, &SLHBuffBuilder::PushToPIE)
			]
		]
	];
}

// ---------------------------------------------------------------------------------------------
TSharedRef<ITableRow> SLHBuffBuilder::GenerateAssetRow(FLHEntryPtr Item, const TSharedRef<STableViewBase>& Owner)
{
	return SNew(STableRow<FLHEntryPtr>, Owner)
	.Padding(FMargin(2.f, 1.f))
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SCheckBox)
			.ToolTipText(LHBT8("\304\220\306\260a v\303\240o m\303\264 ph\341\273\217ng"))
			.IsChecked_Lambda([Item]() { return Item->bSimulate ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this, Item](ECheckBoxState State)
			{
				Item->bSimulate = State == ECheckBoxState::Checked;
				if (Item->Kind == 4) RebuildSimNodes();
				Recompute();
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f)
		[
			SNew(SBox).WidthOverride(72.f)
			[
				SNew(STextBlock).Text(FText::FromString(KindName(Item->Kind))).ColorAndOpacity(FSlateColor(KindColor(Item->Kind)))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Item->Name))
		]
	];
}

TSharedRef<ITableRow> SLHBuffBuilder::GenerateSimNodeRow(FLHSimNodePtr Item, const TSharedRef<STableViewBase>& Owner)
{
	return SNew(STableRow<FLHSimNodePtr>, Owner)
	.Padding(FMargin(2.f, 1.f))
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Item->Label))
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(64.f)
			[
				SNew(SSpinBox<int32>)
				.MinValue(0)
				.MaxValue(Item->MaxRank)
				.Value_Lambda([Item]() { return Item->Rank; })
				.OnValueChanged_Lambda([this, Item](int32 V) { Item->Rank = V; Recompute(); })
			]
		]
	];
}

TSharedRef<ITableRow> SLHBuffBuilder::GenerateStatRow(FLHStatRowPtr Item, const TSharedRef<STableViewBase>& Owner)
{
	return SNew(SLHStatRowWidget, Owner).Row(Item);
}

// ---------------------------------------------------------------------------------------------
void SLHBuffBuilder::RefreshAssets()
{
	TSet<FSoftObjectPath> Checked;
	for (const FLHEntryPtr& E : AllEntries)
	{
		if (E->bSimulate && E->Asset.IsValid()) Checked.Add(FSoftObjectPath(E->Asset.Get()));
	}
	AllEntries.Reset();

	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	UClass* Classes[4] = {ULHTalismanDefinition::StaticClass(), ULHQuickItemDefinition::StaticClass(), ULHBuffDefinition::StaticClass(), ULHSkillTreeDefinition::StaticClass()};
	for (int32 K = 0; K < 4; ++K)
	{
		TArray<FAssetData> Found;
		Registry.GetAssetsByClass(Classes[K]->GetClassPathName(), Found, true);
		for (const FAssetData& Data : Found)
		{
			UObject* Asset = Data.GetAsset();
			if (!Asset) continue;
			TSharedPtr<FLHBuilderEntry> Entry = MakeShared<FLHBuilderEntry>();
			Entry->Asset = Asset;
			Entry->Kind = K + 1;
			Entry->Name = Data.AssetName.ToString();
			Entry->bSimulate = Checked.Contains(FSoftObjectPath(Asset));
			AllEntries.Add(Entry);
		}
	}
	AllEntries.Sort([](const FLHEntryPtr& A, const FLHEntryPtr& B)
	{
		return A->Kind != B->Kind ? A->Kind < B->Kind : A->Name < B->Name;
	});

	ApplyFilter();
	RebuildSimNodes();
	Recompute();
	UpdateDescription();
}

void SLHBuffBuilder::ApplyFilter()
{
	const int32 KindIndex = KindOptions.IndexOfByKey(SelectedKind);
	FilteredEntries.Reset();
	for (const FLHEntryPtr& E : AllEntries)
	{
		if (KindIndex > 0 && E->Kind != KindIndex) continue;
		if (!SearchText.IsEmpty() && !E->Name.Contains(SearchText)) continue;
		FilteredEntries.Add(E);
	}
	if (AssetList.IsValid()) AssetList->RequestListRefresh();
}

void SLHBuffBuilder::OnAssetSelected(FLHEntryPtr Item, ESelectInfo::Type Info)
{
	SelectedAsset = Item.IsValid() ? Item->Asset : nullptr;
	Details->SetObject(SelectedAsset.Get());
	TreeGraph->SetTree(Cast<ULHSkillTreeDefinition>(SelectedAsset.Get()));
	UpdateDescription();
	UpdateNodeInfo();
}

void SLHBuffBuilder::OnPropertiesChanged(const FPropertyChangedEvent& Event)
{
	UpdateDescription();
	UpdateNodeInfo();
	if (Cast<ULHSkillTreeDefinition>(SelectedAsset.Get()))
	{
		RebuildSimNodes();
	}
	Recompute();
}

void SLHBuffBuilder::SelectAsset(UObject* Asset)
{
	for (const FLHEntryPtr& E : AllEntries)
	{
		if (E->Asset.Get() != Asset) continue;
		if (!FilteredEntries.Contains(E))
		{
			SearchText.Reset();
			SelectedKind = KindOptions[0];
			ApplyFilter();
		}
		AssetList->SetSelection(E);
		AssetList->RequestScrollIntoView(E);
		return;
	}
}

void SLHBuffBuilder::UpdateDescription()
{
	UObject* Obj = SelectedAsset.Get();
	FString S;
	if (const ULHTalismanDefinition* T = Cast<ULHTalismanDefinition>(Obj))
	{
		S = LHBName(T->DisplayName, T) + TEXT("\n");
		S += FString::Printf(TEXT("%s %d  \u00B7  %s %s  \u00B7  %s %s\n"),
			*LHBU8("\303\224:"), T->SlotCost, *LHBU8("C\341\272\245p:"), *ULHBuffLibrary::GetTierLabel(T->Tier).ToString(), *LHBU8("H\341\273\243p form:"), *ULHBuffLibrary::FormLabel(T->Affinity).ToString());
		if (!T->Description.IsEmpty()) S += T->Description.ToString() + TEXT("\n");
		S += TEXT("\n") + ULHBuffLibrary::DescribeSpec(T->Passive).ToString();
	}
	else if (const ULHBuffDefinition* B = Cast<ULHBuffDefinition>(Obj))
	{
		S = LHBName(B->DisplayName, B) + (B->bIsDebuff ? LHBU8(" (debuff)") : FString()) + TEXT("\n");
		S += B->Duration > 0.f ? FString::Printf(TEXT("%s %ss"), *LHBU8("Th\341\273\235i gian:"), *LHBFormat(ELHBuffStat::None, B->Duration)) : LHBU8("Th\341\273\235i gian: \304\221\341\272\277n khi b\341\273\213 x\303\263a");
		S += FString::Printf(TEXT("  \u00B7  %s %d\n"), *LHBU8("C\341\273\231ng d\341\273\223n t\341\273\221i \304\221a:"), B->MaxStacks);
		if (!B->Description.IsEmpty()) S += B->Description.ToString() + TEXT("\n");
		S += TEXT("\n") + ULHBuffLibrary::DescribeSpec(B->Spec).ToString();
		if (B->MaxStacks > 1)
		{
			S += TEXT("\n\n") + FString::Printf(TEXT("%s %d:\n"), *LHBU8("Khi \304\221\341\273\247"), B->MaxStacks) + ULHBuffLibrary::DescribeSpec(B->Spec, B->MaxStacks).ToString();
		}
	}
	else if (const ULHQuickItemDefinition* Q = Cast<ULHQuickItemDefinition>(Obj))
	{
		S = LHBName(Q->DisplayName, Q) + TEXT("\n");
		S += FString::Printf(TEXT("%s %d  \u00B7  %s %ss  \u00B7  %s %s\n"),
			*LHBU8("S\341\273\221 l\341\272\247n:"), Q->MaxCharges, *LHBU8("H\341\273\223i chi\303\252u:"), *LHBFormat(ELHBuffStat::None, Q->Cooldown),
			*LHBU8("N\341\272\241p l\341\272\241i \341\273\237 \304\221i\341\273\203m l\306\260u:"), Q->bRefillAtSavePoint ? *LHBU8("c\303\263") : *LHBU8("kh\303\264ng"));
		if (!Q->Description.IsEmpty()) S += Q->Description.ToString() + TEXT("\n");
		S += TEXT("\n") + LHBU8("Khi d\303\271ng:");
		for (const FLHEffectAction& A : Q->OnUse)
		{
			S += TEXT("\n") + LHBU8("\342\200\242 ") + ULHBuffLibrary::DescribeAction(A).ToString();
			if (A.Action == ELHEffectAction::ApplyBuff && A.Buff)
			{
				S += TEXT("\n") + LHBIndent(ULHBuffLibrary::DescribeSpec(A.Buff->Spec, A.Stacks).ToString(), TEXT("      "));
			}
		}
	}
	else if (const ULHSkillTreeDefinition* Tree = Cast<ULHSkillTreeDefinition>(Obj))
	{
		S = LHBName(Tree->DisplayName, Tree) + FString::Printf(TEXT("  \u00B7  %d node\n"), Tree->Nodes.Num());
		for (const FLHSkillNode& N : Tree->Nodes)
		{
			TArray<FString> Pre;
			for (const FName& P : N.Prerequisites) Pre.Add(P.ToString());
			S += TEXT("\n") + LHBU8("\342\227\206 ") + LHBName(N.DisplayName, nullptr) + TEXT(" [") + N.NodeId.ToString() + TEXT("]  ")
				+ LHBBranch(N.Branch) + FString::Printf(TEXT(" \u00B7 %s %d \u00B7 %s %d"), *LHBU8("gi\303\241"), N.Cost, *LHBU8("t\341\273\221i \304\221a c\341\272\245p"), N.MaxRank);
			if (Pre.Num() > 0)
			{
				S += TEXT(" \u00B7 ") + LHBU8(N.bRequireAllPrerequisites ? "c\341\272\247n t\341\272\245t c\341\272\243: " : "c\341\272\247n m\341\273\231t trong: ") + FString::Join(Pre, TEXT(", "));
			}
			const FString Spec = ULHBuffLibrary::DescribeSpec(N.PerRank).ToString();
			if (!Spec.IsEmpty()) S += TEXT("\n") + LHBIndent(Spec, TEXT("    "));
		}
	}
	else
	{
		S = LHBU8("Ch\341\273\215n m\341\273\231t asset \341\273\237 c\341\273\231t tr\303\241i.");
	}
	SelectedDescription = FText::FromString(S);
}

void SLHBuffBuilder::RebuildSimNodes()
{
	TMap<FString, int32> OldRanks;
	for (const FLHSimNodePtr& N : SimNodes)
	{
		if (N->Tree.IsValid()) OldRanks.Add(N->Tree->GetPathName() + TEXT(":") + N->NodeId.ToString(), N->Rank);
	}
	SimNodes.Reset();
	for (const FLHEntryPtr& E : AllEntries)
	{
		ULHSkillTreeDefinition* Tree = E->bSimulate ? Cast<ULHSkillTreeDefinition>(E->Asset.Get()) : nullptr;
		if (!Tree) continue;
		for (const FLHSkillNode& Node : Tree->Nodes)
		{
			TSharedPtr<FLHSimNode> Sim = MakeShared<FLHSimNode>();
			Sim->Tree = Tree;
			Sim->NodeId = Node.NodeId;
			Sim->MaxRank = FMath::Max(1, Node.MaxRank);
			Sim->Label = E->Name + TEXT(" / ") + LHBName(Node.DisplayName, nullptr) + TEXT(" [") + Node.NodeId.ToString() + TEXT("]");
			const int32* Old = OldRanks.Find(Tree->GetPathName() + TEXT(":") + Node.NodeId.ToString());
			Sim->Rank = Old ? FMath::Min(*Old, Sim->MaxRank) : 0;
			SimNodes.Add(Sim);
		}
	}
	if (SimNodeList.IsValid()) SimNodeList->RequestListRefresh();
}

void SLHBuffBuilder::Recompute()
{
	TArray<FLHSpecRef> Sources;
	int32 UsedSlots = 0;
	for (const FLHEntryPtr& E : AllEntries)
	{
		if (!E->bSimulate) continue;
		UObject* Obj = E->Asset.Get();
		if (const ULHTalismanDefinition* T = Cast<ULHTalismanDefinition>(Obj))
		{
			Sources.Add({&T->Passive, 1, E->Name});
			UsedSlots += T->SlotCost;
		}
		else if (const ULHBuffDefinition* B = Cast<ULHBuffDefinition>(Obj))
		{
			Sources.Add({&B->Spec, 1, E->Name});
		}
		else if (const ULHQuickItemDefinition* Q = Cast<ULHQuickItemDefinition>(Obj))
		{
			for (const FLHEffectAction& A : Q->OnUse)
			{
				if (A.Action == ELHEffectAction::ApplyBuff && A.Buff)
				{
					Sources.Add({&A.Buff->Spec, A.Stacks, E->Name + TEXT(" > ") + A.Buff->GetName()});
				}
			}
		}
	}
	for (const FLHSimNodePtr& N : SimNodes)
	{
		if (N->Rank <= 0 || !N->Tree.IsValid()) continue;
		if (const FLHSkillNode* Node = N->Tree->FindNodePtr(N->NodeId))
		{
			Sources.Add({&Node->PerRank, N->Rank, N->Label});
		}
	}

	StatRows.Reset();
	TSharedPtr<FLHStatRow> StrengthRow;
	TSharedPtr<FLHStatRow> DamageRow;
	for (int32 S = 1; S < int32(ELHBuffStat::MAX); ++S)
	{
		const ELHBuffStat Stat = ELHBuffStat(S);
		TSharedPtr<FLHStatRow> Row = MakeShared<FLHStatRow>();
		Row->Stat = Stat;
		Row->Label = ULHBuffLibrary::GetStatLabel(Stat).ToString();
		bool bAny = false;
		for (int32 F = 0; F < 4; ++F)
		{
			const FLHStatBreakdown B = ULHBuffLibrary::Accumulate(Sources, Stat, F);
			Row->Base[F] = ULHBuffLibrary::GetDefaultBaseValue(Stat, F);
			Row->Final[F] = B.Apply(Row->Base[F]);
			bAny |= !B.IsIdentity();
		}
		if (Stat == ELHBuffStat::Strength) StrengthRow = Row;
		if (Stat == ELHBuffStat::DamageDealt) DamageRow = Row;
		if (bAny) StatRows.Add(Row);
	}
	if (StatRows.Contains(StrengthRow) || StatRows.Contains(DamageRow))
	{
		TSharedPtr<FLHStatRow> Row = MakeShared<FLHStatRow>();
		Row->Stat = ELHBuffStat::Strength;
		Row->Label = LHBU8("\342\206\222 C\303\264ng th\341\273\261c t\341\272\277 (C\303\264ng \303\227 s\303\241t th\306\260\306\241ng g\303\242y ra)");
		for (int32 F = 0; F < 4; ++F)
		{
			Row->Base[F] = StrengthRow->Base[F] * DamageRow->Base[F];
			Row->Final[F] = StrengthRow->Final[F] * DamageRow->Final[F];
		}
		StatRows.Add(Row);
	}
	if (StatList.IsValid()) StatList->RequestListRefresh();

	TArray<FString> EffectLines;
	for (const FLHSpecRef& Src : Sources)
	{
		for (const FLHTriggeredEffect& Effect : Src.Spec->Effects)
		{
			EffectLines.Add(TEXT("[") + Src.SourceName + TEXT("] ") + ULHBuffLibrary::DescribeEffect(Effect).ToString());
		}
	}
	EffectSummary = EffectLines.Num() > 0 ? FText::FromString(FString::Join(EffectLines, TEXT("\n"))) : LHBT8("(kh\303\264ng c\303\263)");

	FString Slots = FString::Printf(TEXT("%s %d/%d"), *LHBU8("\304\220ang d\303\271ng"), UsedSlots, SimSlots);
	if (UsedSlots > SimSlots) Slots += LHBU8("  \342\200\224 V\306\257\341\273\242T S\341\273\220 \303\224!");
	SlotSummary = FText::FromString(Slots);

	Validate();
}

void SLHBuffBuilder::Validate()
{
	TArray<FString> Errors;
	TArray<FString> Warnings;

	auto CheckSpec = [&Errors, &Warnings](const FLHBuffSpec& Spec, const FString& Where)
	{
		for (const FLHStatModifier& M : Spec.Modifiers)
		{
			if (M.Stat == ELHBuffStat::None) Errors.Add(Where + LHBU8(": modifier ch\306\260a ch\341\273\215n ch\341\273\211 s\341\273\221"));
			if (M.Op == ELHModOp::Multiply && M.Value <= 0.f) Errors.Add(Where + LHBU8(": h\341\273\207 s\341\273\221 nh\303\242n \342\211\244 0"));
			if ((M.Op == ELHModOp::Add || M.Op == ELHModOp::AddPercent) && M.Value == 0.f) Warnings.Add(Where + LHBU8(": modifier c\303\263 gi\303\241 tr\341\273\213 0"));
		}
		for (const FLHTriggeredEffect& E : Spec.Effects)
		{
			if (E.Actions.Num() == 0) Errors.Add(Where + LHBU8(": hi\341\273\207u \341\273\251ng '") + ULHBuffLibrary::GetTriggerLabel(E.Trigger).ToString() + LHBU8("' ch\306\260a c\303\263 h\303\240nh \304\221\341\273\231ng"));
			if (E.Trigger == ELHBuffTrigger::Custom && E.CustomTrigger.IsNone()) Errors.Add(Where + LHBU8(": trigger Custom ch\306\260a \304\221\341\272\267t t\303\252n"));
			if (E.Trigger != ELHBuffTrigger::FormSwitched && E.FromForm != ELHFormFilter::Any) Warnings.Add(Where + LHBU8(": 'FromForm' ch\341\273\211 c\303\263 t\303\241c d\341\273\245ng v\341\273\233i trigger Form Switched"));
			for (const FLHEffectAction& A : E.Actions)
			{
				if ((A.Action == ELHEffectAction::ApplyBuff || A.Action == ELHEffectAction::RemoveBuff) && !A.Buff) Errors.Add(Where + LHBU8(": h\303\240nh \304\221\341\273\231ng buff ch\306\260a ch\341\273\215n Buff"));
				if (A.Action == ELHEffectAction::FireEvent && A.EventName.IsNone()) Errors.Add(Where + LHBU8(": Fire Event ch\306\260a \304\221\341\272\267t t\303\252n"));
			}
		}
	};

	for (const FLHEntryPtr& Entry : AllEntries)
	{
		UObject* Obj = Entry->Asset.Get();
		const FString& Name = Entry->Name;
		if (const ULHTalismanDefinition* T = Cast<ULHTalismanDefinition>(Obj))
		{
			if (T->DisplayName.IsEmpty()) Warnings.Add(Name + LHBU8(": ch\306\260a c\303\263 t\303\252n hi\341\273\203n th\341\273\213"));
			if (T->Passive.IsEmpty()) Warnings.Add(Name + LHBU8(": talisman ch\306\260a c\303\263 hi\341\273\207u \341\273\251ng"));
			CheckSpec(T->Passive, Name);
		}
		else if (const ULHBuffDefinition* B = Cast<ULHBuffDefinition>(Obj))
		{
			if (B->Spec.IsEmpty()) Warnings.Add(Name + LHBU8(": buff tr\341\273\221ng"));
			if (B->Stacking == ELHBuffStacking::Stack && B->MaxStacks <= 1) Warnings.Add(Name + LHBU8(": ki\341\273\203u c\341\273\231ng d\341\273\223n nh\306\260ng MaxStacks = 1"));
			if (B->Duration <= 0.f) Warnings.Add(Name + LHBU8(": buff v\304\251nh vi\341\273\205n \342\200\224 nh\341\273\233 c\303\263 h\303\240nh \304\221\341\273\231ng Remove Buff"));
			CheckSpec(B->Spec, Name);
		}
		else if (const ULHQuickItemDefinition* Q = Cast<ULHQuickItemDefinition>(Obj))
		{
			if (Q->OnUse.Num() == 0) Errors.Add(Name + LHBU8(": v\341\272\255t ph\341\272\251m ch\306\260a c\303\263 t\303\241c d\341\273\245ng"));
			FLHBuffSpec Wrapper;
			FLHTriggeredEffect Fake;
			Fake.Actions = Q->OnUse;
			Wrapper.Effects.Add(Fake);
			if (Q->OnUse.Num() > 0) CheckSpec(Wrapper, Name);
		}
		else if (const ULHSkillTreeDefinition* Tree = Cast<ULHSkillTreeDefinition>(Obj))
		{
			TSet<FName> Ids;
			for (const FLHSkillNode& N : Tree->Nodes)
			{
				if (N.NodeId.IsNone()) Errors.Add(Name + LHBU8(": c\303\263 node ch\306\260a \304\221\341\272\267t NodeId"));
				else if (Ids.Contains(N.NodeId)) Errors.Add(Name + LHBU8(": tr\303\271ng NodeId ") + N.NodeId.ToString());
				Ids.Add(N.NodeId);
			}
			for (const FLHSkillNode& N : Tree->Nodes)
			{
				const FString Where = Name + TEXT("/") + N.NodeId.ToString();
				for (const FName& P : N.Prerequisites)
				{
					if (!Ids.Contains(P)) Errors.Add(Where + LHBU8(": node y\303\252u c\341\272\247u kh\303\264ng t\341\273\223n t\341\272\241i: ") + P.ToString());
					if (P == N.NodeId) Errors.Add(Where + LHBU8(": t\341\273\261 y\303\252u c\341\272\247u ch\303\255nh n\303\263"));
				}
				if (N.PerRank.IsEmpty()) Warnings.Add(Where + LHBU8(": node ch\306\260a c\303\263 hi\341\273\207u \341\273\251ng"));
				CheckSpec(N.PerRank, Where);
			}
			// Cycle detection over prerequisites.
			TMap<FName, int32> State;
			TFunction<bool(FName)> Visit = [&](FName Id) -> bool
			{
				int32& S = State.FindOrAdd(Id);
				if (S == 1) return true;
				if (S == 2) return false;
				S = 1;
				if (const FLHSkillNode* Node = Tree->FindNodePtr(Id))
				{
					for (const FName& P : Node->Prerequisites)
					{
						if (Visit(P)) return true;
					}
				}
				State.FindOrAdd(Id) = 2;
				return false;
			};
			for (const FLHSkillNode& N : Tree->Nodes)
			{
				if (Visit(N.NodeId))
				{
					Errors.Add(Name + LHBU8(": v\303\262ng l\341\272\267p y\303\252u c\341\272\247u quanh node ") + N.NodeId.ToString());
					break;
				}
			}
		}
	}

	TArray<FString> Lines;
	for (const FString& E : Errors) Lines.Add(LHBU8("\342\234\226 ") + E);
	for (const FString& W : Warnings) Lines.Add(LHBU8("\342\232\240 ") + W);
	ValidationSummary = Lines.Num() > 0
		? FText::FromString(FString::Printf(TEXT("%d %s, %d %s\n"), Errors.Num(), *LHBU8("l\341\273\227i"), Warnings.Num(), *LHBU8("c\341\272\243nh b\303\241o")) + FString::Join(Lines, TEXT("\n")))
		: LHBT8("Kh\303\264ng c\303\263 l\341\273\227i.");
}

// ---------------------------------------------------------------------------------------------
FReply SLHBuffBuilder::CreateAsset(UClass* Class, FString BaseName)
{
	if (!FolderPath.StartsWith(TEXT("/Game")))
	{
		StatusText = LHBT8("Th\306\260 m\341\273\245c ph\341\272\243i b\341\272\257t \304\221\341\272\247u b\341\272\261ng /Game");
		return FReply::Handled();
	}
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	FString PackageName, AssetName;
	AssetTools.CreateUniqueAssetName(FolderPath / BaseName, TEXT(""), PackageName, AssetName);
	UDataAssetFactory* Factory = NewObject<UDataAssetFactory>();
	Factory->DataAssetClass = Class;
	UObject* NewAsset = AssetTools.CreateAsset(AssetName, FPackageName::GetLongPackagePath(PackageName), Class, Factory);
	if (NewAsset)
	{
		StatusText = FText::FromString(LHBU8("\304\220\303\243 t\341\272\241o ") + PackageName);
		RefreshAssets();
		SelectAsset(NewAsset);
	}
	return FReply::Handled();
}

FReply SLHBuffBuilder::DuplicateSelected()
{
	UObject* Obj = SelectedAsset.Get();
	if (!Obj) return FReply::Handled();
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	const FString Path = FPackageName::GetLongPackagePath(Obj->GetPackage()->GetName());
	FString PackageName, AssetName;
	AssetTools.CreateUniqueAssetName(Path / (Obj->GetName() + TEXT("_Copy")), TEXT(""), PackageName, AssetName);
	if (UObject* Copy = AssetTools.DuplicateAsset(AssetName, Path, Obj))
	{
		StatusText = FText::FromString(LHBU8("\304\220\303\243 nh\303\242n b\341\272\243n th\303\240nh ") + AssetName);
		RefreshAssets();
		SelectAsset(Copy);
	}
	return FReply::Handled();
}

FReply SLHBuffBuilder::SaveAll()
{
	TArray<UPackage*> Packages;
	for (const FLHEntryPtr& E : AllEntries)
	{
		if (UObject* Obj = E->Asset.Get())
		{
			UPackage* Package = Obj->GetPackage();
			if (Package && Package->IsDirty()) Packages.AddUnique(Package);
		}
	}
	if (Packages.Num() > 0)
	{
		FEditorFileUtils::PromptForCheckoutAndSave(Packages, false, false);
	}
	StatusText = FText::FromString(FString::Printf(TEXT("%s %d asset."), *LHBU8("\304\220\303\243 l\306\260u"), Packages.Num()));
	return FReply::Handled();
}

FReply SLHBuffBuilder::BrowseToSelected()
{
	if (UObject* Obj = SelectedAsset.Get())
	{
		if (GEditor)
		{
			TArray<UObject*> Objects;
			Objects.Add(Obj);
			GEditor->SyncBrowserToObjects(Objects);
		}
	}
	return FReply::Handled();
}

FReply SLHBuffBuilder::ClearSimulation()
{
	for (const FLHEntryPtr& E : AllEntries) E->bSimulate = false;
	RebuildSimNodes();
	Recompute();
	if (AssetList.IsValid()) AssetList->RequestListRefresh();
	return FReply::Handled();
}

FReply SLHBuffBuilder::PushToPIE()
{
	UWorld* World = nullptr;
	if (GEditor) World = GEditor->PlayWorld;
	if (!World)
	{
		StatusText = LHBT8("Ch\306\260a Play (PIE). B\341\272\245m Play r\341\273\223i th\341\273\255 l\341\272\241i.");
		return FReply::Handled();
	}
	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	ULHBuffComponent* Comp = Pawn ? Pawn->FindComponentByClass<ULHBuffComponent>() : nullptr;
	if (!Comp)
	{
		StatusText = LHBT8("Nh\303\242n v\341\272\255t \304\221ang \304\221i\341\273\201u khi\341\273\203n ch\306\260a c\303\263 LHBuffComponent.");
		return FReply::Handled();
	}

	Comp->EquippedTalismans.Reset();
	Comp->SkillRanks.Reset();
	int32 QuickSlot = 0;
	for (const FLHEntryPtr& E : AllEntries)
	{
		if (!E->bSimulate) continue;
		UObject* Obj = E->Asset.Get();
		if (ULHTalismanDefinition* T = Cast<ULHTalismanDefinition>(Obj))
		{
			Comp->OwnedTalismans.AddUnique(T);
			Comp->EquippedTalismans.Add(T);
		}
		else if (ULHBuffDefinition* B = Cast<ULHBuffDefinition>(Obj))
		{
			Comp->ApplyBuff(B, 1);
		}
		else if (ULHQuickItemDefinition* Q = Cast<ULHQuickItemDefinition>(Obj))
		{
			Comp->SetQuickItem(QuickSlot++, Q);
		}
	}
	ULHSkillTreeDefinition* Tree = nullptr;
	for (const FLHSimNodePtr& N : SimNodes)
	{
		if (N->Rank <= 0 || !N->Tree.IsValid()) continue;
		if (!Tree) Tree = N->Tree.Get();
		if (N->Tree.Get() == Tree) Comp->SkillRanks.Add(N->NodeId, N->Rank);
	}
	if (Tree) Comp->SkillTree = Tree;
	Comp->OnBuffsChanged.Broadcast();
	StatusText = FText::FromString(FString::Printf(TEXT("%s %s."), *LHBU8("\304\220\303\243 \304\221\341\272\251y build v\303\240o"), *Pawn->GetName()));
	return FReply::Handled();
}

// ---------------------------------------------------------------------------------------------
// Skill tree diagram
ULHSkillTreeDefinition* SLHBuffBuilder::GetSelectedTree() const
{
	return Cast<ULHSkillTreeDefinition>(SelectedAsset.Get());
}

int32 SLHBuffBuilder::GetSimRank(ULHSkillTreeDefinition* Tree, FName NodeId) const
{
	for (const FLHSimNodePtr& N : SimNodes)
	{
		if (N->Tree.Get() == Tree && N->NodeId == NodeId) return N->Rank;
	}
	return 0;
}

void SLHBuffBuilder::CycleSimRank(FName NodeId)
{
	ULHSkillTreeDefinition* Tree = GetSelectedTree();
	if (!Tree) return;
	// Double-clicking a node implies the tree should be in the simulation.
	for (const FLHEntryPtr& E : AllEntries)
	{
		if (E->Asset.Get() == Tree && !E->bSimulate)
		{
			E->bSimulate = true;
			RebuildSimNodes();
			if (AssetList.IsValid()) AssetList->RequestListRefresh();
		}
	}
	for (const FLHSimNodePtr& N : SimNodes)
	{
		if (N->Tree.Get() == Tree && N->NodeId == NodeId)
		{
			N->Rank = (N->Rank + 1) % (N->MaxRank + 1);
		}
	}
	if (SimNodeList.IsValid()) SimNodeList->RequestListRefresh();
	Recompute();
	UpdateNodeInfo();
}

FString SLHBuffBuilder::DescribeNode(const FLHSkillNode& N)
{
	TArray<FString> Pre;
	for (const FName& P : N.Prerequisites) Pre.Add(P.ToString());
	FString S = LHBU8("\342\227\206 ") + LHBName(N.DisplayName, nullptr) + TEXT(" [") + N.NodeId.ToString() + TEXT("]\n")
		+ LHBU8("Nh\303\241nh: ") + LHBBranch(N.Branch)
		+ FString::Printf(TEXT(" \u00B7 %s %d \u00B7 %s %d"), *LHBU8("gi\303\241"), N.Cost, *LHBU8("c\341\272\245p t\341\273\221i \304\221a"), N.MaxRank);
	if (Pre.Num() > 0)
	{
		S += TEXT("\n") + LHBU8(N.bRequireAllPrerequisites ? "C\341\272\247n t\341\272\245t c\341\272\243: " : "C\341\272\247n m\341\273\231t trong: ") + FString::Join(Pre, TEXT(", "));
	}
	if (!N.Description.IsEmpty()) S += TEXT("\n") + N.Description.ToString();
	const FString Spec = ULHBuffLibrary::DescribeSpec(N.PerRank).ToString();
	S += TEXT("\n") + (Spec.IsEmpty() ? LHBU8("(ch\306\260a c\303\263 hi\341\273\207u \341\273\251ng \342\200\224 th\303\252m \341\273\237 Nodes \342\226\270 Per Rank trong Thu\341\273\231c t\303\255nh)") : LHBU8("M\341\273\227i c\341\272\245p:\n") + Spec);
	if (N.MaxRank > 1 && !N.PerRank.Modifiers.IsEmpty())
	{
		S += TEXT("\n") + FString::Printf(TEXT("%s %d:\n"), *LHBU8("\341\273\236 c\341\272\245p"), N.MaxRank) + ULHBuffLibrary::DescribeSpec(N.PerRank, N.MaxRank).ToString();
	}
	return S;
}

void SLHBuffBuilder::UpdateNodeInfo()
{
	ULHSkillTreeDefinition* Tree = GetSelectedTree();
	const FLHSkillNode* Node = (Tree && TreeGraph.IsValid()) ? Tree->FindNodePtr(TreeGraph->GetSelectedNode()) : nullptr;
	if (!Tree)
	{
		NodeInfo = FText::GetEmpty();
	}
	else if (!Node)
	{
		NodeInfo = FText::FromString(FString::Printf(TEXT("%s \u00B7 %d node. "), *LHBName(Tree->DisplayName, Tree), Tree->Nodes.Num())
			+ LHBU8("Click v\303\240o m\341\273\231t node \304\221\341\273\203 xem chi ti\341\272\277t. S\341\273\255a node trong m\341\273\245c Nodes \341\273\237 Thu\341\273\231c t\303\255nh b\303\252n d\306\260\341\273\233i."));
	}
	else
	{
		const int32 Index = Tree->Nodes.IndexOfByPredicate([Node](const FLHSkillNode& N) { return &N == Node; });
		NodeInfo = FText::FromString(DescribeNode(*Node) + TEXT("\n\n")
			+ FString::Printf(TEXT("%s Nodes[%d]. %s %d/%d"), *LHBU8("S\341\273\255a trong Thu\341\273\231c t\303\255nh \342\226\270"), Index, *LHBU8("C\341\272\245p m\303\264 ph\341\273\217ng:"), GetSimRank(Tree, Node->NodeId), Node->MaxRank));
	}
}

FReply SLHBuffBuilder::AddNode()
{
	ULHSkillTreeDefinition* Tree = GetSelectedTree();
	if (!Tree) return FReply::Handled();
	Tree->Modify();

	int32 Counter = Tree->Nodes.Num() + 1;
	FName NewId;
	do
	{
		NewId = FName(*FString::Printf(TEXT("Node_%d"), Counter++));
	}
	while (Tree->FindNodePtr(NewId));

	FLHSkillNode NewNode;
	NewNode.NodeId = NewId;
	NewNode.DisplayName = LHBT8("Node m\341\273\233i");
	const FLHSkillNode* Parent = TreeGraph.IsValid() ? Tree->FindNodePtr(TreeGraph->GetSelectedNode()) : nullptr;
	if (Parent)
	{
		NewNode.Branch = Parent->Branch;
		NewNode.Prerequisites.Add(Parent->NodeId);
		NewNode.Position = Parent->Position + FVector2D(1.0, 0.0);
		// Avoid stacking on an existing node.
		bool bTaken = true;
		while (bTaken)
		{
			bTaken = false;
			for (const FLHSkillNode& N : Tree->Nodes)
			{
				if (N.Position.Equals(NewNode.Position)) { bTaken = true; NewNode.Position.Y += 1.0; break; }
			}
		}
	}
	else
	{
		double MaxY = -1.0;
		for (const FLHSkillNode& N : Tree->Nodes) if (N.Position.X == 0.0) MaxY = FMath::Max(MaxY, N.Position.Y);
		NewNode.Position = FVector2D(0.0, MaxY + 1.0);
	}
	Tree->Nodes.Add(NewNode);
	Tree->MarkPackageDirty();

	TreeGraph->SetSelectedNode(NewId);
	Details->ForceRefresh();
	RebuildSimNodes();
	Recompute();
	UpdateDescription();
	UpdateNodeInfo();
	return FReply::Handled();
}

FReply SLHBuffBuilder::AutoLayout()
{
	ULHSkillTreeDefinition* Tree = GetSelectedTree();
	if (!Tree || Tree->Nodes.Num() == 0) return FReply::Handled();
	Tree->Modify();

	// Depth = longest prerequisite chain (cycles are cut).
	TMap<FName, int32> Depth;
	TSet<FName> Visiting;
	TFunction<int32(FName)> GetDepth = [&](FName Id) -> int32
	{
		if (const int32* Known = Depth.Find(Id)) return *Known;
		if (Visiting.Contains(Id)) return 0;
		Visiting.Add(Id);
		int32 D = 0;
		if (const FLHSkillNode* Node = Tree->FindNodePtr(Id))
		{
			for (const FName& P : Node->Prerequisites)
			{
				if (Tree->FindNodePtr(P)) D = FMath::Max(D, GetDepth(P) + 1);
			}
		}
		Visiting.Remove(Id);
		Depth.Add(Id, D);
		return D;
	};

	// Keep branches grouped inside each column.
	TArray<int32> Order;
	for (int32 I = 0; I < Tree->Nodes.Num(); ++I) Order.Add(I);
	Order.StableSort([Tree](int32 A, int32 B) { return uint8(Tree->Nodes[A].Branch) < uint8(Tree->Nodes[B].Branch); });

	TMap<int32, int32> RowsUsed;
	for (int32 I : Order)
	{
		FLHSkillNode& N = Tree->Nodes[I];
		const int32 D = GetDepth(N.NodeId);
		int32& Row = RowsUsed.FindOrAdd(D);
		N.Position = FVector2D(double(D), double(Row));
		++Row;
	}
	Tree->MarkPackageDirty();
	TreeGraph->FrameAll();
	Details->ForceRefresh();
	UpdateNodeInfo();
	return FReply::Handled();
}
