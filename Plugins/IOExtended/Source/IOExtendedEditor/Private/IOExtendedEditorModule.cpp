#include "IOExtendedPanel.h"
#include "IOActorIcons.h"
#include "IOActorHelp.h"
#include "Brushes/SlateImageBrush.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "IOExtendedRelay.h"
#include "IOLogicActors.h"
#include "ActorFactories/ActorFactoryClass.h"
#include "IPlacementModeModule.h"
#include "Styling/AppStyle.h"
#include "UObject/UObjectHash.h"
#include "IOTracePanel.h"
#include "IOExtendedWorld.h"
#include "ComponentVisualizer.h"
#include "Editor.h"
#include "Editor/UnrealEdEngine.h"
#include "Framework/Docking/TabManager.h"
#include "SceneManagement.h"
#include "UnrealEdGlobals.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"
#include "Widgets/Docking/SDockTab.h"

namespace
{
const FName LogicCategory(TEXT("IOExtended"));

bool RegisterLogicCategory(FSlateStyleSet& Icons)
{
	auto& Placement = IPlacementModeModule::Get();
	const FPlacementCategoryInfo Category(
		NSLOCTEXT("IOExtended", "PlacementCategory", "IOExtended"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.PlacementBrowser"),
		LogicCategory, TEXT("IOExtended"), 45);
	if (!Placement.RegisterPlacementCategory(Category))
		return false;

	TArray<UClass*> Actors;
	GetDerivedClasses(AIOLogicActor::StaticClass(), Actors, true);
	Actors.Add(AIOExtendedRelay::StaticClass());
	Actors.RemoveAll([](const UClass* Actor) {
		return Actor->GetOutermost() != AIOLogicActor::StaticClass()->GetOutermost()
			|| Actor->HasAnyClassFlags(CLASS_Abstract | CLASS_NotPlaceable | CLASS_Deprecated | CLASS_NewerVersionExists);
	});
	IOActorHelp::RegisterPlacementTooltips(Actors);
	for (UClass* Actor : Actors)
	{
		const FString Image = IOActorIcons::ImagePath(*Actor);
		const FName Icon(*("ClassIcon." + Actor->GetName()));
		const FName Thumbnail(*("ClassThumbnail." + Actor->GetName()));
		Icons.Set(Icon, new FSlateImageBrush(Image, FVector2D(20.f)));
		Icons.Set(Thumbnail, new FSlateImageBrush(Image, FVector2D(64.f)));
		Placement.RegisterPlaceableItem(LogicCategory, MakeShared<FPlaceableItem>(
			*UActorFactoryClass::StaticClass(), FAssetData(Actor), Thumbnail, Icon));
	}
	return true;
}
}

class FIOConnectionVisualizer : public FComponentVisualizer
{
  public:
	virtual void DrawVisualization(const UActorComponent *Component, const FSceneView *, FPrimitiveDrawInterface *PDI) override
	{
		auto *C = Cast<UIOExtendedComponent>(Component);
		auto *Registry = C && C->GetWorld() ? C->GetWorld()->GetSubsystem<UIOExtendedWorld>() : nullptr;
		if (!Registry || !C->GetOwner())
		{
			return;
		}
		const auto &Focus = SIOExtendedPanel::Focus;
		for (int32 I = 0; I < C->Connections.Num(); ++I)
		{
			if (Focus.Component == C && Focus.Index != INDEX_NONE && Focus.Index != I)
			{
				continue;
			}
			const auto &Row = C->Connections[I];
			TArray<UIOExtendedComponent *> Targets;
			Registry->FindTargets(Row, Targets);
			for (auto *Target : Targets)
			{
				const FLinearColor Color =
				    Target->Supports(Row.Input, Row.Parameter.Type) ? FLinearColor(0.1f, 0.85f, 0.75f) : FLinearColor::Red;
				const FVector End = Target->GetOwner()->GetActorLocation();
				PDI->DrawLine(C->GetOwner()->GetActorLocation(), End, Color, SDPG_Foreground, 1.5f);
				PDI->DrawPoint(End, Color, 8, SDPG_Foreground);
			}
		}
	}
};

class FIOExtendedEditorModule : public IModuleInterface
{
  public:
	virtual void StartupModule() override
	{
		if (IsRunningCommandlet())
		{
			return;
		}
		FGlobalTabmanager::Get()
		    ->RegisterNomadTabSpawner(TEXT("IOExtended"), FOnSpawnTab::CreateLambda([](const FSpawnTabArgs &) {
			                              return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SIOExtendedPanel)];
		                              }))
		    .SetDisplayName(FText::FromString(TEXT("IOExtended")))
		    .SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory());
		FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TEXT("IOExtendedTrace"), FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&) {
			return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SIOTracePanel)];
		})).SetDisplayName(FText::FromString(TEXT("IOExtended Trace")))
		  .SetGroup(WorkspaceMenu::GetMenuStructure().GetLevelEditorCategory());
		ActorIcons = MakeShared<FSlateStyleSet>(TEXT("IOExtendedActorIcons"));
		bRegisteredLogicCategory = RegisterLogicCategory(*ActorIcons);
		FSlateStyleRegistry::RegisterSlateStyle(*ActorIcons);
		BeginPIE = FEditorDelegates::BeginPIE.AddLambda([](bool){ FIOExtendedTrace::Reset(); });
		if (GUnrealEd)
		{
			GUnrealEd->RegisterComponentVisualizer(UIOExtendedComponent::StaticClass()->GetFName(),
			                                       MakeShared<FIOConnectionVisualizer>());
		}
	}
	virtual void ShutdownModule() override
	{
		if (IsRunningCommandlet())
		{
			return;
		}
		if (bRegisteredLogicCategory && IPlacementModeModule::IsAvailable())
			IPlacementModeModule::Get().UnregisterPlacementCategory(LogicCategory);
		if (ActorIcons)
		{
			FSlateStyleRegistry::UnRegisterSlateStyle(*ActorIcons);
			ActorIcons.Reset();
		}
		FEditorDelegates::BeginPIE.Remove(BeginPIE);
		if (GUnrealEd)
		{
			GUnrealEd->UnregisterComponentVisualizer(UIOExtendedComponent::StaticClass()->GetFName());
		}
		if (FSlateApplication::IsInitialized())
		{
			FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TEXT("IOExtended"));
			FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TEXT("IOExtendedTrace"));
		}
	}
private:
	TSharedPtr<FSlateStyleSet> ActorIcons;
	bool bRegisteredLogicCategory = false;
	FDelegateHandle BeginPIE;
};

IMPLEMENT_MODULE(FIOExtendedEditorModule, IOExtendedEditor)
