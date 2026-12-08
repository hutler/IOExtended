#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "IOExtendedTrace.h"
#include "IOVariables.h"
#include "SwitchLampActors.h"
#include "Components/PointLightComponent.h"
#include "Components/LineBatchComponent.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "InputKeyEventArgs.h"
#include "Tests/AutomationEditorCommon.h"
#include "Widgets/Docking/SDockTab.h"

namespace
{
void SavePixels(FAutomationTestBase &Test, const FString &File, TArray<FColor> &Pixels, int32 Width, int32 Height)
{
	for (FColor &Pixel : Pixels)
		Pixel.A = 255;
	Test.TestTrue(TEXT("Saved trace capture"), FImageUtils::SaveImageByExtension(*File, FImageView(Pixels.GetData(), Width, Height)));
}

void CaptureScene(FAutomationTestBase &Test, UWorld *World, const TCHAR *Filename)
{
	FString Dir;
	if (!FParse::Value(FCommandLine::Get(), TEXT("IOTraceShots="), Dir))
		return;
	IFileManager::Get().MakeDirectory(*Dir, true);
	auto *View = World->GetGameViewport() ? World->GetGameViewport()->Viewport : nullptr;
	TArray<FColor> Pixels;
	if (Test.TestTrue(TEXT("Read Signal Hall viewport"), View && View->ReadPixels(Pixels)))
	{
		auto Size = View->GetSizeXY();
		SavePixels(Test, Dir / Filename, Pixels, Size.X, Size.Y);
	}
}

TSharedPtr<SWidget> FindWidget(TSharedRef<SWidget> Root, TFunctionRef<bool(SWidget &)> Match)
{
	if (Match(Root.Get()))
		return Root;
	FChildren *Children = Root->GetChildren();
	for (int32 I = 0; Children && I < Children->Num(); ++I)
		if (auto Found = FindWidget(Children->GetChildAt(I), Match))
			return Found;
	return nullptr;
}

class FCheckRapidReset : public IAutomationLatentCommand
{
  public:
	explicit FCheckRapidReset(FAutomationTestBase &In) : Test(In)
	{
	}
	bool Update() override
	{
		if (GetCurrentRunTime() > 18)
		{
			Test.AddError(TEXT("Timed out checking rapid E/R"));
			return true;
		}
		UWorld *World = GEditor->PlayWorld;
		auto *PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC || !PC->PlayerInput || World->GetTimeSeconds() < .4)
			return false;
		TActorIterator<AIODemoDoor> Door(World);
		if (!Door)
			return false;
		const double Now = World->GetTimeSeconds();
		auto Key = [&](FKey K, EInputEvent Kind) {
			PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), K, Kind, FPlatformTime::Cycles64()));
		};
		if (Step == 0)
		{
			Key(EKeys::E, IE_Pressed);
			Start = Now;
			++Step;
			return false;
		}
		if (Step == 1 && !OffCaptured && Now - Start >= .10)
		{
			CaptureScene(Test, World, TEXT("signal-hall-trace-off.png"));
			OffCaptured = true;
		}
		if (Step == 1 && Now - Start >= .20)
		{
			int32 Lit = 0;
			for (TActorIterator<AIODemoLamp> It(World); It; ++It)
				if (!It->ActorHasTag(TEXT("Control")) && It->Light->IsVisible())
					++Lit;
			Test.TestEqual(TEXT("E extinguished the twenty lamps before reset"), Lit, 0);
			Test.TestFalse(TEXT("Door is still closed at reset"), Door->IsOpen());
			Key(EKeys::E, IE_Released);
			Key(EKeys::R, IE_Pressed);
			++Step;
			return false;
		}
		if (Step == 2)
		{
			Key(EKeys::R, IE_Released);
			++Step;
		}
		if (Step == 3 && !ResetCaptured && Now - Start >= .32 && !Door->IsOpen())
		{
			CaptureScene(Test, World, TEXT("signal-hall-trace-reset.png"));
			ResetCaptured = true;
		}
		if (Step != 3 || Now - Start < 1.6 || !Door->IsOpen())
			return false;
		int32 Members = 0, Lit = 0;
		bool Control = false;
		for (TActorIterator<AIODemoLamp> It(World); It; ++It)
		{
			if (It->ActorHasTag(TEXT("Control")))
				Control = It->Light->IsVisible();
			else
			{
				++Members;
				Lit += It->Light->IsVisible();
			}
		}
		Test.TestTrue(TEXT("All lamps lit, control lit, delayed door open"), Members == 20 && Lit == 20 && Control && Door->IsOpen());

		uint64 Press = 0, Reset = 0, TriggerDelivery = 0;
		int32 Off = 0, On = 0;
		double PressTime = -1, ResetTime = -1, TriggerTime = -1;
		bool Queued = false, Closed = false, Reopened = false, Nested = false;
		for (const auto &E : FIOExtendedTrace::Events())
		{
			const auto &R = *E.Route;
			if (R.World.Get() != World)
				continue;
			if (E.Stage == EIOTraceStage::Output && R.Output == TEXT("OnPressed"))
			{
				Press = R.Chain;
				PressTime = E.Time;
			}
			if (E.Stage == EIOTraceStage::Output && R.Output == TEXT("OnReset"))
			{
				Reset = R.Chain;
				ResetTime = E.Time;
			}
			if (E.Stage == EIOTraceStage::Scheduled && R.Input == TEXT("Trigger"))
				Queued = R.Chain == Press && FMath::IsNearlyEqual(R.Delay, .6f);
			if (E.Stage == EIOTraceStage::Output && R.Output == TEXT("Then"))
				Nested = TriggerDelivery && R.ParentDelivery == TriggerDelivery && R.Chain == Press;
			if (E.Stage != EIOTraceStage::Delivered)
				continue;
			if (E.Target.Contains(TEXT("Control")))
				Test.AddError(TEXT("Control was included in a traced delivery"));
			if (R.Input == TEXT("TurnOff") && R.Chain == Press && R.Start.IsSet() && E.End.IsSet())
				++Off;
			if (R.Input == TEXT("TurnOn") && R.Chain == Reset)
				++On;
			if (R.Input == TEXT("Trigger") && R.Chain == Press)
			{
				TriggerTime = E.Time;
				TriggerDelivery = E.Delivery;
			}
			if (R.Input == TEXT("SetOpen"))
			{
				if (!R.Value.BoolValue)
					Closed = R.Chain == Reset && !TriggerDelivery;
				else
					Reopened = Closed && Nested && R.ParentDelivery == TriggerDelivery && R.Chain == Press;
			}
		}
		Test.TestTrue(TEXT("Distinct key chains and actual delayed nested callback"),
					  Press && Reset && Press != Reset && Queued && Closed && Reopened);
		Test.TestTrue(TEXT("Reset within relay delay"),
					  ResetTime > PressTime && ResetTime < TriggerTime && TriggerTime - PressTime >= .57);
		Test.TestEqual(TEXT("Twenty drawable off routes"), Off, 20);
		Test.TestEqual(TEXT("Twenty on routes"), On, 20);
		Test.AddInfo(
			FString::Printf(TEXT("E #%llu | R #%llu +%.3fs | Trigger/SetOpen(true) #%llu +%.3fs | lamps %d/20, control on, door open"),
							Press, Reset, ResetTime - PressTime, Press, TriggerTime - PressTime, Lit));
		auto *Batch = World->GetLineBatcher(UWorld::ELineBatcherType::ForegroundPersistent);
		Test.TestTrue(TEXT("Selected E chain highlights actual delivery endpoints in PIE"), Batch && Batch->BatchedPoints.Num() >= 22);
		CaptureScene(Test, World, TEXT("signal-hall-trace-scene.png"));
		return true;
	}

  private:
	FAutomationTestBase &Test;
	int32 Step = 0;
	double Start = 0;
	bool OffCaptured = false, ResetCaptured = false;
};

class FInspectTraceHistory : public IAutomationLatentCommand
{
  public:
	FInspectTraceHistory(FAutomationTestBase &In, TSharedPtr<SDockTab> InTab, bool Close) : Test(In), Tab(InTab), CloseAfter(Close)
	{
	}
	bool Update() override
	{
		if (GetCurrentRunTime() < .6)
			return false;
		if (GEditor->PlayWorld && GetCurrentRunTime() < 10)
			return false;
		if (!ChoseDoor)
		{
			auto List = FindWidget(Tab->GetContent(), [](SWidget &W) { return W.GetTypeAsString().StartsWith(TEXT("SListView")); });
			if (Test.TestTrue(TEXT("Trace has a navigable list"), List.IsValid()))
				List->OnKeyDown(List->GetCachedGeometry(), FKeyEvent(EKeys::End, FModifierKeysState(), 0, false, 0, 0));
			ChoseDoor = true;
			return false;
		}
		Test.TestTrue(TEXT("History retained after PIE"), !GEditor->PlayWorld && !FIOExtendedTrace::Events().IsEmpty());
		FString Dir;
		if (FParse::Value(FCommandLine::Get(), TEXT("IOTraceShots="), Dir))
		{
			FIntVector Size;
			TArray<FColor> Pixels;
			if (Test.TestTrue(TEXT("Read retained Trace tab"),
							  FSlateApplication::Get().TakeScreenshot(Tab->GetContent(), Pixels, Size)))
				SavePixels(Test, Dir / TEXT("signal-hall-trace-panel.png"), Pixels, Size.X, Size.Y);
		}
		auto Button = FindWidget(Tab->GetContent(), [](SWidget &W) {
			return W.GetType() == TEXT("SButton") &&
				   FindWidget(W.AsShared(), [](SWidget &C) {
					   return C.GetType() == TEXT("STextBlock") &&
							  static_cast<STextBlock &>(C).GetText().ToString() == TEXT("Open connection");
				   }).IsValid();
		});
		if (Test.TestTrue(TEXT("Delayed door row resolves back to its saved source"), Button && Button->IsEnabled()))
		{
			const bool HadPanel = FGlobalTabmanager::Get()->FindExistingLiveTab(FTabId(TEXT("IOExtended"))).IsValid();
			StaticCastSharedPtr<SButton>(Button)->SimulateClick();
			auto *Actor = GEditor->GetSelectedActors()->GetTop<AActor>();
			Test.TestTrue(TEXT("Open connection selected the relay in the editor world"),
						  Actor && Actor->GetActorLabel() == TEXT("Relay"));
			if (!HadPanel)
				if (auto Panel = FGlobalTabmanager::Get()->FindExistingLiveTab(FTabId(TEXT("IOExtended"))))
					Panel->RequestCloseTab();
		}
		if (CloseAfter)
			Tab->RequestCloseTab();
		return true;
	}

  private:
	FAutomationTestBase &Test;
	TSharedPtr<SDockTab> Tab;
	bool CloseAfter;
	bool ChoseDoor = false;
};
class FPlayFuseBox : public IAutomationLatentCommand
{
  public:
	explicit FPlayFuseBox(FAutomationTestBase& InTest): Test(InTest) {}
	bool Update() override
	{
		UWorld* World=GEditor->PlayWorld;
		auto* PC=World?World->GetFirstPlayerController():nullptr;
		if (GetCurrentRunTime()>12) {Test.AddError(TEXT("Timed out playing FuseBox"));return true;}
		if (!PC || !PC->PlayerInput || World->GetTimeSeconds()<Next) return false;
		TActorIterator<AIOVariables> Store(World);
		TActorIterator<AIODemoDoor> Door(World);
		if (!Test.TestTrue(TEXT("Map contains placed store and door"),bool(Store) && bool(Door))) return true;
		FIOValue Fuses;
		if (Step==6)
		{
			Test.TestTrue(TEXT("Three E presses installed three fuses in placed container"),Store->GetVariable(TEXT("Fuses"),Fuses) && Fuses.IntValue==3);
			Test.TestFalse(TEXT("Door awaits power"),Door->IsOpen());
		}
		if (Step==8)
		{
			Test.TestTrue(TEXT("R enabled power and opened the door"),Door->IsOpen());
			CaptureScene(Test,World,TEXT("fuse-box-open.png"));
		}
		if (Step==10)
		{
			Test.TestFalse(TEXT("Second R closed the live interlock"),Door->IsOpen());
			return true;
		}
		auto Key=Step<6 ? EKeys::E:EKeys::R;
		PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Step%2?IE_Released:IE_Pressed,FPlatformTime::Cycles64()));
		++Step; Next=World->GetTimeSeconds()+.16; return false;
	}
  private:
	FAutomationTestBase& Test;int32 Step=0;double Next=.6;
};
} // namespace
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIOFuseBoxPIE,"IOExtended.PIE.FuseBox",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FIOFuseBoxPIE::RunTest(const FString&)
{
	if(!FEditorFileUtils::LoadMap(FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/FuseBox"), FPackageName::GetMapPackageExtension()),false,false))return false;
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FPlayFuseBox(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignalTraceTest, "IOExtended.PIE.TraceRapidReset",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FSignalTraceTest::RunTest(const FString &)
{
	const FString File =
		FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/SignalHall"), FPackageName::GetMapPackageExtension());
	if (!TestTrue(TEXT("Open Signal Hall"), FEditorFileUtils::LoadMap(File, false, false)))
		return false;
	const FTabId Id(TEXT("IOExtendedTrace"));
	const bool WasOpen = FGlobalTabmanager::Get()->FindExistingLiveTab(Id).IsValid();
	auto Tab = FGlobalTabmanager::Get()->TryInvokeTab(Id);
	if (!TestTrue(TEXT("Open the Trace tab"), Tab.IsValid()))
		return false;
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRapidReset(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FInspectTraceHistory(*this, Tab, !WasOpen));
	return true;
}
#endif
