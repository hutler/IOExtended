#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "SwitchLampActors.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerController.h"
#include "IOExtendedComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/PackageName.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
	class FPressDemoSwitch : public IAutomationLatentCommand
	{
	public:
		explicit FPressDemoSwitch(FAutomationTestBase& InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			UWorld* World = GEditor->PlayWorld;
			APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
			if (GetCurrentRunTime() > 15.0)
			{
				Test.AddError(bSentKey ? TEXT("Lamp stayed on after E.") : TEXT("PIE player did not start."));
				return true;
			}
			if (!Player || !Player->PlayerInput || !World->HasBegunPlay() || World->GetTimeSeconds() < 0.25)
			{
				return false;
			}

			if (!bSentKey)
			{
				Test.TestTrue(TEXT("Executing in a PIE world"), World->WorldType == EWorldType::PIE);
				TActorIterator<AIODemoSwitch> Switch(World);
				if (!Test.TestTrue(TEXT("Map has a switch"), static_cast<bool>(Switch)))
				{
					return true;
				}
				const UIOExtendedComponent* IO = Switch->FindComponentByClass<UIOExtendedComponent>();
				if (!Test.TestNotNull(TEXT("Switch I/O component"), IO) ||
					!Test.TestEqual(TEXT("One saved connection"), IO->Connections.Num(), 1))
				{
					return true;
				}
				for (TActorIterator<AIODemoLamp> Lamp(World); Lamp; ++Lamp)
				{
					if (Lamp->ActorHasTag(TEXT("Controlled")))
					{
						Controlled = *Lamp;
					}
					if (Lamp->ActorHasTag(TEXT("Control")))
					{
						Control = *Lamp;
					}
				}
				if (!Test.TestTrue(TEXT("Map has both lamps"), Controlled.IsValid() && Control.IsValid()))
				{
					return true;
				}
				const FIOExtendedConnection& Row = IO->Connections[0];
				Test.TestTrue(TEXT("Saved OnPressed -> DirectActor -> TurnOff points at the PIE lamp"),
					Row.Output == TEXT("OnPressed") && Row.Input == TEXT("TurnOff") && Row.DirectActor.Get() == Controlled.Get());
				Test.TestTrue(TEXT("Both lamps start on"), Controlled->Light->IsVisible() && Control->Light->IsVisible());
				Player->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::E, IE_Pressed, FPlatformTime::Cycles64()));
				bSentKey = true;
				return false;
			}

			if (!Controlled.IsValid() || !Control.IsValid())
			{
				Test.AddError(TEXT("A lamp disappeared during delivery."));
				return true;
			}
			if (Controlled->Light->IsVisible())
			{
				return false;
			}
			Player->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::E, IE_Released, FPlatformTime::Cycles64()));
			Test.TestTrue(TEXT("Unlinked control lamp stays on"), Control->Light->IsVisible());
			Test.AddInfo(TEXT("Pressed E in PIE. Linked light switched off; unlinked light stayed on."));
			return true;
		}

	private:
		FAutomationTestBase& Test;
		TWeakObjectPtr<AIODemoLamp> Controlled;
		TWeakObjectPtr<AIODemoLamp> Control;
		bool bSentKey = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSwitchLampPIETest, "IOExtended.PIE.SwitchLamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSwitchLampPIETest::RunTest(const FString& Parameters)
{
	const FString File = FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/SwitchLamp"), FPackageName::GetMapPackageExtension());
	if (!TestTrue(TEXT("Open saved demo map"), FEditorFileUtils::LoadMap(File, false, false)))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FPressDemoSwitch(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
