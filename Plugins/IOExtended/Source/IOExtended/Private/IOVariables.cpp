#include "IOVariables.h"
#include "IOExtendedWorld.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#if WITH_EDITOR
#include "Logging/MessageLog.h"
#include "Misc/UObjectToken.h"
#endif

namespace
{
FName Port(const TCHAR *Operation, FName Name)
{
	return FName(*(FString(Operation) + TEXT(".") + Name.ToString()));
}
#if WITH_EDITOR
FString DisplayValue(const FIOValue &V)
{
	switch (V.Type)
	{
	case EIOValueType::Bool:
		return V.BoolValue ? TEXT("true") : TEXT("false");
	case EIOValueType::Integer:
		return FString::FromInt(V.IntValue);
	case EIOValueType::Float:
		return FString::Printf(TEXT("%.9g"), V.FloatValue);
	case EIOValueType::Name:
		return V.NameValue.ToString();
	default:
		return TEXT("None");
	}
}
#endif
template <class T> auto *FindNamed(T &List, FName Name)
{
	return List.FindByPredicate([Name](const auto &Entry) { return Entry.Name == Name; });
}
} // namespace
bool FIOVariableRef::Read(const UWorld *W, FIOValue &Out, FString &Error) const
{
	auto *C = Container.Get();
	if (!IsValid(C) || C->GetWorld() != W)
	{
		Error = TEXT("Variable container unavailable in this world");
		return false;
	}
	if (!C->GetVariable(Name, Out))
	{
		Error = TEXT("Unknown variable: ") + Name.ToString();
		return false;
	}
	return true;
}
AIOVariables::AIOVariables()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	IO->bSaveOwnerProperties = true;
}
void AIOVariables::BuildPorts()
{
	IO->Inputs.Reset();
	IO->Outputs.Reset();
	IO->InputTypes.Reset();
	for (const auto &D : Definitions)
	{
		if (D.Name.IsNone() || D.Value.Type == EIOValueType::None || IO->Inputs.Contains(Port(TEXT("Set"), D.Name)))
			continue;
		Typed(Port(TEXT("Set"), D.Name), D.Value.Type);
		if (D.Value.Type == EIOValueType::Bool)
			IO->Inputs.Add(Port(TEXT("Toggle"), D.Name));
		if (D.Value.Type == EIOValueType::Integer || D.Value.Type == EIOValueType::Float)
			Typed(Port(TEXT("Add"), D.Name), D.Value.Type);
		IO->Outputs.Add(Port(TEXT("Changed"), D.Name));
	}
}
void AIOVariables::OnConstruction(const FTransform &T)
{
	Super::OnConstruction(T);
	BuildPorts();
}
void AIOVariables::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	BuildPorts();
	Values.Reset();
	SavedValues.Reset();
	for (const auto &D : Definitions)
	{
		if (D.Name.IsNone() || D.Value.Type == EIOValueType::None || FindNamed(Values, D.Name))
			continue;
		Values.Add(D);
		if (D.bSave)
			SavedValues.Add(D);
	}
	IO->OnStateRestored.AddUniqueDynamic(this, &AIOVariables::RestoreValues);
}
void AIOVariables::RestoreValues()
{
	for (const auto &Saved : SavedValues)
		if (auto *V = FindNamed(Values, Saved.Name))
			if (const auto *Def = FindNamed(Definitions, Saved.Name); Def && Def->bSave && V->Value.Type == Saved.Value.Type)
				V->Value = Saved.Value;
	// An older slot can predate an opted-in definition. Keep tracking it for future saves.
	SavedValues.Reset();
	for (const auto &Definition : Definitions)
		if (Definition.bSave)
			if (const auto *Current = FindNamed(Values, Definition.Name))
				SavedValues.Add(*Current);
	ForceNetUpdate();
}
bool AIOVariables::GetVariable(FName Name, FIOValue &Value) const
{
	const FIONamedValue *Entry = GetWorld() && GetWorld()->IsGameWorld()
									 ? FindNamed(Values, Name)
									 : static_cast<const FIONamedValue *>(FindNamed(Definitions, Name));
	if (!Entry || Entry->Value.Type == EIOValueType::None)
		return false;
	Value = Entry->Value;
	return true;
}
void AIOVariables::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AIOVariables, Values);
}
void AIOVariables::Input(FName InputPort, const FIOValue &V)
{
	FString Op, Key;
	if (!InputPort.ToString().Split(TEXT("."), &Op, &Key))
		return;
	auto *Entry = FindNamed(Values, FName(*Key));
	if (!Entry)
		return;
	const FIOValue Old = Entry->Value;
	FIOValue Next = Old;
	if (Op == TEXT("Set") && V.Type == Old.Type)
		Next = V;
	else if (Op == TEXT("Toggle") && Old.Type == EIOValueType::Bool)
		Next.BoolValue = !Old.BoolValue;
	else if (Op == TEXT("Add") && Old.Type == V.Type && Old.Type == EIOValueType::Integer)
		Next.IntValue = static_cast<int32>(FMath::Clamp<int64>(int64(Old.IntValue) + V.IntValue, MIN_int32, MAX_int32));
	else if (Op == TEXT("Add") && Old.Type == V.Type && Old.Type == EIOValueType::Float)
		Next.FloatValue += V.FloatValue;
	else
		return;
	if ((Next.Type == EIOValueType::Bool && Next.BoolValue == Old.BoolValue) ||
		(Next.Type == EIOValueType::Integer && Next.IntValue == Old.IntValue) ||
		(Next.Type == EIOValueType::Float && (!FMath::IsFinite(Next.FloatValue) || Next.FloatValue == Old.FloatValue)) ||
		(Next.Type == EIOValueType::Name && Next.NameValue == Old.NameValue))
		return;
	Entry->Value = Next;
	if (auto *Saved = FindNamed(SavedValues, Entry->Name))
		Saved->Value = Next;
	ForceNetUpdate();
#if WITH_EDITOR
	GetWorld()->GetSubsystem<UIOExtendedWorld>()->TraceLogic(
		*IO, EIOTraceStage::StateChanged, FString::Printf(TEXT("%s: %s → %s"), *Key, *DisplayValue(Old), *DisplayValue(Next)));
#endif
	Send(Port(TEXT("Changed"), Entry->Name));
}
#if WITH_EDITOR
void AIOVariables::CheckForErrors()
{
	Super::CheckForErrors();
	TSet<FName> Names;
	for (const auto &D : Definitions)
	{
		if (D.Name.IsNone() || Names.Contains(D.Name) || D.Value.Type == EIOValueType::None)
			FMessageLog(TEXT("MapCheck"))
				.Error()
				->AddToken(FUObjectToken::Create(this))
				->AddToken(FTextToken::Create(
					FText::FromString(TEXT("Variable name or type missing, or name duplicated: ") + D.Name.ToString())));
		Names.Add(D.Name);
	}
}
#endif
