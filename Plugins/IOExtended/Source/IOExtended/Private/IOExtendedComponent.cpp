#include "IOExtendedComponent.h"
#include "IOExtendedWorld.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Serialization/CustomVersion.h"
#if WITH_EDITOR
#include "IOActorIcons.h"
#include "Components/BillboardComponent.h"
#include "Logging/MessageLog.h"
#include "Misc/UObjectToken.h"
#endif

namespace
{
const FGuid FormatVersion(0xa4b762ef, 0x8c4e44e7, 0xb8000a3f, 0x073897e1);
FCustomVersionRegistration RegisterFormat(FormatVersion, 1, TEXT("IOExtended"));
} // namespace

bool FIOExtendedConnection::Serialize(FArchive &Ar)
{
	Ar.UsingCustomVersion(FormatVersion);
	return false; // Use normal tagged-property serialization.
}

void FIOExtendedConnection::PostSerialize(const FArchive &Ar)
{
	if (Ar.IsLoading() && Ar.CustomVer(FormatVersion) < 1 && !DirectActor.IsNull())
	{
		Address = EIOAddress::DirectActor;
	}
}

UIOExtendedComponent::UIOExtendedComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIOExtendedComponent::RequestOwnedOutput(FName Output)
{
	if (!GetOwner() || !ClientRequestableOutputs.Contains(Output))
	{
#if WITH_EDITOR
		FIOExtendedTrace::Record(FIOExtendedTrace::Begin(GetWorld(),this,Output,0,0), EIOTraceStage::Skipped, TEXT("Output not allowed for client requests"));
#endif
		return;
	}
	if (GetWorld()->GetNetMode() != NM_Client)
		EmitOutput(Output);
	else if (GetIsReplicated() && GetOwner()->GetRemoteRole() == ROLE_Authority && GetOwner()->HasLocalNetOwner())
	{
#if WITH_EDITOR
		if (auto Request = FIOExtendedTrace::Begin(GetWorld(),this,Output,0,0))
		{
			FIOExtendedTrace::Record(Request,EIOTraceStage::RequestSent,TEXT("Owned endpoint / reliable server RPC"));
			ServerRequestTracedOutput(Output,Request->Origin);
			return;
		}
#endif
		ServerRequestOutput(Output);
	}
#if WITH_EDITOR
	else
		FIOExtendedTrace::Record(FIOExtendedTrace::Begin(GetWorld(),this,Output,0,0), EIOTraceStage::Skipped, TEXT("Request requires a locally owned replicated endpoint"));
#endif
}

void UIOExtendedComponent::ServerRequestOutput_Implementation(FName Output)
{
	if (ClientRequestableOutputs.Contains(Output))
		EmitOutput(Output);
}

#if WITH_EDITOR
void UIOExtendedComponent::ServerRequestTracedOutput_Implementation(FName Output, FGuid RequestOrigin)
{
	const auto Request = FIOExtendedTrace::Begin(GetWorld(),this,Output,0,0,RequestOrigin);
	FIOExtendedTrace::Record(Request,EIOTraceStage::ServerReceived,TEXT("Received on owning connection"));
	if (!ClientRequestableOutputs.Contains(Output) || !IsRegistered())
	{
		FIOExtendedTrace::Record(Request,EIOTraceStage::Skipped,TEXT("Output disallowed or endpoint unregistered"));
		return;
	}
	if (auto* Registry=GetWorld()->GetSubsystem<UIOExtendedWorld>())
		Registry->Emit(*this,Output,Request ? Request->Origin : FGuid());
}
#endif

void UIOExtendedComponent::NotifyRemoteInput_Implementation(FName Input, FIOValue Value)
{
	if (GetNetMode() == NM_Client)
		OnRemoteInput.Broadcast(Input, Value);
}

void UIOExtendedComponent::BeginPlay()
{
	Super::BeginPlay();
	if (auto *Registry = GetWorld()->GetSubsystem<UIOExtendedWorld>())
		Registry->Add(*this);
}

void UIOExtendedComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (auto *Registry = GetWorld() ? GetWorld()->GetSubsystem<UIOExtendedWorld>() : nullptr)
		Registry->EndEndpoint(*this, Reason);
	Super::EndPlay(Reason);
}

void UIOExtendedComponent::OnRegister()
{
	Super::OnRegister();
#if WITH_EDITOR
	EditorBillboard = IOActorIcons::CreateBillboard(*this);
#endif
	if (UIOExtendedWorld *Registry = GetWorld()->GetSubsystem<UIOExtendedWorld>())
	{
		Registry->Add(*this);
	}
}

void UIOExtendedComponent::OnUnregister()
{
#if WITH_EDITOR
	if (IsValid(EditorBillboard))
		EditorBillboard->DestroyComponent();
	EditorBillboard = nullptr;
#endif
	if (UWorld *World = GetWorld())
	{
		if (UIOExtendedWorld *Registry = World->GetSubsystem<UIOExtendedWorld>())
		{
			Registry->Remove(*this);
		}
	}
	++Registration;
	Super::OnUnregister();
}

bool UIOExtendedComponent::AssignPersistentId(FName NewId)
{
	if (!GetOwner() || GetOwner()->HasActorBegunPlay() || GetOwner()->IsActorBeginningPlay())
		return false;
	PersistentId = NewId;
	if (IsRegistered() && GetWorld())
		if (auto *Registry = GetWorld()->GetSubsystem<UIOExtendedWorld>())
			Registry->Add(*this);
	return true;
}

void UIOExtendedComponent::SetTargetName(FName NewName)
{
	TargetName = NewName;
	if (IsRegistered() && GetWorld())
	{
		if (UIOExtendedWorld *Registry = GetWorld()->GetSubsystem<UIOExtendedWorld>())
		{
			Registry->Add(*this);
		}
	}
}

bool UIOExtendedComponent::Supports(FName Input, EIOValueType Type) const
{
	return !Input.IsNone() && Inputs.Contains(Input) && InputTypes.FindRef(Input) == Type;
}

int32 UIOExtendedComponent::EmitOutput(FName Output)
{
	UIOExtendedWorld *Registry = GetWorld() ? GetWorld()->GetSubsystem<UIOExtendedWorld>() : nullptr;
	if (Registry && IsRegistered())
		return Registry->Emit(*this, Output);
#if WITH_EDITOR
	FIOExtendedTrace::Record(FIOExtendedTrace::Begin(GetWorld(),this,Output,0,0), EIOTraceStage::Skipped, TEXT("Source endpoint is not registered"));
#endif
	return 0;
}

#if WITH_EDITOR
void UIOExtendedComponent::CheckForErrors()
{
	Super::CheckForErrors();
	UIOExtendedWorld *Registry = GetWorld() ? GetWorld()->GetSubsystem<UIOExtendedWorld>() : nullptr;
	if (!Registry)
	{
		return;
	}
	FMessageLog Log(TEXT("MapCheck"));
	for (const FIOExtendedConnection &Row : Connections)
	{
		auto Report = [&](EMessageSeverity::Type Severity, const FString &Message, UObject *Related) {
			auto Entry = Log.Message(Severity);
			Entry->AddToken(FUObjectToken::Create(GetOwner()));
			Entry->AddToken(FTextToken::Create(FText::FromString(Message)));
			if (Related)
			{
				Entry->AddToken(FUObjectToken::Create(Related));
			}
		};
		if(Row.bUseVariable)
		{
			FIOValue Value; FString Error;
			if (!Row.Variable.Read(GetWorld(),Value,Error) || Value.Type!=Row.Parameter.Type)
				Report(EMessageSeverity::Error,Error.IsEmpty()?TEXT("Variable type does not match input"):Error,nullptr);
		}
		if (Row.Output.IsNone() || !Outputs.Contains(Row.Output))
		{
			Report(EMessageSeverity::Error, FString::Printf(TEXT("Unknown output '%s'."), *Row.Output.ToString()), nullptr);
		}
		TArray<UIOExtendedComponent *> Targets;
		Registry->FindTargets(Row, Targets);
		const auto Offline = Registry->FindOfflineTargets(&Row);
		for (const auto &E : Offline)
		{
			const auto *Port = E.Ports.Find(Row.Input);
			if (!Port || *Port != Row.Parameter.Type)
				Report(EMessageSeverity::Error,
					   FString::Printf(TEXT("Incompatible indexed input %s on %s"), *Row.Input.ToString(), *E.Key), nullptr);
		}
		if (Targets.IsEmpty() && Offline.IsEmpty())
		{
			Report(EMessageSeverity::Warning, FString::Printf(TEXT("%s: no loaded recipients."), *Row.Output.ToString()), nullptr);
		}
		for (auto *Target : Targets)
		{
			if (!Target->Supports(Row.Input, Row.Parameter.Type))
			{
				Report(EMessageSeverity::Error, FString::Printf(TEXT("Missing or incompatible input '%s'."), *Row.Input.ToString()),
					   Target->GetOwner());
			}
		}
	}
}
#endif
