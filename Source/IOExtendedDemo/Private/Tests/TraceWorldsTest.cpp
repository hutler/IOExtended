#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "IOExtendedWorld.h"
#include "PartitionDeliveryProbe.h"
#include "SignalHall.h"
#include "SwitchLampActors.h"
#include "Components/PointLightComponent.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorldPartition/WorldPartition.h"

namespace
{
UWorld *PlayWorld(ENetMode Mode)
{
	for (const auto &Context : GEngine->GetWorldContexts())
		if (Context.WorldType == EWorldType::PIE && Context.World() && Context.World()->GetNetMode() == Mode &&
			Context.World()->HasBegunPlay())
			return Context.World();
	return nullptr;
}

class FCheckNetPath : public IAutomationLatentCommand
{
  public:
	explicit FCheckNetPath(FAutomationTestBase &T) : Test(T) {}
	bool Update() override
	{
		if (GetCurrentRunTime() > 45)
		{
			Test.AddError(TEXT("Timed out waiting for real PIE client/server or replicated hall"));
			return true;
		}
		auto *Client = PlayWorld(NM_Client);
		auto *Server = PlayWorld(NM_ListenServer);
		auto *PC = Client ? Cast<ASignalHallController>(Client->GetFirstPlayerController()) : nullptr;
		if (!Server || !PC || !PC->HasLocalNetOwner())
			return false;
		int32 Members = 0, Lit = 0;
		for (TActorIterator<AIODemoLamp> It(Client); It; ++It)
			if (!It->ActorHasTag(TEXT("Control")))
			{
				++Members;
				Lit += It->Light->IsVisible();
			}
		if (Members != 20)
			return false;
		if (!Sent)
		{
			Test.TestEqual(TEXT("Twenty replicated lamps initially lit"), Lit, 20);
			PC->RequestSwitch(false);
			Sent = true;
			return false;
		}
		TActorIterator<AIODemoDoor> Door(Client);
		if (Lit != 0 || !Door || !Door->IsOpen())
			return false;
		FGuid Root;
		uint64 Chain = 0;
		bool Received = false, Accepted = false, DoorDelivered = false;
		int32 Delivered = 0;
		for (const auto &E : FIOExtendedTrace::Events())
		{
			const auto &R = *E.Route;
			if (R.World.Get() == Client && E.Stage == EIOTraceStage::RequestSent && R.Output == TEXT("Use"))
			{
				Root = R.Origin;
				Chain = R.Chain;
			}
			if (!Root.IsValid() || R.World.Get() != Server || R.Origin != Root || R.Chain != Chain)
				continue;
			if (E.Stage == EIOTraceStage::ServerReceived)
				Received = true;
			if (Received && E.Stage == EIOTraceStage::Output && R.Output == TEXT("OnPressed"))
				Accepted = true;
			if (Accepted && E.Stage == EIOTraceStage::Delivered && R.Input == TEXT("TurnOff"))
				++Delivered;
			if (E.Stage == EIOTraceStage::Delivered && R.Input == TEXT("SetOpen") && R.Value.BoolValue)
				DoorDelivered = true;
		}
		Test.TestTrue(TEXT("Real client request and authoritative relay share trace origin"), Received && Accepted && DoorDelivered);
		Test.TestEqual(TEXT("Server delivered to 20 recipients"), Delivered, 20);
		Test.AddInfo(FString::Printf(TEXT("PIE_NET chain #%llu: client Use -> server Switch.Press -> %d TurnOff -> "
										  "Door.SetOpen(true); client observed %d/20 lit and open door"),
									 Chain, Delivered, Lit));
		return true;
	}

  private:
	FAutomationTestBase &Test;
	bool Sent = false;
};

class FCheckSavedCell : public IAutomationLatentCommand
{
  public:
	explicit FCheckSavedCell(FAutomationTestBase &T) : Test(T), Slot(TEXT("TracePIE_") + FGuid::NewGuid().ToString().Left(8)) {}
	~FCheckSavedCell()
	{
		if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
			UGameplayStatics::DeleteGameInSlot(Slot, 0);
	}
	bool Update() override
	{
		if (GetCurrentRunTime() > 50)
		{
			Test.AddError(FString::Printf(TEXT("Partition timeout at step %d"), Step));
			return true;
		}
		auto *W = PlayWorld(NM_Standalone);
		if (!W || !W->GetWorldPartition() || W->GetTimeSeconds() < .45)
			return false;
		TActorIterator<APartitionDeliveryProbe> Probe(W);
		if (!Probe || !Probe->HasActorBegunPlay())
			return false;
		auto *IO = Probe->FindComponentByClass<UIOExtendedComponent>();
		auto *Registry = W->GetSubsystem<UIOExtendedWorld>();
		TActorIterator<AIODemoLamp> Lamp(W);
		if (Step == 0)
		{
			if (!Test.TestTrue(TEXT("Spatial lamp absent before emission"), !Lamp && W->GetWorldPartition()->IsStreamingEnabled()))
				return true;
			if (!Test.TestEqual(TEXT("Indexed lamp accepted"), IO->EmitOutput(TEXT("Once")), 1))
				return true;
			if (!Test.TestTrue(TEXT("Write pending queue to a real slot"), Registry->SaveIOSlot(Slot)))
				return true;
			for (const auto &E : FIOExtendedTrace::Events())
				if (E.Stage == EIOTraceStage::Saved)
				{
					Root = E.Route->Origin;
					Receipt = E.Receipt;
					Chain = E.Route->Chain;
				}
			Original = W;
			++Step;
			UGameplayStatics::OpenLevel(W, TEXT("/Game/Maps/PartitionDelivery"));
			return false;
		}
		if (Step == 1)
		{
			if (Original.Get() == W)
				return false;
			if (!Test.TestTrue(TEXT("Fresh world has no running queue or lamp"),
							   !Lamp && Registry->CaptureIOSave()->Pending.IsEmpty()))
				return true;
			if (!Test.TestTrue(TEXT("Read queue from disk in the new world"), Registry->LoadIOSlot(Slot)))
				return true;
			Probe->SetActorLocation(FVector(400000, 10000, 100));
			++Step;
			return false;
		}
		if (!Lamp || !Lamp->HasActorBegunPlay() || Lamp->CommandsReceived == 0)
			return false;
		int32 Count = 0;
		TArray<EIOTraceStage> Stages;
		for (const auto &E : FIOExtendedTrace::Events())
			if (E.Route->Origin == Root && E.Route->Chain == Chain && E.Receipt == Receipt)
			{
				Stages.Add(E.Stage);
				if (E.Stage == EIOTraceStage::Delivered)
					++Count;
			}
		const TArray<EIOTraceStage> Expected = {EIOTraceStage::Waiting, EIOTraceStage::Saved,	  EIOTraceStage::Restored,
												EIOTraceStage::Waiting, EIOTraceStage::CellReady, EIOTraceStage::Delivered};
		Test.TestTrue(TEXT("Same delivery survived disk and map travel in order"),
					  Root.IsValid() && Receipt.IsValid() && Stages == Expected);
		Test.TestTrue(TEXT("Lamp turned off exactly once"), Count == 1 && Lamp->CommandsReceived == 1 && !Lamp->Light->IsVisible());
		Test.AddInfo(FString::Printf(
			TEXT("PIE_CELL chain #%llu / %s: offline -> disk -> fresh PIE world -> restored -> streamed ready -> one TurnOff"), Chain,
			*Receipt.ToString()));
		return true;
	}

  private:
	FAutomationTestBase &Test;
	FString Slot;
	TWeakObjectPtr<UWorld> Original;
	int32 Step = 0;
	FGuid Root, Receipt;
	uint64 Chain = 0;
};

class FSaveTraceScreen : public IAutomationLatentCommand
{
  public:
	FSaveTraceScreen(FAutomationTestBase &T, TSharedPtr<SDockTab> InTab, FString Name, bool Close)
		: Test(T), Tab(InTab), Filename(Name), CloseTab(Close)
	{
	}
	bool Update() override
	{
		if (GetCurrentRunTime() < .65)
			return false;
		FString Dir;
		if (FParse::Value(FCommandLine::Get(), TEXT("IOTraceShots="), Dir))
		{
			TArray<FColor> Pixels;
			FIntVector Size;
			if (Test.TestTrue(TEXT("Captured actual PIE Trace tab"),
							  FSlateApplication::Get().TakeScreenshot(Tab->GetContent(), Pixels, Size)))
			{
				IFileManager::Get().MakeDirectory(*Dir, true);
				for (auto &P : Pixels)
					P.A = 255;
				Test.TestTrue(TEXT("Wrote Trace screenshot"),
							  FImageUtils::SaveImageByExtension(*(Dir / Filename), FImageView(Pixels.GetData(), Size.X, Size.Y)));
			}
		}
		if (CloseTab)
			Tab->RequestCloseTab();
		return true;
	}

  private:
	FAutomationTestBase &Test;
	TSharedPtr<SDockTab> Tab;
	FString Filename;
	bool CloseTab;
};

bool RunScenario(FAutomationTestBase &Test, bool Network)
{
	const FString File = FPackageName::LongPackageNameToFilename(
		Network ? TEXT("/Game/Maps/SignalHall") : TEXT("/Game/Maps/PartitionDelivery"), FPackageName::GetMapPackageExtension());
	if (!Test.TestTrue(TEXT("Open saved demonstration map"), FEditorFileUtils::LoadMap(File, false, false)))
		return false;
	const FTabId Id(TEXT("IOExtendedTrace"));
	bool HadTab = FGlobalTabmanager::Get()->FindExistingLiveTab(Id).IsValid();
	auto Tab = FGlobalTabmanager::Get()->TryInvokeTab(Id);
	if (!Tab)
		return false;
	auto *Settings = DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(), GetTransientPackage());
	Settings->SetPlayNetMode(Network ? PIE_ListenServer : PIE_Standalone);
	Settings->SetRunUnderOneProcess(true);
	Settings->SetPlayNumberOfClients(Network ? 2 : 1);
	FRequestPlaySessionParams P;
	P.EditorPlaySettings = Settings;
	P.StartLocation = FVector(0, 0, 180);
	P.bAllowOnlineSubsystem = false;
	GEditor->RequestPlaySession(P);
	if (Network)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FCheckNetPath(Test));
	}
	else
	{
		ADD_LATENT_AUTOMATION_COMMAND(FCheckSavedCell(Test));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(
		FSaveTraceScreen(Test, Tab, Network ? TEXT("trace-network.png") : TEXT("trace-partition.png"), !HadTab));
	return true;
}
} // namespace
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIONetTraceTest, "IOExtended.PIE.TraceClientServer",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FIONetTraceTest::RunTest(const FString &)
{
	return RunScenario(*this, true);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIOCellTraceTest, "IOExtended.PIE.TraceSavedCell",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FIOCellTraceTest::RunTest(const FString &)
{
	return RunScenario(*this, false);
}
#endif
