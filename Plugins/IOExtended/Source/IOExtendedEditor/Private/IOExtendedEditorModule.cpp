#include "IOExtendedPanel.h"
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
	FDelegateHandle BeginPIE;
};

IMPLEMENT_MODULE(FIOExtendedEditorModule, IOExtendedEditor)
