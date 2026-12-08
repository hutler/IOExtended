#include "IOExtendedWorld.h"
#include "EngineUtils.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "UObject/Package.h"
#include "Engine/Level.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ScopeExit.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogIOExtended, Log, All);

namespace
{
FString Canonical(FString Path)
{
	while (Path.Contains(TEXT("UEDPIE_")))
	{
		const FString Next = UWorld::RemovePIEPrefix(Path);
		if (Next == Path)
			break;
		Path = Next;
	}
	return Path;
}

FString RowIdentity(const FIOExtendedConnection &Row, TMap<FString, int32> &Occurrences)
{
	FString Properties;
	// Keep the v0.2/v0.3 text signature for literal rows so saved fire counts survive upgrades.
	auto* Struct=FIOExtendedConnection::StaticStruct();
	if (Row.bUseVariable)
		Struct->ExportText(Properties,&Row,nullptr,nullptr,PPF_None,nullptr);
	else
	{
		TArray<FString> Fields;
		for (TFieldIterator<FProperty> It(Struct); It; ++It)
		{
			if (It->GetFName()==GET_MEMBER_NAME_CHECKED(FIOExtendedConnection,bUseVariable)) break;
			FString Text;
			if (It->ShouldPort(PPF_None) && It->ExportText_InContainer(0,Text,&Row,nullptr,nullptr,PPF_Delimited,nullptr))
				Fields.Add(It->GetName()+TEXT("=")+Text);
		}
		Properties=TEXT("(")+FString::Join(Fields,TEXT(","))+TEXT(")");
	}
	const FString Signature = FGuid::NewDeterministicGuid(Canonical(Properties)).ToString();
	return Signature + TEXT("/") + FString::FromInt(Occurrences.FindOrAdd(Signature)++);
}

bool MatchesAddress(const FIOIndexedEndpoint &E, const FIOExtendedConnection &Row)
{
	if (Row.Address == EIOAddress::NamedGroup)
		return !Row.TargetName.IsNone() && E.Group == Row.TargetName;
	if (Row.DirectActor.IsNull())
		return false;
	return Canonical(E.ActorPath.ToString()) == Canonical(Row.DirectActor.ToSoftObjectPath().ToString());
}
#if WITH_EDITOR
TSharedPtr<FIOTraceRoute> SavedRoute(UWorld* World, const FIOSavedDelivery& Data, uint64 Batch)
{
	auto Route = FIOExtendedTrace::Begin(World,nullptr,Data.TraceOutput,0,0,Data.TraceOrigin);
	if (Route)
	{
		Route->Source = Data.TraceSender.IsEmpty() ? Data.Source : Data.TraceSender;
		Route->Address = Data.TraceAddress.IsEmpty() ? Data.Key : Data.TraceAddress;
		Route->Input = Data.Input;
		Route->Value = Data.Value;
		Route->Batch = Batch;
		if (Data.HasTraceStart) Route->Start = Data.TraceStart;
	}
	return Route;
}
#endif
} // namespace

FString UIOExtendedWorld::MapId(const UWorld *World)
{
	return Canonical(World->GetOutermost()->GetName());
}

FString UIOExtendedWorld::EndpointKey(const UIOExtendedComponent &C)
{
	const AActor *A = C.GetOwner();
	if (!A || !C.GetWorld())
		return {};
	if (!C.PersistentId.IsNone())
		return TEXT("id/") + C.PersistentId.ToString();
	const bool Placed = !C.GetWorld()->IsGameWorld() || A->HasAnyFlags(RF_WasLoaded | RF_LoadCompleted) || A->IsNetStartupActor();
	if (!Placed)
		return FString::Printf(TEXT("session/%u/%s"), A->GetUniqueID(), *C.GetPathName(A));
	const FString Level = C.GetWorld()->GetWorldPartition() ? TEXT("partition") : Canonical(A->GetLevel()->GetOutermost()->GetName());
	return Level + TEXT("/") + A->GetName() + TEXT("/") + C.GetPathName(A);
}

void UIOExtendedWorld::Add(UIOExtendedComponent &C)
{
	if (!GetWorld()->IsGameWorld())
		return;
	const FString Key = EndpointKey(C);
	if (C.RegisteredName != C.TargetName || C.RegisteredKey != Key)
		Remove(C);
	if (!C.TargetName.IsNone())
	{
		Groups.FindOrAdd(C.TargetName).AddUnique(&C);
		C.RegisteredName = C.TargetName;
	}
	if (auto *Other = Live.Find(Key); Other && Other->IsValid() && Other->Get() != &C)
	{
		UE_LOG(LogIOExtended, Error, TEXT("Duplicate endpoint identity %s; assign unique Persistent IDs."), *Key);
		return;
	}
	Live.Add(Key, &C);
	C.RegisteredKey = Key;
	if (GetWorld()->IsGameWorld() && (Dormant.Contains(Key) || !Jobs.IsEmpty()))
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UIOExtendedWorld::Activate, Key));
}

void UIOExtendedWorld::Remove(UIOExtendedComponent &C)
{
	if (auto *Members = Groups.Find(C.RegisteredName))
	{
		Members->Remove(&C);
		if (Members->IsEmpty())
			Groups.Remove(C.RegisteredName);
	}
	C.RegisteredName = NAME_None;
	if (Live.FindRef(C.RegisteredKey) == &C)
		Live.Remove(C.RegisteredKey);
	C.RegisteredKey.Reset();
}

void UIOExtendedWorld::EndEndpoint(UIOExtendedComponent &C, EEndPlayReason::Type Reason)
{
	if (!GetWorld()->IsGameWorld() || GetWorld()->GetNetMode() == NM_Client)
		return;
	const FString Key = EndpointKey(C);
	if (Reason == EEndPlayReason::RemovedFromWorld && !Key.StartsWith(TEXT("session/")))
		Dormant.Add(Key, WriteState(C));
	else if (Reason == EEndPlayReason::Destroyed)
	{
		Dormant.Remove(Key);
		if (Catalog.ContainsByPredicate([&](const auto &E) { return E.Key == Key; }))
			Destroyed.Add(Key);
		for (auto It = Jobs.CreateIterator(); It; ++It)
			if (It.Value().Data.Key == Key && It.Value().Data.WaitForCell)
			{
#if WITH_EDITOR
				FIOExtendedTrace::Record(It.Value().Trace, EIOTraceStage::Skipped, TEXT("Target destroyed while queued"), &C, Key, It.Key());
#endif
				GetWorld()->GetTimerManager().ClearTimer(It.Value().Timer);
				It.RemoveCurrent();
			}
	}
}

void UIOExtendedWorld::Activate(FString Key)
{
	auto *C = Live.FindRef(Key).Get();
	if (!C || !C->IsRegistered() || !C->GetOwner()->HasActorBegunPlay())
		return;
	FIOEndpointState State;
	if (Dormant.RemoveAndCopyValue(Key, State))
		ReadState(*C, State);
	TArray<uint64> Ready;
	for (auto &Pair : Jobs)
	{
		if (Pair.Value.Data.Key != Key) continue;
#if WITH_EDITOR
		if (Pair.Value.WaitingForEndpoint)
		{
			Pair.Value.WaitingForEndpoint=false;
			FIOExtendedTrace::Record(Pair.Value.Trace,EIOTraceStage::CellReady,TEXT("Streamed endpoint registered and begun play"),C,Key,Pair.Key,Pair.Value.Data.TraceReceipt);
		}
#endif
		if (Pair.Value.Due) Ready.Add(Pair.Key);
	}
	Ready.Sort();
	for (uint64 Id : Ready)
		Dispatch(Id);
}

void UIOExtendedWorld::OnWorldBeginPlay(UWorld &World)
{
	Super::OnWorldBeginPlay(World);
	Catalog.Reset();
	for (TActorIterator<AIOPartitionIndex> Index(&World); Index; ++Index)
		Catalog.Append(Index->Endpoints);
	for (TActorIterator<AActor> Actor(&World); Actor; ++Actor)
		for (auto *C : TInlineComponentArray<UIOExtendedComponent *>(*Actor))
			if (C->IsRegistered())
				Add(*C);
}

void UIOExtendedWorld::FindTargets(const FIOExtendedConnection &Row, TArray<UIOExtendedComponent *> &Out) const
{
	Out.Reset();
	if (Row.Address == EIOAddress::DirectActor)
	{
		AActor *Actor = Row.DirectActor.Get();
		if (IsValid(Actor) && Actor->GetWorld() == GetWorld() && !Actor->IsActorBeingDestroyed())
		{
			Actor->GetComponents(Out);
		}
	}
	else if (!Row.TargetName.IsNone())
	{
#if WITH_EDITOR
		if (!GetWorld()->IsGameWorld())
		{
			// Read current instance properties after undo, BP reinstancing or duplication.
			for (TActorIterator<AActor> Actor(GetWorld()); Actor; ++Actor)
			{
				for (auto *C : TInlineComponentArray<UIOExtendedComponent *>(*Actor))
				{
					if (C->TargetName == Row.TargetName)
					{
						Out.Add(C);
					}
				}
			}
		}
		else
#endif
			if (const auto *Members = Groups.Find(Row.TargetName))
			for (const auto &Member : *Members)
			{
				if (auto *C = Member.Get())
				{
					Out.Add(C);
				}
			}
	}
	Out.RemoveAll([](const UIOExtendedComponent *C) {
		return !IsValid(C) || !C->IsRegistered() || !IsValid(C->GetOwner()) || C->GetOwner()->IsActorBeingDestroyed();
	});
}

#if WITH_EDITOR
TArray<FIOIndexedEndpoint> UIOExtendedWorld::FindOfflineTargets(const FIOExtendedConnection *Filter) const
{
	TArray<FIOIndexedEndpoint> Out;
	for (TActorIterator<AIOPartitionIndex> Index(GetWorld()); Index; ++Index)
	{
		for (const auto &Entry : Index->Endpoints)
		{
			if (Filter && !MatchesAddress(Entry, *Filter))
				continue;
			auto *Actor = Cast<AActor>(Entry.ActorPath.ResolveObject());
			if (!IsValid(Actor) || Actor->GetWorld() != GetWorld() || !Actor->GetRootComponent() ||
				!Actor->GetRootComponent()->IsRegistered())
				Out.Add(Entry);
		}
	}
	return Out;
}
#endif

#if WITH_EDITOR
void UIOExtendedWorld::TraceLogic(UIOExtendedComponent& Source,EIOTraceStage Stage,const FString& Detail)
{
	FIOExtendedTrace::Record(FIOExtendedTrace::Begin(GetWorld(),&Source,NAME_None,CurrentTraceChain,CurrentDelivery,CurrentTraceOrigin),Stage,Detail);
}
#endif

int32 UIOExtendedWorld::Emit(UIOExtendedComponent &Source, FName Output, FGuid RequestOrigin)
{
#if WITH_EDITOR
	const auto Trace = FIOExtendedTrace::Begin(GetWorld(), &Source, Output, RequestOrigin.IsValid() ? 0 : CurrentTraceChain, CurrentDelivery, RequestOrigin.IsValid() ? RequestOrigin : CurrentTraceOrigin);
	FIOExtendedTrace::Record(Trace, EIOTraceStage::Output);
	bool bMatchedRow = false;
#endif
	if (GetWorld()->GetNetMode() == NM_Client || Output.IsNone() || !Source.Outputs.Contains(Output))
	{
#if WITH_EDITOR
		FIOExtendedTrace::Record(Trace, EIOTraceStage::Skipped, GetWorld()->GetNetMode() == NM_Client ? TEXT("Emit requires authority") : TEXT("Undeclared output"));
#endif
		return 0;
	}
	const FString Origin = Source.GetPathName() + TEXT(".") + Output.ToString();
	if (Chain.Num() >= 32 || Chain.Contains(Origin))
	{
#if WITH_EDITOR
		FIOExtendedTrace::Record(Trace, EIOTraceStage::Skipped, TEXT("Immediate cycle or depth limit"));
#endif
		UE_LOG(LogIOExtended, Warning, TEXT("Immediate cycle/depth limit: %s -> %s"), *FString::Join(Chain, TEXT(" -> ")), *Origin);
		return 0;
	}
	Chain.Add(Origin);
	ON_SCOPE_EXIT
	{
		Chain.Pop();
	};
	TArray<uint64> Accepted;
	for (int32 Index = 0; Index < Source.Connections.Num(); ++Index)
	{
		auto& Row = Source.Connections[Index];
		if (Row.Output != Output)
			continue;
		const uint64 Batch = ++Sequence;
#if WITH_EDITOR
		bMatchedRow = true;
		const auto RowTrace = FIOExtendedTrace::Connection(Trace, Row, Index, Batch);
#endif
		if (Row.MaxFires > 0 && Row.TimesFired >= Row.MaxFires)
		{
#if WITH_EDITOR
			FIOExtendedTrace::Record(RowTrace, EIOTraceStage::Skipped, FString::Printf(TEXT("Fire limit %d/%d"), Row.TimesFired, Row.MaxFires));
#endif
			continue;
		}
		FIOValue Parameter=Row.Parameter;
		if (Row.bUseVariable)
		{
			FString Reason;
			if (!Row.Variable.Read(GetWorld(),Parameter,Reason) || Parameter.Type!=Row.Parameter.Type)
			{
				if(Reason.IsEmpty()) Reason=TEXT("Variable type does not match input");
#if WITH_EDITOR
				FIOExtendedTrace::Record(RowTrace,EIOTraceStage::Skipped,Reason);
#endif
				continue;
			}
#if WITH_EDITOR
			if(RowTrace) RowTrace->Value=Parameter;
#endif
		}
		const int32 Before = Accepted.Num();
		TSet<FString> Seen;
		auto Enqueue = [&](const FString &Key, UIOExtendedComponent *C, bool Wait) {
			const uint64 Id = ++Sequence;
			auto &J = Jobs.Add(Id);
			J.Batch = Batch;
			J.Data.Key = Key;
			J.Data.Source = Origin;
			J.Data.Input = Row.Input;
			J.Data.Value = Parameter;
			J.Data.Remaining = FMath::Max(0.f, Row.Delay);
			J.Data.WaitForCell = Wait;
			J.Receiver = C;
			J.Registration = C ? C->Registration : 0;
#if WITH_EDITOR
			J.Trace = RowTrace;
			if (RowTrace)
			{
				J.Data.TraceOrigin = RowTrace->Origin;
				J.Data.TraceReceipt = FGuid::NewGuid();
				J.Data.TraceSender = RowTrace->Source;
				J.Data.TraceOutput = RowTrace->Output;
				J.Data.TraceAddress = RowTrace->Address;
				J.Data.HasTraceStart = RowTrace->Start.IsSet();
				if (J.Data.HasTraceStart) J.Data.TraceStart = *RowTrace->Start;
				if (Wait && !C)
				{
					J.WaitingForEndpoint = true;
					FIOExtendedTrace::Record(RowTrace,EIOTraceStage::Waiting,TEXT("Indexed target / cell unloaded"),nullptr,Key,Id,J.Data.TraceReceipt);
				}
			}
			if (J.Data.Remaining > 0)
				FIOExtendedTrace::Record(RowTrace, EIOTraceStage::Scheduled, FString::Printf(TEXT("Delay %.2f s"), J.Data.Remaining), C, Key, Id, J.Data.TraceReceipt);
#endif
			Accepted.Add(Id);
		};
		TArray<UIOExtendedComponent *> Targets;
		FindTargets(Row, Targets);
		for (auto *C : Targets)
		{
			const FString Key = EndpointKey(*C);
			Seen.Add(Key);
			if (Destroyed.Contains(Key) || Live.FindRef(Key) != C)
			{
#if WITH_EDITOR
				FIOExtendedTrace::Record(RowTrace, EIOTraceStage::Skipped, TEXT("Destroyed or unregistered target"), C);
#endif
				continue;
			}
			if (C->Supports(Row.Input, Row.Parameter.Type))
				Enqueue(Key, C, Catalog.ContainsByPredicate([&](const auto &E) { return E.Key == Key; }));
			else
			{
#if WITH_EDITOR
				const FString Reason = C->Inputs.Contains(Row.Input)
					? FString::Printf(TEXT("Input parameter type mismatch: expected %s, received %s"), *UEnum::GetValueAsString(C->InputTypes.FindRef(Row.Input)), *UEnum::GetValueAsString(Row.Parameter.Type))
					: TEXT("Missing input port");
				FIOExtendedTrace::Record(RowTrace, EIOTraceStage::Skipped, Reason, C);
#endif
				UE_LOG(LogIOExtended, Warning, TEXT("#%llu %s missing/incompatible %s"), Batch, *Key, *Row.Input.ToString());
			}
		}
		for (const auto &E : Catalog)
		{
			if (Seen.Contains(E.Key) || Destroyed.Contains(E.Key) || Live.FindRef(E.Key).IsValid() || !MatchesAddress(E, Row))
				continue;
			const auto *Type = E.Ports.Find(Row.Input);
			if (Type && *Type == Row.Parameter.Type)
			{
				Seen.Add(E.Key);
				Enqueue(E.Key, nullptr, true);
			}
#if WITH_EDITOR
			else
				FIOExtendedTrace::Record(RowTrace, EIOTraceStage::Skipped, Type ? TEXT("Indexed input type mismatch") : TEXT("Missing indexed input"), nullptr, E.Key);
#endif
		}
		const int32 Count = Accepted.Num() - Before;
		if (Count && Row.MaxFires > 0)
			++Row.TimesFired;
		if (!Count && Targets.IsEmpty())
		{
#if WITH_EDITOR
			FIOExtendedTrace::Record(RowTrace, EIOTraceStage::Skipped, TEXT("No compatible loaded or indexed recipients"));
#endif
			UE_LOG(LogIOExtended, Warning, TEXT("#%llu %s: no loaded recipients or indexed compatible endpoints"), Batch, *Origin);
		}
		UE_LOG(LogIOExtended, Log, TEXT("#%llu %s -> %s.%s accepted %d, loaded %d, delay %.2f"), Batch, *Origin,
			   Row.Address == EIOAddress::NamedGroup ? *Row.TargetName.ToString() : *Row.DirectActor.ToString(), *Row.Input.ToString(),
			   Count, Targets.Num(), Row.Delay);
	}
#if WITH_EDITOR
	if (!bMatchedRow)
		FIOExtendedTrace::Record(Trace, EIOTraceStage::Skipped, TEXT("No connections for this output"));
#endif
	for (uint64 Id : Accepted)
		Schedule(Id);
	return Accepted.Num();
}

void UIOExtendedWorld::Schedule(uint64 Id)
{
	FJob *J = Jobs.Find(Id);
	if (!J)
		return;
	if (J->Data.Remaining > 0)
		GetWorld()->GetTimerManager().SetTimer(J->Timer, FTimerDelegate::CreateUObject(this, &UIOExtendedWorld::Dispatch, Id),
											   J->Data.Remaining, false);
	else
		Dispatch(Id);
}

void UIOExtendedWorld::Dispatch(uint64 Id)
{
	FJob *Found = Jobs.Find(Id);
	if (!Found)
		return;
	Found->Due = true;
	UIOExtendedComponent *C = Found->Receiver.Get();
	if (Found->Data.WaitForCell)
	{
		C = Live.FindRef(Found->Data.Key).Get();
		if (!C || !C->IsRegistered() || !C->GetOwner()->HasActorBegunPlay() || Dormant.Contains(Found->Data.Key))
		{
#if WITH_EDITOR
			if (!Found->WaitingForEndpoint)
				FIOExtendedTrace::Record(Found->Trace,EIOTraceStage::Waiting,TEXT("Waiting for cell / endpoint readiness"),C,Found->Data.Key,Id,Found->Data.TraceReceipt);
			Found->WaitingForEndpoint = true;
#endif
			return;
		}
	}
#if WITH_EDITOR
	if (Found->WaitingForEndpoint && C)
		FIOExtendedTrace::Record(Found->Trace,EIOTraceStage::CellReady,TEXT("Streamed endpoint ready"),C,Found->Data.Key,Id,Found->Data.TraceReceipt);
#endif
	FJob J = MoveTemp(*Found);
	Jobs.Remove(Id); // Consume before any Blueprint callback can re-enter delivery.
	if (!C || !C->IsRegistered() || (!J.Data.WaitForCell && C->Registration != J.Registration) || !IsValid(C->GetOwner()) ||
		C->GetOwner()->IsActorBeingDestroyed() || !C->Supports(J.Data.Input, J.Data.Value.Type))
	{
#if WITH_EDITOR
		const TCHAR* Reason = !IsValid(C) || !C->IsRegistered() ? TEXT("Target unloaded or unregistered") :
			(!IsValid(C->GetOwner()) || C->GetOwner()->IsActorBeingDestroyed()) ? TEXT("Target destroyed") :
			C->Registration != J.Registration && !J.Data.WaitForCell ? TEXT("Target registration changed") : TEXT("Input no longer compatible");
		FIOExtendedTrace::Record(J.Trace, EIOTraceStage::Skipped, Reason, IsValid(C) ? C : nullptr, J.Data.Key, Id);
#endif
		UE_LOG(LogIOExtended, Warning, TEXT("#%llu skipped unloaded, destroyed or incompatible %s"), J.Batch, *J.Data.Key);
		return;
	}
	TGuardValue<int32> Guard(InDelivery, InDelivery + 1);
#if WITH_EDITOR
	// Record entry before callbacks. A synchronous relay inherits this delivery even after a timer.
	TGuardValue<uint64> ChainScope(CurrentTraceChain, J.Trace ? J.Trace->Chain : 0);
	TGuardValue<FGuid> OriginScope(CurrentTraceOrigin, J.Trace ? J.Trace->Origin : FGuid());
	TGuardValue<uint64> DeliveryScope(CurrentDelivery, Id);
	FIOExtendedTrace::Record(J.Trace, EIOTraceStage::Delivered, {}, C, J.Data.Key, Id, J.Data.TraceReceipt);
#endif
	const uint32 Generation = C->Registration;
	if (C->bNotifyRemoteClients && C->GetOwner()->GetIsReplicated() && GetWorld()->GetNetMode() != NM_Standalone)
		C->NotifyRemoteInput(J.Data.Input, J.Data.Value);
	C->OnInputReceived.Broadcast(J.Data.Input);
	if (IsValid(C) && C->IsRegistered() && C->Registration == Generation)
		C->OnValueReceived.Broadcast(J.Data.Input, J.Data.Value);
	UE_LOG(LogIOExtended, Log, TEXT("#%llu delivered %s to %s"), J.Batch, *J.Data.Input.ToString(), *J.Data.Key);
}

FIOEndpointState UIOExtendedWorld::WriteState(UIOExtendedComponent &C) const
{
	FIOEndpointState State;
	TMap<FString, int32> Duplicates;
	for (const auto &Row : C.Connections)
	{
		const FString Id = RowIdentity(Row, Duplicates);
		if (Row.TimesFired > 0)
			State.Uses.Add(Id, Row.TimesFired);
	}
	if (C.bSaveOwnerProperties)
	{
		FMemoryWriter Writer(State.OwnerData);
		FObjectAndNameAsStringProxyArchive Ar(Writer, false);
		Ar.ArIsSaveGame = true;
		Ar.ArNoDelta = true;
		C.GetOwner()->Serialize(Ar);
	}
	return State;
}

void UIOExtendedWorld::ReadState(UIOExtendedComponent &C, const FIOEndpointState &State)
{
	TMap<FString, int32> Duplicates;
	for (auto &Row : C.Connections)
		Row.TimesFired = State.Uses.FindRef(RowIdentity(Row, Duplicates));
	if (C.bSaveOwnerProperties && !State.OwnerData.IsEmpty())
	{
		FMemoryReader Reader(State.OwnerData);
		FObjectAndNameAsStringProxyArchive Ar(Reader, false);
		Ar.ArIsSaveGame = true;
		Ar.ArNoDelta = true;
		C.GetOwner()->Serialize(Ar);
		C.OnStateRestored.Broadcast();
	}
}

UIOExtendedSaveGame *UIOExtendedWorld::CaptureIOSave()
{
	if (GetWorld()->GetNetMode() == NM_Client || InDelivery || !Chain.IsEmpty())
		return nullptr;
	auto *Save = NewObject<UIOExtendedSaveGame>();
	Save->Map = MapId(GetWorld());
	Save->Endpoints = Dormant;
	Save->Destroyed = Destroyed;
	for (const auto &Pair : Live)
		if (auto *C = Pair.Value.Get(); C && !Pair.Key.StartsWith(TEXT("session/")) && !Dormant.Contains(Pair.Key))
			Save->Endpoints.Add(Pair.Key, WriteState(*C));
	TArray<uint64> IDs;
	Jobs.GetKeys(IDs);
	IDs.Sort();
	for (uint64 Id : IDs)
	{
		const auto &J = Jobs[Id];
		if (J.Data.Key.StartsWith(TEXT("session/")))
		{
			UE_LOG(LogIOExtended, Warning, TEXT("Assign a Persistent ID to pending runtime recipient %s before saving."), *J.Data.Key);
			return nullptr;
		}
		auto &D = Save->Pending.Add_GetRef(J.Data);
		D.Remaining = J.Due ? 0.f : FMath::Max(0.f, GetWorld()->GetTimerManager().GetTimerRemaining(J.Timer));
	}
	return Save;
}

bool UIOExtendedWorld::RestoreIOSave(const UIOExtendedSaveGame *Save)
{
	return RestoreSnapshot(Save,TEXT("Memory snapshot"));
}

bool UIOExtendedWorld::RestoreSnapshot(const UIOExtendedSaveGame *Save,const FString& Context)
{
	if (!Save || Save->Format != 1 || Save->Map != MapId(GetWorld()) || GetWorld()->GetNetMode() == NM_Client || InDelivery ||
		!Chain.IsEmpty())
		return false;
	TGuardValue<int32> Guard(InDelivery, InDelivery + 1);
#if WITH_EDITOR
	for (const auto& Pair : Jobs)
		FIOExtendedTrace::Record(Pair.Value.Trace, EIOTraceStage::Skipped, TEXT("Queue replaced by SaveGame"), nullptr, Pair.Value.Data.Key, Pair.Key);
#endif
	ClearJobs();
	Dormant = Save->Endpoints;
	Destroyed = Save->Destroyed;
	const auto Existing = Live;
	for (const auto &Pair : Existing)
	{
		if (auto *C = Pair.Value.Get())
		{
			FIOEndpointState State;
			if (!C->GetOwner()->HasActorBegunPlay() && Dormant.Contains(Pair.Key))
			{
				GetWorld()->GetTimerManager().SetTimerForNextTick(
					FTimerDelegate::CreateUObject(this, &UIOExtendedWorld::Activate, Pair.Key));
				continue;
			}
			if (Dormant.RemoveAndCopyValue(Pair.Key, State))
				ReadState(*C, State);
			else
				for (auto &Row : C->Connections)
					Row.TimesFired = 0;
		}
	}
	for (const auto &Data : Save->Pending)
	{
		if (Destroyed.Contains(Data.Key))
			continue;
		const uint64 Id = ++Sequence;
		auto &J = Jobs.Add(Id);
		J.Batch = Id;
		J.Data = Data;
#if WITH_EDITOR
		if (auto Restored = SavedRoute(GetWorld(),Data,Id))
		{
			J.Data.TraceOrigin = Restored->Origin;
			if (!J.Data.TraceReceipt.IsValid()) J.Data.TraceReceipt = FGuid::NewGuid();
			J.Trace = Restored;
			FIOExtendedTrace::Record(J.Trace, EIOTraceStage::Restored, FString::Printf(TEXT("%s / %.2f s remaining"), *Context, Data.Remaining), nullptr, Data.Key, Id, J.Data.TraceReceipt);
		}
#endif
		J.Receiver = Live.FindRef(Data.Key);
		J.Registration = J.Receiver.IsValid() ? J.Receiver->Registration : 0;
		// An explicitly identified actor may respawn after loading the slot.
		J.Data.WaitForCell |= !J.Receiver.IsValid() || Dormant.Contains(Data.Key);
#if WITH_EDITOR
		if (J.Trace && !J.Receiver.IsValid() && J.Data.WaitForCell)
		{
			J.WaitingForEndpoint = true;
			FIOExtendedTrace::Record(J.Trace,EIOTraceStage::Waiting,TEXT("Restored queue / endpoint offline"),nullptr,Data.Key,Id,J.Data.TraceReceipt);
		}
#endif
		Schedule(Id);
	}
	return true;
}

bool UIOExtendedWorld::SaveIOSlot(const FString &Slot, int32 UserIndex)
{
	auto *Save = CaptureIOSave();
	if (!Save || Slot.IsEmpty() || !UGameplayStatics::SaveGameToSlot(Save,Slot,UserIndex)) return false;
#if WITH_EDITOR
	for (const auto& D : Save->Pending)
		FIOExtendedTrace::Record(SavedRoute(GetWorld(),D,0),EIOTraceStage::Saved,FString::Printf(TEXT("Slot %s / %.2f s remaining"),*Slot,D.Remaining),nullptr,D.Key,0,D.TraceReceipt);
#endif
	return true;
}
bool UIOExtendedWorld::LoadIOSlot(const FString &Slot, int32 UserIndex)
{
	return !Slot.IsEmpty() && RestoreSnapshot(Cast<UIOExtendedSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, UserIndex)), TEXT("Slot ")+Slot);
}
void UIOExtendedWorld::ClearJobs()
{
	for (auto &Pair : Jobs)
		GetWorld()->GetTimerManager().ClearTimer(Pair.Value.Timer);
	Jobs.Reset();
}
void UIOExtendedWorld::Deinitialize()
{
	GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
	ClearJobs();
	Live.Reset();
	Dormant.Reset();
	Groups.Reset();
	Catalog.Reset();
	Destroyed.Reset();
	Super::Deinitialize();
}
