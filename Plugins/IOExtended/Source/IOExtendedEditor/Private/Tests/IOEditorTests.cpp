#if WITH_DEV_AUTOMATION_TESTS
#include "IOExtendedPanel.h"
#include "IOExtendedWorld.h"
#include "Editor.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Tests/AutomationEditorCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIOEditorWorkflowTest, "IOExtended.Editor.Connections",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FIOEditorWorkflowTest::RunTest(const FString &)
{
	UWorld *World = FAutomationEditorCommonUtils::CreateNewMap();
	auto Add = [&]() {
		auto *A = World->SpawnActor<AActor>();
		auto *C = NewObject<UIOExtendedComponent>(A, NAME_None, RF_Transactional);
		A->AddInstanceComponent(C);
		C->RegisterComponent();
		return C;
	};
	auto *From = Add();
	auto *To = Add();
	From->Outputs.Add(TEXT("Pressed"));
	auto &First = From->Connections.AddDefaulted_GetRef();
	First.Output = TEXT("Pressed");
	First.Input = TEXT("Off");
	First.TargetName = TEXT("Room");
	First.Delay = 0.25f;
	First.MaxFires = 2;
	for (int32 I = 0; I < 20; ++I)
	{
		auto *Lamp = Add();
		Lamp->SetTargetName(TEXT("Room"));
		if (I < 19)
		{
			Lamp->Inputs.Add(TEXT("Off"));
		}
	}
	TArray<UIOExtendedComponent *> Members;
	World->GetSubsystem<UIOExtendedWorld>()->FindTargets(First, Members);
	TestEqual(TEXT("Editor sees 20 group members"), Members.Num(), 20);
	Members.RemoveAll([](auto *C) { return !C->Supports(TEXT("Off"), EIOValueType::None); });
	TestEqual(TEXT("19 members have the declared input"), Members.Num(), 19);
	TSharedPtr<SIOExtendedPanel> Panel = SNew(SIOExtendedPanel);
	Panel->SelectSource(From, 0);
	Panel->Duplicate();
	TestEqual(TEXT("Duplicate creates a second row"), From->Connections.Num(), 2);
	Panel->EditRow(TEXT("Change test delay"), [](auto &R) { R.Delay = 0.75f; });
	TestTrue(TEXT("Duplicate edits are independent"), From->Connections.Num() == 2 && From->Connections[0].Delay == 0.25f);
	FString PreviousClipboard;
	FPlatformApplicationMisc::ClipboardPaste(PreviousClipboard);
	Panel->Copy();
	Panel->SelectSource(To, INDEX_NONE);
	Panel->Paste();
	FPlatformApplicationMisc::ClipboardCopy(*PreviousClipboard);
	TestTrue(TEXT("Cross-source paste preserves row data"),
	         To->Connections.Num() == 1 && To->Connections[0].Delay == 0.75f && To->Connections[0].MaxFires == 2 &&
	             To->Connections[0].Input == TEXT("Off") && To->Connections[0].TargetName == TEXT("Room"));
	TestTrue(TEXT("Destination can identify missing output"), !To->Outputs.Contains(TEXT("Pressed")));
	GEditor->UndoTransaction();
	TestEqual(TEXT("One undo removes paste"), To->Connections.Num(), 0);
	GEditor->RedoTransaction();
	TestEqual(TEXT("One redo restores paste"), To->Connections.Num(), 1);
	Panel->Refresh();
	if (Members.IsEmpty())
	{
		return false;
	}
	Panel->SelectSource(Members[0], INDEX_NONE);
	Panel->bInputs = true;
	Panel->Refresh();
	Panel.Reset();
	return true;
}
#endif
