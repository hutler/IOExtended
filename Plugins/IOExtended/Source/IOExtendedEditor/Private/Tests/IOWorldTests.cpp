#if WITH_DEV_AUTOMATION_TESTS

#include "IOTestReceipt.h"
#include "IOExtendedWorld.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "TimerManager.h"

namespace
{
UIOExtendedComponent *MakeEndpoint(UWorld *World, FName Group)
{
	auto *A = World->SpawnActor<AActor>();
	auto *C = NewObject<UIOExtendedComponent>(A);
	A->AddInstanceComponent(C);
	C->TargetName = Group;
	C->Inputs.Add(TEXT("Set"));
	C->Outputs.Add(TEXT("Go"));
	C->InputTypes.Add(TEXT("Set"), EIOValueType::Integer);
	C->RegisterComponent();
	return C;
}

class FVerifyDeliveries : public IAutomationLatentCommand
{
  public:
	explicit FVerifyDeliveries(FAutomationTestBase &InTest) : Test(InTest) {}
	~FVerifyDeliveries()
	{
		if (World)
		{
			World->DestroyWorld(false);
		}
		if (Other)
		{
			Other->DestroyWorld(false);
		}
	}
	virtual bool Update() override
	{
		if (!World)
		{
			World = UWorld::CreateWorld(EWorldType::PIE, false);
			Other = UWorld::CreateWorld(EWorldType::PIE, false);
			// Give actor lifecycle functions a context during setup. These isolated test
			// worlds advance their timers explicitly on subsequent automation updates.
			GEngine->CreateNewWorldContext(EWorldType::PIE).SetCurrentWorld(World);
			GEngine->CreateNewWorldContext(EWorldType::PIE).SetCurrentWorld(Other);
			ON_SCOPE_EXIT
			{
				GEngine->DestroyWorldContext(World);
				GEngine->DestroyWorldContext(Other);
			};
			auto *Source = MakeEndpoint(World, NAME_None);
			auto *Receiver = MakeEndpoint(World, TEXT("Test.Bank"));
			MakeEndpoint(Other, TEXT("Test.Bank"));
			auto *InputLog = NewObject<UIOTestReceipt>(Receiver);
			Receipt.Reset(InputLog);
			Receiver->OnValueReceived.AddDynamic(InputLog, &UIOTestReceipt::Record);
			auto &Row = Source->Connections.AddDefaulted_GetRef();
			Row.Output = TEXT("Go");
			Row.TargetName = TEXT("Test.Bank");
			Row.Input = TEXT("Set");
			Row.Parameter.Type = EIOValueType::Integer;
			Row.Parameter.IntValue = 11;
			int32 OnStart = 0;
			const auto OnStartHandle = World->OnWorldBeginPlay.AddLambda([&] { OnStart = Source->EmitOutput(TEXT("Go")); });
			World->BeginPlay();
			World->OnWorldBeginPlay.Remove(OnStartHandle);
			Test.TestEqual(TEXT("Startup delivery sees only the placed receiver in this PIE world"), OnStart, 1);
			Test.TestEqual(TEXT("Received at world start"), InputLog->Values.Num(), 1);
			InputLog->Values.Reset();
			FIOExtendedConnection Direct = Row;
			Direct.Address = EIOAddress::DirectActor;
			Direct.DirectActor = Receiver->GetOwner();
			Direct.Parameter.Type = EIOValueType::Name;
			Direct.Parameter.NameValue = TEXT("abc");
			Receiver->InputTypes[TEXT("Set")] = EIOValueType::Name;
			Source->Connections[0] = Direct;
			Test.TestEqual(TEXT("Typed direct delivery"), Source->EmitOutput(TEXT("Go")), 1);
			Test.TestTrue(TEXT("Direct name value"), InputLog->Values.Num() == 1 && InputLog->Values[0].NameValue == TEXT("abc"));
			Receiver->InputTypes[TEXT("Set")] = EIOValueType::Integer;
			Row.Address = EIOAddress::NamedGroup;
			Row.Parameter.Type = EIOValueType::Integer;
			Row.Parameter.IntValue = 11;
			Row.Delay = 0.1f;
			Row.MaxFires = 2;
			InputLog->Values.Reset();
			Receiver->SetTargetName(NAME_None);
			Test.AddExpectedMessagePlain(TEXT("no loaded recipients"), ELogVerbosity::Warning);
			Test.TestEqual(TEXT("Empty group preserves limit"), Source->EmitOutput(TEXT("Go")), 0);
			Receiver->SetTargetName(TEXT("Test.Bank"));
			auto *Leaving = MakeEndpoint(World, TEXT("Test.Bank"));
			Test.TestEqual(TEXT("Two recipients, one use"), Source->EmitOutput(TEXT("Go")), 2);
			Row.Parameter.IntValue = 22;
			Test.TestEqual(TEXT("Independent second delivery"), Source->EmitOutput(TEXT("Go")), 2);
			Test.TestEqual(TEXT("Limit exhausted"), Source->EmitOutput(TEXT("Go")), 0);
			Leaving->UnregisterComponent();
			Leaving->RegisterComponent();
			auto *Late = MakeEndpoint(World, TEXT("Test.Bank"));
			LateReceipt.Reset(NewObject<UIOTestReceipt>(Late));
			Late->OnValueReceived.AddDynamic(LateReceipt.Get(), &UIOTestReceipt::Record);
			Source->GetOwner()->Destroy();
			Test.AddExpectedMessagePlain(TEXT("skipped unloaded"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains,
			                             2);
			TArray<UIOExtendedComponent *> Members;
			FIOExtendedConnection Lookup;
			Lookup.TargetName = TEXT("Test.Bank");
			World->GetSubsystem<UIOExtendedWorld>()->FindTargets(Lookup, Members);
			Test.TestEqual(TEXT("Late spawn joins subsequent group resolution"), Members.Num(), 3);
			Leaving->GetOwner()->Destroy();
			World->GetSubsystem<UIOExtendedWorld>()->FindTargets(Lookup, Members);
			Test.TestEqual(TEXT("Destroyed member leaves index"), Members.Num(), 2);
			return false;
		}
		World->GetTimerManager().Tick(0.25f);
		if (Receipt->Values.Num() < 2 && GetCurrentRunTime() < 5)
		{
			return false;
		}
		Test.TestEqual(TEXT("Both delayed deliveries survive sender destruction"), Receipt->Values.Num(), 2);
		Test.TestTrue(TEXT("Each delivery owns its argument"), Receipt->Values.ContainsByPredicate([](const auto &V) {
			return V.IntValue == 11;
		}) && Receipt->Values.ContainsByPredicate([](const auto &V) { return V.IntValue == 22; }));
		Test.TestEqual(TEXT("Late receiver gets no previous deliveries"), LateReceipt->Values.Num(), 0);
		const auto& Events = FIOExtendedTrace::Events();
		auto HasSkip = [&](const TCHAR* Reason) {
			return Events.ContainsByPredicate([&](const FIOTraceEvent& E) {
				return E.Route->World.Get() == World && E.Stage == EIOTraceStage::Skipped && E.Detail.Contains(Reason);
			});
		};
		Test.TestTrue(TEXT("Trace explains empty address"), HasSkip(TEXT("No compatible loaded")));
		Test.TestTrue(TEXT("Trace explains a spent fire limit"), HasSkip(TEXT("Fire limit 2/2")));
		Test.TestTrue(TEXT("Trace explains stale receiver"), HasSkip(TEXT("unloaded or unregistered")) || HasSkip(TEXT("registration changed")) || HasSkip(TEXT("destroyed")));
		auto *Loop = MakeEndpoint(World, TEXT("Loop"));
		auto &Row = Loop->Connections.AddDefaulted_GetRef();
		Row.Output = TEXT("Go");
		Row.Input = TEXT("Set");
		Row.TargetName = TEXT("Loop");
		Row.Parameter.Type = EIOValueType::Float;
		Loop->InputTypes[TEXT("Set")] = EIOValueType::Float;
		auto *Watch = NewObject<UIOTestReceipt>(Loop);
		Watch->Reemit = TEXT("Go");
		Loop->OnValueReceived.AddDynamic(Watch, &UIOTestReceipt::Record);
		Test.AddExpectedMessagePlain(TEXT("Immediate cycle/depth limit"), ELogVerbosity::Warning);
		Row.Parameter.FloatValue = 2.5f;
		Loop->EmitOutput(TEXT("Go"));
		Test.TestTrue(TEXT("Trace explains immediate cycle"), HasSkip(TEXT("Immediate cycle")));
		Loop->Connections[0].Parameter.Type = EIOValueType::Bool;
		Test.AddExpectedMessagePlain(TEXT("missing/incompatible"), ELogVerbosity::Warning);
		Loop->EmitOutput(TEXT("Go"));
		Test.TestTrue(TEXT("Trace explains wrong input type"), HasSkip(TEXT("type mismatch")));
		Test.TestTrue(TEXT("Loop stopped after one typed callback"), Watch->Values.Num() == 1 && Watch->Values[0].FloatValue == 2.5f);
		return true;
	}

  private:
	FAutomationTestBase &Test;
	UWorld *World = nullptr;
	UWorld *Other = nullptr;
	TStrongObjectPtr<UIOTestReceipt> Receipt;
	TStrongObjectPtr<UIOTestReceipt> LateReceipt;
};
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIOWorldTest, "IOExtended.Runtime.Delivery",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FIOWorldTest::RunTest(const FString &)
{
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyDeliveries(*this));
	return true;
}
#endif
