#include "IOExtendedTrace.h"
#if WITH_EDITOR
#include "IOExtendedWorld.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
TArray<FIOTraceEvent> History;
uint64 Change = 0;
uint64 NextChain = 0;
double SessionStart = FPlatformTime::Seconds();
constexpr int32 Capacity = 4096;
} // namespace

TSharedPtr<FIOTraceRoute> FIOExtendedTrace::Begin(UWorld *World, UIOExtendedComponent *Source, FName Output, uint64 Chain,
												  uint64 Parent, FGuid Origin)
{
	if (!World || World->WorldType != EWorldType::PIE)
		return nullptr;
	auto Route = MakeShared<FIOTraceRoute>();
	// Join by a transport/save GUID; world clocks and local job numbers can repeat.
	if (!Chain && Origin.IsValid())
	{
		const int32 Previous = History.FindLastByPredicate([&](const auto& Event){ return Event.Route->Origin == Origin; });
		if (Previous != INDEX_NONE) Chain = History[Previous].Route->Chain;
	}
	Route->Origin = Origin.IsValid() ? Origin : FGuid::NewGuid();
	Route->Chain = Chain ? Chain : ++NextChain;
	Route->ParentDelivery = Parent;
	Route->World = World;
	Route->Map = UIOExtendedWorld::MapId(World);
	Route->WorldLabel = FString::Printf(TEXT("PIE %d / %s"), World->GetOutermost()->GetPIEInstanceID(),
										World->GetNetMode() == NM_Client	   ? TEXT("Client")
										: World->GetNetMode() == NM_Standalone ? TEXT("Standalone")
																			   : TEXT("Server"));
	Route->Output = Output;
	if (Source && Source->GetOwner())
	{
		auto *Actor = Source->GetOwner();
		Route->Start = Actor->GetActorLocation();
		Route->Source = Actor->GetActorLabel();
		Route->EditorComponent = UWorld::RemovePIEPrefix(Source->GetPathName());
	}
	return Route;
}

TSharedPtr<FIOTraceRoute> FIOExtendedTrace::Connection(const TSharedPtr<FIOTraceRoute> &Source, const FIOExtendedConnection &Row,
													   int32 Index, uint64 Batch)
{
	if (!Source)
		return nullptr;
	auto R = MakeShared<FIOTraceRoute>(*Source);
	R->Row = Index;
	if(Row.bUseVariable) R->VariableKey=UWorld::RemovePIEPrefix(Row.Variable.Container.ToSoftObjectPath().ToString())+TEXT("/")+Row.Variable.Name.ToString();
	R->AddressMode = Row.Address;
	R->AddressKey = Row.Address == EIOAddress::NamedGroup ? Row.TargetName.ToString()
														  : UWorld::RemovePIEPrefix(Row.DirectActor.ToSoftObjectPath().ToString());
	R->Limit = Row.MaxFires;
	R->Batch = Batch;
	R->Input = Row.Input;
	R->Value = Row.Parameter;
	R->Delay = Row.Delay;
	if (Row.Address == EIOAddress::NamedGroup)
		R->Address = Row.TargetName.ToString();
	else if (AActor *A = Row.DirectActor.Get())
		R->Address = A->GetActorLabel();
	else
		R->Address = Row.DirectActor.ToSoftObjectPath().ToString();
	return R;
}

void FIOExtendedTrace::Record(const TSharedPtr<const FIOTraceRoute> &Route, EIOTraceStage Stage, const FString &Detail,
							  const UIOExtendedComponent *Target, const FString &Key, uint64 Delivery, FGuid Receipt)
{
	if (!Route || !Route->World.IsValid())
		return;
	if (History.Num() == Capacity)
		History.RemoveAt(0, Capacity / 8, EAllowShrinking::No);
	auto &E = History.AddDefaulted_GetRef();
	E.Route = Route;
	E.Time = Route->World->GetTimeSeconds();
	E.SessionTime = FPlatformTime::Seconds() - SessionStart;
	E.Receipt = Receipt;
	E.Stage = Stage;
	E.Detail = Detail;
	E.Delivery = Delivery;
	if (Target && Target->GetOwner())
	{
		E.Target = Target->GetOwner()->GetActorLabel();
		E.End = Target->GetOwner()->GetActorLocation();
	}
	else
		E.Target = Key;
	++Change;
}

const TArray<FIOTraceEvent> &FIOExtendedTrace::Events()
{
	return History;
}
uint64 FIOExtendedTrace::Revision()
{
	return Change;
}
void FIOExtendedTrace::Reset()
{
	History.Reset();
	SessionStart = FPlatformTime::Seconds();
	++Change;
}
#endif
