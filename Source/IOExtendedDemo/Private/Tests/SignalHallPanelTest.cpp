#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "SwitchLampActors.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "ImageUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Widgets/Docking/SDockTab.h"

namespace
{
class FInspectPanel : public IAutomationLatentCommand
{
  public:
	FInspectPanel(FAutomationTestBase &InTest, TSharedRef<SDockTab> InTab, bool bInClose) : Test(InTest), Tab(InTab), bClose(bInClose)
	{
	}
	virtual bool Update() override
	{
		if (GetCurrentRunTime() < 0.75)
		{
			return false;
		}
		const auto Widget = Tab->GetContent();
		Test.TestTrue(TEXT("Plugin panel is visible"), Widget->GetCachedGeometry().GetLocalSize().X > 0);
		FString Path;
		if (FParse::Value(FCommandLine::Get(), TEXT("IOPanelShot="), Path))
		{
			TArray<FColor> Pixels;
			FIntVector Size = FIntVector::ZeroValue;
			if (Test.TestTrue(TEXT("Capture actual Slate panel"), FSlateApplication::Get().TakeScreenshot(Widget, Pixels, Size)))
			{
				for (FColor &Pixel : Pixels)
				{
					Pixel.A = 255;
				}
				Test.TestTrue(TEXT("Save panel capture"),
				              FImageUtils::SaveImageByExtension(*Path, FImageView(Pixels.GetData(), Size.X, Size.Y)));
			}
		}
		if (bClose)
		{
			Tab->RequestCloseTab();
		}
		return true;
	}

  private:
	FAutomationTestBase &Test;
	TSharedRef<SDockTab> Tab;
	bool bClose;
};
} // namespace
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignalPanelTest, "IOExtended.Editor.SamplePanel",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FSignalPanelTest::RunTest(const FString &)
{
	const FString File =
	    FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/SignalHall"), FPackageName::GetMapPackageExtension());
	if (!TestTrue(TEXT("Open group map"), FEditorFileUtils::LoadMap(File, false, false)))
	{
		return false;
	}
	auto *World = GEditor->GetEditorWorldContext().World();
	TActorIterator<AIODemoSwitch> Switch(World);
	if (!TestTrue(TEXT("Find sample switch"), static_cast<bool>(Switch)))
	{
		return false;
	}
	GEditor->SelectNone(false, true);
	GEditor->SelectActor(*Switch, true, true);
	const FTabId Id(TEXT("IOExtended"));
	auto Manager = FGlobalTabmanager::Get();
	const bool bWasOpen = Manager->FindExistingLiveTab(Id).IsValid();
	auto Tab = Manager->TryInvokeTab(Id);
	if (!TestTrue(TEXT("Open IOExtended tab"), Tab.IsValid()))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FInspectPanel(*this, Tab.ToSharedRef(), !bWasOpen));
	return true;
}
#endif
