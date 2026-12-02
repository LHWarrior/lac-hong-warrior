#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"
#include "Styling/AppStyle.h"
#include "SLHBuffBuilder.h"

static const FName LHBuffBuilderTabName(TEXT("LHBuffBuilder"));

class FTanVienPreviewEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		FGlobalTabmanager::Get()->RegisterNomadTabSpawner(LHBuffBuilderTabName, FOnSpawnTab::CreateStatic(&FTanVienPreviewEditorModule::SpawnTab))
			.SetDisplayName(FText::FromString(TEXT("LH Buff Builder")))
			.SetTooltipText(FText::FromString(TEXT("Build talismans, quick items, timed buffs and skill trees for Lac Hong, and simulate builds across the 4 forms.")))
			.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory())
			.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("ClassIcon.DataAsset")));
	}

	virtual void ShutdownModule() override
	{
		if (FSlateApplication::IsInitialized())
		{
			FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(LHBuffBuilderTabName);
		}
	}

private:
	static TSharedRef<SDockTab> SpawnTab(const FSpawnTabArgs& Args)
	{
		return SNew(SDockTab)
			.TabRole(ETabRole::NomadTab)
			[
				SNew(SLHBuffBuilder)
			];
	}
};

IMPLEMENT_MODULE(FTanVienPreviewEditorModule, TanVienPreviewEditor)
