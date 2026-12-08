#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "SwitchLampActors.h"
#include "IOExtendedRelay.h"
#include "IOExtendedWorld.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/PackageName.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
class FCheckSignalHall : public IAutomationLatentCommand
{
  public:
	explicit FCheckSignalHall(FAutomationTestBase &InTest) : Test(InTest) {}
	virtual bool Update() override
	{
		if (GetCurrentRunTime() > 12)
		{
			Test.AddError(TEXT("Timed out waiting for Signal Hall."));
			return true;
		}
		UWorld *World = GEditor->PlayWorld;
		auto *PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC || !PC->PlayerInput || World->GetTimeSeconds() < 0.3)
		{
			return false;
		}
		int32 Total = 0, Lit = 0;
		bool bControl = false;
		for (TActorIterator<AIODemoLamp> Lamp(World); Lamp; ++Lamp)
		{
			if (Lamp->ActorHasTag(TEXT("Control")))
			{
				bControl = Lamp->Light->IsVisible();
			}
			else
			{
				++Total;
				Lit += Lamp->Light->IsVisible();
			}
		}
		TActorIterator<AIODemoDoor> Door(World);
		TActorIterator<AIOExtendedRelay> Relay(World);
		if (!Test.TestTrue(TEXT("Saved sample actors are present"), Total == 20 && bControl && Door && Relay))
		{
			return true;
		}
		auto Key = [&](FKey K, EInputEvent E) {
			PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), K, E, FPlatformTime::Cycles64()));
		};
		switch (Step)
		{
		case 0:
			Test.TestEqual(TEXT("All lamps start lit"), Lit, 20);
			Test.TestTrue(TEXT("Relay Trigger is implemented by the saved Blueprint"),
			              Relay->FindFunctionChecked(TEXT("Trigger"))->GetOuter() == Relay->GetClass());
			Key(EKeys::E, IE_Pressed);
			++Step;
			break;
		case 1:
			if (Lit != 0)
			{
				return false;
			}
			Test.TestFalse(TEXT("Door waits for relay delay"), Door->IsOpen());
			Key(EKeys::E, IE_Released);
			++Step;
			break;
		case 2:
			if (!Door->IsOpen())
			{
				return false;
			}
			Snapshot.Reset(World->GetSubsystem<UIOExtendedWorld>()->CaptureIOSave());
			if (!Test.TestNotNull(TEXT("Captured Signal Hall state in PIE"),Snapshot.Get())) return true;
			Key(EKeys::R, IE_Pressed);
			++Step;
			break;
		case 3:
			if (Lit != 20 || Door->IsOpen())
			{
				return false;
			}
			Key(EKeys::R, IE_Released);
			if (!Test.TestTrue(TEXT("Restored PIE snapshot"),World->GetSubsystem<UIOExtendedWorld>()->RestoreIOSave(Snapshot.Get()))) return true;
			++Step;
			break;
		default:
			Test.TestEqual(TEXT("Restored all 20 lamp visuals"),Lit,0);
			Test.TestTrue(TEXT("Restored the door and independent indicator"),Door->IsOpen() && bControl);
			Test.AddInfo(TEXT("Verified switch, Blueprint relay, reset and restoration of the saved hall."));
			return true;
		}
		return false;
	}

  private:
	FAutomationTestBase &Test;
	int32 Step = 0;
	TStrongObjectPtr<UIOExtendedSaveGame> Snapshot;
};
} // namespace
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignalHallPIETest, "IOExtended.PIE.SignalHall",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FSignalHallPIETest::RunTest(const FString &)
{
	const FString File =
	    FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/SignalHall"), FPackageName::GetMapPackageExtension());
	if (!TestTrue(TEXT("Reopen saved group map"), FEditorFileUtils::LoadMap(File, false, false)))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckSignalHall(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}
#endif
