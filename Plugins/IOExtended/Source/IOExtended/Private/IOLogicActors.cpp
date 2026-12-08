#include "IOLogicActors.h"
#include "IOExtendedWorld.h"
#include "Components/BoxComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#if WITH_EDITOR
#include "Logging/MessageLog.h"
#include "Misc/UObjectToken.h"

static void ReportMapError(AActor *Actor, const FString &Error)
{
	FMessageLog(TEXT("MapCheck"))
		.Error()
		->AddToken(FUObjectToken::Create(Actor))
		->AddToken(FTextToken::Create(FText::FromString(Error)));
}
#endif
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "WorldPartition/DataLayer/DataLayerManager.h"

AIOLogicActor::AIOLogicActor()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	IO = CreateDefaultSubobject<UIOExtendedComponent>(TEXT("IO"));
}
void AIOLogicActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	IO->OnValueReceived.AddUniqueDynamic(this, &AIOLogicActor::Receive);
}
void AIOLogicActor::Receive(FName Port, const FIOValue &Value)
{
	if (HasAuthority())
		Input(Port, Value);
}
void AIOLogicActor::Send(FName Port)
{
	IO->EmitOutput(Port);
}
void AIOLogicActor::Typed(FName Port, EIOValueType Type)
{
	IO->Inputs.AddUnique(Port);
	IO->InputTypes.Add(Port, Type);
}
void AIOLogicActor::Report(const FString &Detail, bool Failed)
{
#if WITH_EDITOR
	if (auto *W = GetWorld()->GetSubsystem<UIOExtendedWorld>())
		W->TraceLogic(*IO, Failed ? EIOTraceStage::Skipped : EIOTraceStage::Evaluated, Detail);
#endif
}
AIOCounter::AIOCounter()
{
	IO->Inputs = {TEXT("Reset"), TEXT("Increment"), TEXT("Decrement")};
	Typed(TEXT("Add"), EIOValueType::Integer);
	Typed(TEXT("Set"), EIOValueType::Integer);
	IO->Outputs = {TEXT("Changed"), TEXT("ReachedTarget")};
	IO->bSaveOwnerProperties = true;
}
void AIOCounter::Input(FName Port, const FIOValue &V)
{
	const int32 Old = Count;
	const int64 Delta = Port == TEXT("Increment") ? 1 : Port == TEXT("Decrement") ? -1 : V.IntValue;
	Count = Port == TEXT("Reset") ? 0
			: Port == TEXT("Set") ? V.IntValue
								  : static_cast<int32>(FMath::Clamp<int64>(int64(Count) + Delta, MIN_int32, MAX_int32));
	if (Count == Old)
		return;
	const bool Hit = Count == Target;
	Send(TEXT("Changed"));
	if (Hit)
		Send(TEXT("ReachedTarget"));
}
AIOBranch::AIOBranch()
{
	IO->Inputs = {TEXT("Test"), TEXT("Toggle")};
	Typed(TEXT("Set"), EIOValueType::Bool);
	Typed(TEXT("SetAndTest"), EIOValueType::Bool);
	IO->Outputs = {TEXT("True"), TEXT("False")};
	IO->bSaveOwnerProperties = true;
}
void AIOBranch::Input(FName Port, const FIOValue &V)
{
	if (Port == TEXT("Toggle"))
		Condition = !Condition;
	if (Port == TEXT("Set") || Port == TEXT("SetAndTest"))
		Condition = V.BoolValue;
	if (Port == TEXT("Test") || Port == TEXT("SetAndTest"))
	{
		Report(Condition ? TEXT("Branch = true") : TEXT("Branch = false"));
		Send(Condition ? TEXT("True") : TEXT("False"));
	}
}
bool FIOOperand::Read(const UWorld *W, FIOValue &Out, FString &Error) const
{
	if (bUseVariable)
		return Variable.Read(W, Out, Error);
	Out = Literal;
	return true;
}
AIOCompare::AIOCompare()
{
	IO->Inputs = {TEXT("Test")};
	IO->Outputs = {TEXT("True"), TEXT("False")};
	Left.Literal.Type = Right.Literal.Type = EIOValueType::Integer;
}
bool AIOCompare::Evaluate(bool &Result, FString &Error) const
{
	FIOValue A, B;
	if (!Left.Read(GetWorld(), A, Error) || !Right.Read(GetWorld(), B, Error))
		return false;
	auto Numeric = [](EIOValueType T) { return T == EIOValueType::Integer || T == EIOValueType::Float; };
	if (Numeric(A.Type) && Numeric(B.Type))
	{
		const double L = A.Type == EIOValueType::Integer ? double(A.IntValue) : double(A.FloatValue);
		const double R = B.Type == EIOValueType::Integer ? double(B.IntValue) : double(B.FloatValue);
		switch (Operation)
		{
		case EIOComparison::Equal:
			Result = L == R;
			break;
		case EIOComparison::NotEqual:
			Result = L != R;
			break;
		case EIOComparison::Less:
			Result = L < R;
			break;
		case EIOComparison::LessOrEqual:
			Result = L <= R;
			break;
		case EIOComparison::Greater:
			Result = L > R;
			break;
		case EIOComparison::GreaterOrEqual:
			Result = L >= R;
			break;
		}
	}
	else if (A.Type == B.Type && (A.Type == EIOValueType::Bool || A.Type == EIOValueType::Name) &&
			 (Operation == EIOComparison::Equal || Operation == EIOComparison::NotEqual))
	{
		Result = A.Type == EIOValueType::Bool ? A.BoolValue == B.BoolValue : A.NameValue == B.NameValue;
		if (Operation == EIOComparison::NotEqual)
			Result = !Result;
	}
	else
	{
		Error = TEXT("Incompatible comparison operands");
		return false;
	}
	return true;
}
void AIOCompare::Input(FName, const FIOValue &)
{
	bool Result = false;
	FString Error;
	if (!Evaluate(Result, Error))
	{
		Report(Error, true);
		return;
	}
	Report(Result ? TEXT("Comparison = true") : TEXT("Comparison = false"));
	Send(Result ? TEXT("True") : TEXT("False"));
}
AIOBooleanGate::AIOBooleanGate()
{
	IO->Inputs = {TEXT("Test")};
	IO->Outputs = {TEXT("True"), TEXT("False")};
}
bool AIOBooleanGate::Evaluate(bool &Result, FString &Error) const
{
	if (Conditions.IsEmpty())
	{
		Error = TEXT("No Boolean conditions configured");
		return false;
	}
	Result = Mode == EIOGateMode::All;
	for (const auto &Condition : Conditions)
	{
		FIOValue V;
		if (!Condition.Read(GetWorld(), V, Error))
			return false;
		if (V.Type != EIOValueType::Bool)
		{
			Error = TEXT("Gate requires Bool operands");
			return false;
		}
		Result = Mode == EIOGateMode::All ? Result && V.BoolValue : Result || V.BoolValue;
	}
	return true;
}
#if WITH_EDITOR
void AIOCompare::CheckForErrors()
{
	Super::CheckForErrors();
	bool Result = false;
	FString Error;
	if (!Evaluate(Result, Error))
		ReportMapError(this, Error);
}
void AIOBooleanGate::CheckForErrors()
{
	Super::CheckForErrors();
	bool Result = false;
	FString Error;
	if (!Evaluate(Result, Error))
		ReportMapError(this, Error);
}
#endif
void AIOBooleanGate::Input(FName, const FIOValue &)
{
	bool Result = false;
	FString Error;
	if (!Evaluate(Result, Error))
	{
		Report(Error, true);
		return;
	}
	Report(Result ? TEXT("Gate = true") : TEXT("Gate = false"));
	Send(Result ? TEXT("True") : TEXT("False"));
}
AIOCase::AIOCase()
{
	Typed(TEXT("Select"), EIOValueType::Name);
	IO->Outputs = {TEXT("Default")};
}
void AIOCase::RefreshPorts()
{
	IO->Outputs = {TEXT("Default")};
	for (FName N : Cases)
		if (!N.IsNone())
			IO->Outputs.AddUnique(FName(*(TEXT("Case.") + N.ToString())));
}
void AIOCase::OnConstruction(const FTransform &T)
{
	Super::OnConstruction(T);
	RefreshPorts();
}
void AIOCase::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	RefreshPorts();
}
void AIOCase::Input(FName, const FIOValue &V)
{
	Send(!V.NameValue.IsNone() && Cases.Contains(V.NameValue) ? FName(*(TEXT("Case.") + V.NameValue.ToString()))
															  : FName(TEXT("Default")));
}

AIOSignalTimer::AIOSignalTimer()
{
	IO->Inputs = {TEXT("Start"), TEXT("Restart"), TEXT("Stop")};
	IO->Outputs = {TEXT("Tick")};
}
void AIOSignalTimer::Input(FName Port, const FIOValue &)
{
	auto &T = GetWorldTimerManager();
	if (Port == TEXT("Stop"))
	{
		T.ClearTimer(Timer);
		return;
	}
	if (Port == TEXT("Start") && T.IsTimerActive(Timer))
		return;
	T.SetTimer(Timer, this, &AIOSignalTimer::Fire, FMath::Max(.001f, Interval), bRepeat);
}
void AIOSignalTimer::Fire()
{
	Send(TEXT("Tick"));
}
AIOSignalTimeline::AIOSignalTimeline()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	IO->Inputs = {TEXT("Play"), TEXT("Restart"), TEXT("Reverse"), TEXT("Stop")};
	Typed(TEXT("Seek"), EIOValueType::Float);
	IO->Outputs = {TEXT("Update"), TEXT("Finished")};
}
void AIOSignalTimeline::Sample()
{
	Value = Curve ? Curve->GetFloatValue(Position) : Position;
	Send(TEXT("Update"));
}
void AIOSignalTimeline::Input(FName Port, const FIOValue &V)
{
	if (Port == TEXT("Seek"))
	{
		Position = FMath::Clamp(V.FloatValue, 0.f, 1.f);
		Sample();
		return;
	}
	if (Port == TEXT("Restart"))
		Position = 0;
	Direction = Port == TEXT("Stop") ? 0 : Port == TEXT("Reverse") ? -1 : 1;
	SetActorTickEnabled(Direction != 0);
}
void AIOSignalTimeline::Tick(float Dt)
{
	Super::Tick(Dt);
	Position = FMath::Clamp(Position + Dt * Direction / FMath::Max(.001f, Duration), 0.f, 1.f);
	const bool Finished = Direction > 0 ? Position >= 1 : Position <= 0;
	if (Finished)
	{
		Direction = 0;
		SetActorTickEnabled(false);
	}
	Sample();
	if (Finished)
		Send(TEXT("Finished"));
}
AIOMover::AIOMover()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(true);
	IO->Inputs = {TEXT("Open"), TEXT("Close"), TEXT("Stop")};
	IO->Outputs = {TEXT("Opened"), TEXT("Closed")};
}
void AIOMover::Input(FName Port, const FIOValue &)
{
	if (Port == TEXT("Stop"))
	{
		Direction = 0;
		SetActorTickEnabled(false);
		return;
	}
	AActor *A = TargetActor.IsNull() ? this : TargetActor.Get();
	if (!IsValid(A) || A->GetWorld() != GetWorld() || !A->GetRootComponent() ||
		A->GetRootComponent()->Mobility != EComponentMobility::Movable)
	{
		Report(TEXT("Mover target missing or immovable"), true);
		return;
	}
	if (MovingActor.Get() != A)
	{
		MovingActor = A;
		Closed = A->GetActorLocation();
		Position = 0;
	}
	Direction = Port == TEXT("Open") ? 1 : -1;
	SetActorTickEnabled(true);
}
void AIOMover::Tick(float Dt)
{
	Super::Tick(Dt);
	auto *A = MovingActor.Get();
	if (!A)
	{
		SetActorTickEnabled(false);
		return;
	}
	Position = FMath::Clamp(Position + Dt * Direction / FMath::Max(.001f, Duration), 0.f, 1.f);
	A->SetActorLocation(Closed + Offset * Position);
	if ((Direction > 0 && Position >= 1) || (Direction < 0 && Position <= 0))
	{
		SetActorTickEnabled(false);
		Send(Direction > 0 ? TEXT("Opened") : TEXT("Closed"));
	}
}
AIOSpawner::AIOSpawner()
{
	IO->Inputs = {TEXT("Spawn")};
	IO->Outputs = {TEXT("Spawned"), TEXT("Failed")};
}
void AIOSpawner::Input(FName, const FIOValue &)
{
	LastSpawned = ActorClass ? GetWorld()->SpawnActor<AActor>(ActorClass, GetActorTransform()) : nullptr;
	Send(LastSpawned.IsValid() ? TEXT("Spawned") : TEXT("Failed"));
}
AIOGlobalEvent::AIOGlobalEvent()
{
	IO->Inputs = {TEXT("Broadcast")};
	IO->Outputs = {TEXT("OnEvent")};
}
void AIOGlobalEvent::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (auto *W = GetWorld()->GetSubsystem<UIOExtendedWorld>())
		W->OnGlobalEvent.AddUObject(this, &AIOGlobalEvent::Hear);
}
void AIOGlobalEvent::Hear(FName Name)
{
	if (!IsActorBeingDestroyed() && !Name.IsNone() && Name == EventName)
		Send(TEXT("OnEvent"));
}
void AIOGlobalEvent::Input(FName, const FIOValue &)
{
	if (!EventName.IsNone())
		GetWorld()->GetSubsystem<UIOExtendedWorld>()->OnGlobalEvent.Broadcast(EventName);
}
AIOAuto::AIOAuto()
{
	IO->Outputs = {TEXT("OnStart")};
}
void AIOAuto::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
		GetWorldTimerManager().SetTimerForNextTick(this, &AIOAuto::Fire);
}
void AIOAuto::Fire()
{
	Send(TEXT("OnStart"));
}
AIODataLayer::AIODataLayer()
{
	IO->Inputs = {TEXT("Activate"), TEXT("Load"), TEXT("Unload")};
	IO->Outputs = {TEXT("Requested"), TEXT("Failed")};
}
void AIODataLayer::Input(FName Port, const FIOValue &)
{
	auto *M = UDataLayerManager::GetDataLayerManager(this);
	auto State = Port == TEXT("Activate") ? EDataLayerRuntimeState::Activated
				 : Port == TEXT("Load")	  ? EDataLayerRuntimeState::Loaded
										  : EDataLayerRuntimeState::Unloaded;
	const bool OK = M && Layer && M->SetDataLayerRuntimeState(Layer, State);
	Send(OK ? TEXT("Requested") : TEXT("Failed"));
}
AIOLookTrigger::AIOLookTrigger()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = .1f;
	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("LookVolume"));
	Volume->SetupAttachment(GetRootComponent());
	Volume->InitBoxExtent(FVector(150));
	Volume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	IO->Inputs = {TEXT("Enable"), TEXT("Disable")};
	IO->Outputs = {TEXT("OnLook"), TEXT("OnLost")};
}
void AIOLookTrigger::Input(FName Port, const FIOValue &)
{
	SetActorTickEnabled(Port == TEXT("Enable"));
	if (!IsActorTickEnabled() && Looking)
	{
		Looking = false;
		Send(TEXT("OnLost"));
	}
}
void AIOLookTrigger::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!HasAuthority())
		return;
	bool Inside = false;
	const FVector Target = FocusActor.IsNull()	  ? GetActorLocation()
						   : FocusActor.IsValid() ? FocusActor->GetActorLocation()
												  : FVector::ZeroVector;
	if (FocusActor.IsNull() || FocusActor.IsValid())
		for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			auto *PC = It->Get();
			APawn *Pawn = PC ? PC->GetPawn() : nullptr;
			if (!Pawn)
				continue;
			const FVector P = Volume->GetComponentTransform().InverseTransformPosition(Pawn->GetActorLocation()).GetAbs();
			const FVector Ext = Volume->GetUnscaledBoxExtent();
			if (P.X > Ext.X || P.Y > Ext.Y || P.Z > Ext.Z)
				continue;
			FVector Eye;
			FRotator Rotation;
			PC->GetPlayerViewPoint(Eye, Rotation);
			if (FVector::DotProduct(Rotation.Vector(), (Target - Eye).GetSafeNormal()) >=
				FMath::Cos(FMath::DegreesToRadians(ConeHalfAngle)))
			{
				Inside = true;
				break;
			}
		}
	if (Inside != Looking)
	{
		Looking = Inside;
		Send(Inside ? TEXT("OnLook") : TEXT("OnLost"));
	}
}
AIOConsoleCommand::AIOConsoleCommand()
{
	IO->Inputs = {TEXT("Execute")};
	IO->Outputs = {TEXT("Executed"), TEXT("Failed")};
}
void AIOConsoleCommand::Input(FName, const FIOValue &)
{
	const bool OK = GEngine && !Command.IsEmpty() && GEngine->Exec(GetWorld(), *Command);
	Send(OK ? TEXT("Executed") : TEXT("Failed"));
}
