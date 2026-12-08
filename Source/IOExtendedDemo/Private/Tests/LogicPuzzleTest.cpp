#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "IOVariables.h"
#include "IOExtendedWorld.h"
#include "IOExtendedRelay.h"
#include "SwitchLampActors.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
FIOValue Integer(int32 N)
{
	FIOValue V;
	V.Type = EIOValueType::Integer;
	V.IntValue = N;
	return V;
}
FIOValue Boolean(bool B)
{
	FIOValue V;
	V.Type = EIOValueType::Bool;
	V.BoolValue = B;
	return V;
}
FIOOperand Operand(AIOVariables *Vars, FName Name)
{
	FIOOperand Result;
	Result.bUseVariable = true;
	Result.Variable.Container = Vars;
	Result.Variable.Name = Name;
	return Result;
}
FIOExtendedConnection &Wire(UIOExtendedComponent *Source, FName Out, AActor *Dest, FName Input, FIOValue Value = {})
{
	Source->Outputs.AddUnique(Out);
	auto &Row = Source->Connections.AddDefaulted_GetRef();
	Row.Output = Out;
	Row.Address = EIOAddress::DirectActor;
	Row.DirectActor = Dest;
	Row.Input = Input;
	Row.Parameter = Value;
	return Row;
}
class FCheckLogicPuzzle : public IAutomationLatentCommand
{
  public:
	explicit FCheckLogicPuzzle(FAutomationTestBase &InTest) : Test(InTest) {}
	bool Update() override
	{
		if (GetCurrentRunTime() > 35)
		{
			Test.AddError(TEXT("Timed out waiting for replicated variables, door, or timed actors"));
			return true;
		}
		UWorld *Server = nullptr;
		UWorld *Client = nullptr;
		for (const auto &C : GEngine->GetWorldContexts())
		{
			UWorld *World = C.World();
			if (C.WorldType != EWorldType::PIE || !World || !World->HasBegunPlay())
				continue;
			if (World->GetNetMode() == NM_ListenServer)
				Server = World;
			if (World->GetNetMode() == NM_Client)
				Client = World;
		}
		if (!Server || !Client)
			return false;
		TActorIterator<AIODemoDoor> Door(Server);
		if (!Door)
			return false;
		if (!Vars.IsValid())
		{
			SetUp(Server, *Door);
			return false;
		}
		TActorIterator<AIOVariables> Replica(Client);
		TActorIterator<AIODemoDoor> ClientDoor(Client);
		if (!Replica || !ClientDoor)
			return false;
		FIOValue Replicated;
		if (!Replica->GetVariable(TEXT("Fuses"), Replicated) || Replicated.IntValue != 3 || !ClientDoor->IsOpen())
			return false;
		if (CapturedValue->Count != 2 || TimedOutputs->Count < 3)
			return false;
		Test.TestEqual(TEXT("Timer, mover and timeline completed once"), TimedOutputs->Count, 3);
		Test.TestTrue(TEXT("Mover reached its authored offset"), Mover->GetActorLocation().Equals(FVector(0, 0, 100), .01));
		Test.TestTrue(TEXT("Client received new Bool as well as Integer"),
					  Replica->GetVariable(TEXT("PowerOn"), Replicated) && Replicated.BoolValue);
		Test.TestEqual(TEXT("Client cannot execute a connection"), Replica->IO->EmitOutput(TEXT("Changed.Fuses")), 0);
		Test.AddInfo(TEXT("PIE_LOGIC: third fuse with power off kept the door closed; switching power on opened the replicated door. "
						  "Delayed input sampled 2; clients received 3. Disk restored opted-in values."));
		return true;
	}

  private:
	void SetUp(UWorld *W, AIODemoDoor *Door)
	{
		AIOVariables *Store = W->SpawnActorDeferred<AIOVariables>(AIOVariables::StaticClass(), FTransform::Identity);
		auto Define = [Store](FName Name, FIOValue V, bool Save) {
			auto &Def = Store->Definitions.AddDefaulted_GetRef();
			Def.Name = Name;
			Def.Value = V;
			Def.bSave = Save;
		};
		Define(TEXT("Fuses"), Integer(0), true);
		Define(TEXT("Required"), Integer(3), false);
		Define(TEXT("PowerOn"), Boolean(false), true);
		Define(TEXT("Scratch"), Integer(0), false);
		Store->IO->AssignPersistentId(TEXT("FuseBox"));
		Store->FinishSpawning(FTransform::Identity);
		Vars = Store;
		auto *Switch = W->SpawnActor<AIOBranch>()->IO.Get();
		auto *Compare = W->SpawnActor<AIOCompare>();
		auto *Gate = W->SpawnActor<AIOBooleanGate>();
		auto *Branch = W->SpawnActor<AIOBranch>();
		CapturedValue = W->SpawnActorDeferred<AIOCounter>(AIOCounter::StaticClass(),FTransform::Identity);
		CapturedValue->IO->AssignPersistentId(TEXT("SampleReceiver"));
		CapturedValue->FinishSpawning(FTransform::Identity);
		TimedOutputs = W->SpawnActor<AIOCounter>();
		Compare->Left = Operand(Store, TEXT("Fuses"));
		Compare->Right = Operand(Store, TEXT("Required"));
		Compare->Operation = EIOComparison::GreaterOrEqual;
		FIOOperand Interlock;
		Interlock.Literal = Boolean(true);
		Gate->Conditions = {Operand(Store, TEXT("PowerOn")), Interlock};
		Wire(Switch, TEXT("Fuse"), Store, TEXT("Add.Fuses"), Integer(1));
		Wire(Switch, TEXT("Power"), Store, TEXT("Toggle.PowerOn"));
		Wire(Store->IO, TEXT("Changed.Fuses"), Compare, TEXT("Test"));
		Wire(Store->IO, TEXT("Changed.PowerOn"), Compare, TEXT("Test"));
		Wire(Compare->IO, TEXT("True"), Gate, TEXT("Test"));
		Wire(Gate->IO, TEXT("True"), Door, TEXT("SetOpen"), Boolean(true));
		auto &Read = Wire(Switch, TEXT("Read"), CapturedValue.Get(), TEXT("Set"), Integer(0));
		Read.Delay = .12f;
		Read.bUseVariable = true;
		Read.Variable = Operand(Store, TEXT("Fuses")).Variable;
		Wire(Switch, TEXT("Scratch"), Store, TEXT("Add.Scratch"), Integer(1));
		Wire(Switch, TEXT("Clear"), Store, TEXT("Set.Fuses"), Integer(0));
		auto &Bad = Wire(Switch, TEXT("Bad"), Branch, TEXT("SetAndTest"), Boolean(false));
		Bad.bUseVariable = true;
		Bad.Variable = Operand(Store, TEXT("Fuses")).Variable;
		Test.TestEqual(TEXT("Mismatched variable rejected"), Switch->EmitOutput(TEXT("Bad")), 0);
		Switch->EmitOutput(TEXT("Fuse"));
		Switch->EmitOutput(TEXT("Fuse"));
		Switch->EmitOutput(TEXT("Read"));
		Switch->EmitOutput(TEXT("Fuse"));
		Test.TestFalse(TEXT("Three fuses without power keep the door closed"), Door->IsOpen());
		Switch->EmitOutput(TEXT("Power"));
		Test.TestTrue(TEXT("Power and sufficient fuses open the actual hall door"), Door->IsOpen());
		const FString Slot = TEXT("FusePuzzle_") + FGuid::NewGuid().ToString();
		auto *Registry = W->GetSubsystem<UIOExtendedWorld>();
		Test.TestTrue(TEXT("Saved opted-in variable values to disk"), Registry->SaveIOSlot(Slot));
		Switch->EmitOutput(TEXT("Clear"));
		Switch->EmitOutput(TEXT("Power"));
		Switch->EmitOutput(TEXT("Scratch"));
		Test.TestTrue(TEXT("Loaded variable values from disk"), Registry->LoadIOSlot(Slot));
		UGameplayStatics::DeleteGameInSlot(Slot, 0);
		FIOValue V;
		Test.TestTrue(TEXT("Saved fuse count restored"), Store->GetVariable(TEXT("Fuses"), V) && V.IntValue == 3);
		Test.TestTrue(TEXT("Unsaved variable retains current value"), Store->GetVariable(TEXT("Scratch"), V) && V.IntValue == 1);
		bool Changed = false, Evaluated = false, Rejected = false;
		for (const auto &Event : FIOExtendedTrace::Events())
		{
			Changed |= Event.Stage == EIOTraceStage::StateChanged && Event.Detail.Contains(TEXT("Fuses: 2 → 3"));
			Evaluated |= Event.Stage == EIOTraceStage::Evaluated && Event.Detail == TEXT("Gate = true");
			Rejected |= Event.Stage == EIOTraceStage::Skipped && Event.Detail.Contains(TEXT("Variable type"));
		}
		Test.TestTrue(TEXT("Trace records old and new values, predicate and rejection"), Changed && Evaluated && Rejected);
		auto *Timer = W->SpawnActor<AIOSignalTimer>();
		Timer->Interval = .1f;
		Timer->bRepeat = false;
		auto *Timeline = W->SpawnActor<AIOSignalTimeline>();
		Timeline->Duration = .15f;
		Mover = W->SpawnActor<AIOMover>();
		Mover->Duration = .1f;
		Mover->Offset = FVector(0, 0, 100);
		Wire(Timer->IO, TEXT("Tick"), TimedOutputs.Get(), TEXT("Increment"));
		Wire(Timeline->IO, TEXT("Finished"), TimedOutputs.Get(), TEXT("Increment"));
		Wire(Mover->IO, TEXT("Opened"), TimedOutputs.Get(), TEXT("Increment"));
		Wire(Switch, TEXT("Start"), Timer, TEXT("Start"));
		Wire(Switch, TEXT("Start"), Timeline, TEXT("Play"));
		Wire(Switch, TEXT("Start"), Mover.Get(), TEXT("Open"));
		Switch->EmitOutput(TEXT("Start"));
		auto *Global = W->SpawnActor<AIOGlobalEvent>();
		auto *Listener = W->SpawnActor<AIOGlobalEvent>();
		Global->EventName = Listener->EventName = TEXT("Alarm");
		auto *Relay = W->SpawnActor<AIOExtendedRelay>();
		auto *Count = W->SpawnActor<AIOCounter>();
		Wire(Listener->IO, TEXT("OnEvent"), Relay, TEXT("Trigger"));
		Wire(Relay->IO, TEXT("Then"), Count, TEXT("Increment"));
		Wire(Switch, TEXT("Alarm"), Global, TEXT("Broadcast"));
		Wire(Switch, TEXT("DisableRelay"), Relay, TEXT("Disable"));
		Switch->EmitOutput(TEXT("Alarm"));
		Switch->EmitOutput(TEXT("DisableRelay"));
		Switch->EmitOutput(TEXT("Alarm"));
		Test.TestEqual(TEXT("Named broadcast delivered through enabled relay once"), Count->Count, 1);
		auto *Spawner = W->SpawnActor<AIOSpawner>();
		Spawner->ActorClass = AIOCounter::StaticClass();
		Wire(Switch, TEXT("Spawn"), Spawner, TEXT("Spawn"));
		Switch->EmitOutput(TEXT("Spawn"));
		Test.TestTrue(TEXT("Spawner created configured actor"),
					  Spawner->LastSpawned.IsValid() && Spawner->LastSpawned->IsA<AIOCounter>());
	}
	FAutomationTestBase &Test;
	TWeakObjectPtr<AIOVariables> Vars;
	TWeakObjectPtr<AIOCounter> CapturedValue, TimedOutputs;
	TWeakObjectPtr<AIOMover> Mover;
};
} // namespace
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIOLogicPuzzleTest, "IOExtended.PIE.LogicPuzzle",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FIOLogicPuzzleTest::RunTest(const FString &)
{
	if (!FEditorFileUtils::LoadMap(
			FPackageName::LongPackageNameToFilename(TEXT("/Game/Maps/SignalHall"), FPackageName::GetMapPackageExtension()), false,
			false))
		return false;
	auto *Settings = DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(), GetTransientPackage());
	Settings->SetPlayNetMode(PIE_ListenServer);
	Settings->SetRunUnderOneProcess(true);
	Settings->SetPlayNumberOfClients(2);
	FRequestPlaySessionParams P;
	P.EditorPlaySettings = Settings;
	P.StartLocation = FVector(0, 0, 180);
	P.bAllowOnlineSubsystem = false;
	GEditor->RequestPlaySession(P);
	ADD_LATENT_AUTOMATION_COMMAND(FCheckLogicPuzzle(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}
#endif
