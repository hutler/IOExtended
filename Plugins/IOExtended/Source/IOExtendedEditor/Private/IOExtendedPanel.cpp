#include "IOExtendedPanel.h"
#include "IOActorHelp.h"
#include "IOActorIcons.h"
#include "IOExtendedWorld.h"
#include "IOVariables.h"
#include "IOPartitionIndexBuilder.h"
#include "Editor.h"
#include "Framework/Docking/TabManager.h"
#include "Engine/Selection.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformApplicationMisc.h"
#include "HAL/PlatformApplicationMisc.h"
#include "ScopedTransaction.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

FIOFocusedRow SIOExtendedPanel::Focus;

namespace
{
FText Text(const FString &S)
{
	return FText::FromString(S);
}

TSharedRef<SWidget> Label(const FString &S)
{
	return SNew(STextBlock).Text(Text(S)).AutoWrapText(true);
}

TSharedRef<SWidget> Button(const FString &S, TFunction<void()> Action)
{
	return SNew(SButton).Text(Text(S)).OnClicked_Lambda([Action] {
		Action();
		return FReply::Handled();
	});
}

struct FChoice
{
	FString Label;
	TFunction<void()> Pick;
};

TSharedRef<SWidget> Picker(const FString &Current, TFunction<TArray<FChoice>()> Choices)
{
	return SNew(SComboButton).ButtonContent()[Label(Current)].OnGetMenuContent_Lambda([Choices] {
		auto Options = Choices();
		Options.Sort([](const FChoice &A, const FChoice &B) { return A.Label < B.Label; });
		auto Filter = MakeShared<FString>();
		auto Items = SNew(SVerticalBox);
		for (auto &Item : Options)
		{
			Items->AddSlot().AutoHeight()[SNew(SButton)
			                                  .Text(Text(Item.Label))
			                                  .Visibility_Lambda([Name = Item.Label, Filter] {
				                                  return Name.Contains(*Filter) ? EVisibility::Visible : EVisibility::Collapsed;
			                                  })
			                                  .OnClicked_Lambda([Pick = Item.Pick] {
				                                  FSlateApplication::Get().DismissAllMenus();
				                                  Pick();
				                                  return FReply::Handled();
			                                  })];
		}
		if (Options.IsEmpty())
		{
			Items->AddSlot().AutoHeight()[Label(TEXT("No compatible ports"))];
		}
		return SNew(SBox).MinDesiredWidth(220).MaxDesiredHeight(
		    350)[SNew(SVerticalBox) +
		         SVerticalBox::Slot()
		             .AutoHeight()[SNew(SSearchBox).OnTextChanged_Lambda([Filter](const FText &S) { *Filter = S.ToString(); })] +
		         SVerticalBox::Slot().FillHeight(1)[SNew(SScrollBox) + SScrollBox::Slot()[Items]]];
	});
}

TArray<UIOExtendedComponent *> Loaded(UWorld *World)
{
	TArray<UIOExtendedComponent *> Result;
	for (TActorIterator<AActor> Actor(World); Actor; ++Actor)
	{
		for (auto *C : TInlineComponentArray<UIOExtendedComponent *>(*Actor))
		{
			if (C->IsRegistered())
			{
				Result.Add(C);
			}
		}
	}
	return Result;
}

template <class T> TSharedRef<SWidget> Number(T Value, TFunction<void(T)> Set)
{
	return SNew(SBox).MinDesiredWidth(
	    65)[SNew(SNumericEntryBox<T>).Value(Value).OnValueCommitted_Lambda([Set](T V, ETextCommit::Type) { Set(V); })];
}

const FString ClipboardPrefix = TEXT("IOExtended.Row.1 ");
} // namespace

void SIOExtendedPanel::Construct(const FArguments &)
{
	ChildSlot[SNew(SBorder).Padding(8)[SAssignNew(Body, SVerticalBox)]];
	GEditor->RegisterForUndo(this);
	GEngine->OnLevelActorAdded().AddSP(this, &SIOExtendedPanel::ActorChanged);
	GEngine->OnLevelActorDeleted().AddSP(this, &SIOExtendedPanel::ActorChanged);
	GEngine->OnLevelActorListChanged().AddSP(this, &SIOExtendedPanel::Changed);
	GEditor->OnBlueprintCompiled().AddSP(this, &SIOExtendedPanel::Changed);
	FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &SIOExtendedPanel::PropertyChanged);
	RegisterActiveTimer(0.15f, FWidgetActiveTimerDelegate::CreateLambda([this](double, float) {
		                    auto *A = GEditor->GetSelectedActors()->GetTop<AActor>();
		                    auto *C = GEditor->GetSelectedComponents()->GetTop<UIOExtendedComponent>();
		                    if (!C && A)
		                    {
			                    C = Source.IsValid() && Source->GetOwner() == A ? Source.Get()
			                                                                    : A->FindComponentByClass<UIOExtendedComponent>();
		                    }
		                    if (C != Source.Get())
		                    {
			                    Source = C;
			                    Focus = {C, C && !C->Connections.IsEmpty() ? 0 : INDEX_NONE};
			                    bRefresh = true;
		                    }
		                    if (bRefresh)
		                    {
			                    Refresh();
		                    }
		                    return EActiveTimerReturnType::Continue;
	                    }));
}

SIOExtendedPanel::~SIOExtendedPanel()
{
	if (GEditor)
	{
		GEditor->UnregisterForUndo(this);
	}
	Focus = {};
}

void SIOExtendedPanel::Edit(const TCHAR *What, TFunctionRef<void(UIOExtendedComponent &)> Change)
{
	if (!Source.IsValid() || GEditor->PlayWorld)
	{
		return;
	}
	FScopedTransaction Transaction(Text(What));
	Source->SetFlags(RF_Transactional);
	Source->Modify();
	Source->PreEditChange(nullptr);
	Change(*Source.Get());
	FPropertyChangedEvent Event(
	    UIOExtendedComponent::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UIOExtendedComponent, Connections)));
	Source->PostEditChangeProperty(Event);
	bRefresh = true;
	GEditor->RedrawLevelEditingViewports();
}

void SIOExtendedPanel::EditRow(const TCHAR *What, TFunctionRef<void(FIOExtendedConnection &)> Change)
{
	if (Source.IsValid() && Source->Connections.IsValidIndex(Focus.Index))
	{
		Edit(What, [&](UIOExtendedComponent &C) { Change(C.Connections[Focus.Index]); });
	}
}

void SIOExtendedPanel::Copy()
{
	if (!Source.IsValid() || !Source->Connections.IsValidIndex(Focus.Index))
	{
		return;
	}
	FString Result;
	FIOExtendedConnection::StaticStruct()->ExportText(Result, &Source->Connections[Focus.Index], nullptr, Source.Get(), PPF_None,
	                                                  nullptr);
	FPlatformApplicationMisc::ClipboardCopy(*(ClipboardPrefix + Result));
}

void SIOExtendedPanel::Paste()
{
	FString Data;
	FPlatformApplicationMisc::ClipboardPaste(Data);
	if (!Data.RemoveFromStart(ClipboardPrefix))
	{
		return;
	}
	FIOExtendedConnection Row;
	if (FIOExtendedConnection::StaticStruct()->ImportText(*Data, &Row, Source.Get(), PPF_None, GWarn, TEXT("IOExtendedRow")))
	{
		Edit(TEXT("Paste I/O connection"), [&](UIOExtendedComponent &C) { Focus.Index = C.Connections.Add(Row); });
	}
}

void SIOExtendedPanel::Duplicate()
{
	if (!Source.IsValid() || !Source->Connections.IsValidIndex(Focus.Index))
	{
		return;
	}
	Edit(TEXT("Duplicate I/O connection"), [this](auto &Owner) {
		const auto Row = Owner.Connections[Focus.Index];
		Focus.Index = Owner.Connections.Insert(Row, Focus.Index + 1);
	});
}

void SIOExtendedPanel::SelectSource(UIOExtendedComponent *C, int32 Index)
{
	if (!IsValid(C))
	{
		return;
	}
	GEditor->SelectNone(false, true);
	GEditor->SelectActor(C->GetOwner(), true, true);
	Source = C;
	Focus = {C, Index};
	bInputs = false;
	bRefresh = true;
	GEditor->RedrawLevelEditingViewports();
}

void SIOExtendedPanel::Refresh()
{
	bRefresh = false;
	Body->ClearChildren();
	Body->AddSlot().AutoHeight().HAlign(HAlign_Left)[Button(TEXT("Trace"), []{ FGlobalTabmanager::Get()->TryInvokeTab(FTabId(TEXT("IOExtendedTrace"))); })];
	if (auto* W=GEditor->GetEditorWorldContext().World(); W && W->GetWorldPartition())
		Body->AddSlot().AutoHeight().Padding(2)[Button(TEXT("Rebuild partition index"),[this,W]{ UIOPartitionIndexBuilder::RebuildPartitionIndex(W); Changed(); })];
	if (!Source.IsValid())
	{
		Body->AddSlot().AutoHeight()[Label(TEXT("Select a level actor with an IOExtended component."))];
		return;
	}
	auto &C = *Source.Get();
	if (!C.Connections.IsValidIndex(Focus.Index))
	{
		Focus.Index = INDEX_NONE;
	}
	auto ActorHeader = SNew(SHorizontalBox);
	ActorHeader->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label(C.GetOwner()->GetActorLabel() + TEXT("  /  ") + C.GetName())];
	if (const UClass* Class = IOActorIcons::BuiltInClass(C.GetOwner()->GetClass()))
	{
		ActorHeader->AddSlot().AutoWidth().Padding(8.f, 0.f)[SNew(SComboButton)
			.ButtonContent()[Label(TEXT("Actor help"))]
			.OnGetMenuContent_Lambda([Class] { return IOActorHelp::MakeMenu(*Class); })];
	}
	Body->AddSlot().AutoHeight().Padding(2)[ActorHeader];
	Body->AddSlot().AutoHeight().Padding(2)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Outputs"), [this] {
		bInputs = false;
		Changed();
	})] + SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Inputs"), [this] {
		bInputs = true;
		Changed();
	})]];
	if (bInputs)
	{
		ShowInputs(C);
	}
	else
	{
		ShowOutputs(C);
	}
}

void SIOExtendedPanel::ShowOutputs(UIOExtendedComponent &C)
{
	auto Tools = SNew(SHorizontalBox);
	Tools->AddSlot().AutoWidth()[Button(TEXT("+ Add"), [this] {
		Edit(TEXT("Add I/O connection"), [this](auto &Owner) { Focus.Index = Owner.Connections.AddDefaulted(); });
	})];
	Tools->AddSlot().AutoWidth()[Button(TEXT("Paste"), [this] { Paste(); })];
	if (C.Connections.IsValidIndex(Focus.Index))
	{
		Tools->AddSlot().AutoWidth()[Button(TEXT("Copy"), [this] { Copy(); })];
		Tools->AddSlot().AutoWidth()[Button(TEXT("Duplicate"), [this] { Duplicate(); })];
		Tools->AddSlot().AutoWidth()[Button(TEXT("Delete"), [this] {
			Edit(TEXT("Delete I/O connection"), [this](auto &Owner) {
				Owner.Connections.RemoveAt(Focus.Index);
				Focus.Index = INDEX_NONE;
			});
		})];
	}
	Body->AddSlot().AutoHeight().Padding(2)[Tools];
	auto Rows = SNew(SScrollBox);
	Body->AddSlot().FillHeight(1)[Rows];
	auto *Registry = C.GetWorld()->GetSubsystem<UIOExtendedWorld>();
	for (int32 I = 0; Registry && I < C.Connections.Num(); ++I)
	{
		const auto &Row = C.Connections[I];
		TArray<UIOExtendedComponent *> Targets;
		Registry->FindTargets(Row, Targets);
		TArray<FString> Invalid;
		for (auto *T : Targets)
		{
			if (!T->Supports(Row.Input, Row.Parameter.Type))
			{
				Invalid.Add(T->GetOwner()->GetActorLabel());
			}
		}
		if(Row.bUseVariable)
		{
			FIOValue V; FString Error;
			if(!Row.Variable.Read(C.GetWorld(),V,Error) || V.Type!=Row.Parameter.Type)
				Rows->AddSlot()[Label(Error.IsEmpty()?TEXT("Variable type does not match input"):Error)];
		}
		const auto Offline=Registry->FindOfflineTargets(&Row);
		const int32 LoadedCompatible=Targets.Num()-Invalid.Num();
		for (const auto& Entry : Offline)
		{
			const auto* Port=Entry.Ports.Find(Row.Input);
			if (!Port || *Port!=Row.Parameter.Type) Invalid.Add(Entry.Key);
		}
		const FString Address = Row.Address == EIOAddress::NamedGroup
		                            ? Row.TargetName.ToString()
		                            : (Row.DirectActor.IsValid() ? Row.DirectActor->GetActorLabel() : (Row.DirectActor.IsNull() ? FString(TEXT("None")) : Row.DirectActor.ToSoftObjectPath().GetSubPathString()));
		FString Line = FString::Printf(TEXT("%s   →   %s   →   %s     [%d / %d loaded]"), *Row.Output.ToString(), *Address,
		                                     *Row.Input.ToString(), LoadedCompatible, Targets.Num());
		if (Offline.Num()) Line += FString::Printf(TEXT("  [%d indexed offline]"),Offline.Num());
		Rows->AddSlot().Padding(2)[Button(Line, [this, I] {
			Focus.Index = I;
			Changed();
			GEditor->RedrawLevelEditingViewports();
		})];
		if (!C.Outputs.Contains(Row.Output) || Row.Output.IsNone())
		{
			Rows->AddSlot().Padding(5, 1)[Label(TEXT("Missing source output: ") + Row.Output.ToString())];
		}
		if (Targets.IsEmpty() && Offline.IsEmpty())
		{
			Rows->AddSlot().Padding(5, 1)[Label(TEXT("No loaded recipients"))];
		}
		if (!Invalid.IsEmpty())
		{
			Rows->AddSlot().Padding(5, 1)[Label(TEXT("Incompatible: ") + FString::Join(Invalid, TEXT(", ")))];
		}
		if (Focus.Index == I)
		{
			Rows->AddSlot().Padding(8, 3, 8, 12)[RowEditor(C, I)];
		}
	}
}

TSharedRef<SWidget> SIOExtendedPanel::RowEditor(UIOExtendedComponent &C, int32 Index)
{
	const auto Row = C.Connections[Index];
	auto Fields = SNew(SVerticalBox);
	auto Field = [&](const FString &Name, TSharedRef<SWidget> Control) {
		Fields->AddSlot().AutoHeight().Padding(
		    1)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(100)[Label(Name)]] +
		       SHorizontalBox::Slot().FillWidth(1)[Control]];
	};
	Field(TEXT("Output"), Picker(Row.Output.ToString(), [this] {
		      TArray<FChoice> Items;
		      if (Source.IsValid())
		      {
			      for (FName Name : Source->Outputs)
			      {
				      Items.Add({Name.ToString(), [this, Name] {
					                 EditRow(TEXT("Set output"), [&](auto &R) { R.Output = Name; });
				                 }});
			      }
		      }
		      return Items;
	      }));
	Field(TEXT("Address"), Picker(Row.Address == EIOAddress::NamedGroup ? TEXT("Named group") : TEXT("Direct actor"), [this] {
		      TArray<FChoice> Items;
		      for (auto Mode : {EIOAddress::NamedGroup, EIOAddress::DirectActor})
		      {
			      Items.Add({Mode == EIOAddress::NamedGroup ? TEXT("Named group") : TEXT("Direct actor"), [this, Mode] {
				                 EditRow(TEXT("Set address mode"), [&](auto &R) { R.Address = Mode; });
			                 }});
		      }
		      return Items;
	      }));
	Field(TEXT("Target"),
	      Picker(Row.Address == EIOAddress::NamedGroup
	                 ? Row.TargetName.ToString()
	                 : (Row.DirectActor.IsValid() ? Row.DirectActor->GetActorLabel() : (Row.DirectActor.IsNull() ? FString(TEXT("None")) : Row.DirectActor.ToSoftObjectPath().GetSubPathString())),
	             [this, Mode = Row.Address] {
		             TArray<FChoice> Items;
		             if (!Source.IsValid())
		             {
			             return Items;
		             }
		             TMap<FName, int32> Groups;
		             TSet<AActor *> Actors;
		             for (auto *T : Loaded(Source->GetWorld()))
		             {
			             if (T->Inputs.IsEmpty())
			             {
				             continue;
			             }
			             if (Mode == EIOAddress::NamedGroup)
			             {
				             if (!T->TargetName.IsNone())
				             {
					             ++Groups.FindOrAdd(T->TargetName);
				             }
			             }
			             else
			             {
				             Actors.Add(T->GetOwner());
			             }
		             }
		             TSet<FSoftObjectPath> OfferedPaths;
		             for (const auto& Entry : Source->GetWorld()->GetSubsystem<UIOExtendedWorld>()->FindOfflineTargets())
		             {
			             if (Entry.Ports.IsEmpty()) continue;
			             if (Mode==EIOAddress::NamedGroup)
			             {
				             if (!Entry.Group.IsNone()) ++Groups.FindOrAdd(Entry.Group);
			             }
			             else if (!OfferedPaths.Contains(Entry.ActorPath))
			             {
				             OfferedPaths.Add(Entry.ActorPath);
				             Items.Add({Entry.ActorPath.GetSubPathString()+TEXT(" (offline)"),[this,Path=Entry.ActorPath] {
					             EditRow(TEXT("Set indexed target"),[&](auto& R){ R.DirectActor=TSoftObjectPtr<AActor>(Path); });
				             }});
			             }
		             }
		             for (auto Pair : Groups)
		             {
			             Items.Add({FString::Printf(TEXT("%s  (%d)"), *Pair.Key.ToString(), Pair.Value), [this, Name = Pair.Key] {
				                        EditRow(TEXT("Set target group"), [&](auto &R) { R.TargetName = Name; });
			                        }});
		             }
		             for (auto *A : Actors)
		             {
			             Items.Add({A->GetActorLabel(), [this, Actor = TWeakObjectPtr<AActor>(A)] {
				                        EditRow(TEXT("Set direct target"), [&](auto &R) { R.DirectActor = Actor.Get(); });
			                        }});
		             }
		             return Items;
	             }));
	Field(TEXT("Input"), Picker(Row.Input.ToString(), [this, Row] {
		      TArray<FChoice> Items;
		      if (!Source.IsValid())
		      {
			      return Items;
		      }
		      TArray<UIOExtendedComponent *> Targets;
		      Source->GetWorld()->GetSubsystem<UIOExtendedWorld>()->FindTargets(Row, Targets);
		      const auto Offline=Source->GetWorld()->GetSubsystem<UIOExtendedWorld>()->FindOfflineTargets(&Row);
		      TMap<FName,EIOValueType> Candidates;
		      if (!Targets.IsEmpty())
			      for (auto Name : Targets[0]->Inputs) Candidates.Add(Name,Targets[0]->InputTypes.FindRef(Name));
		      else if (!Offline.IsEmpty()) Candidates=Offline[0].Ports;
		      for (const auto& Candidate : Candidates)
		      {
			      const FName Name=Candidate.Key;
			      const auto Type=Candidate.Value;
			      if (Name.IsNone() || Targets.ContainsByPredicate([&](auto *T) { return !T->Supports(Name, Type); }) ||
			          Offline.ContainsByPredicate([&](const auto& E){ const auto* Port=E.Ports.Find(Name); return !Port || *Port!=Type; }))
			      {
				      continue;
			      }
			      Items.Add({Name.ToString(), [this, Name, Type] {
				                 EditRow(TEXT("Set input"), [&](auto &R) {
					                 R.Input = Name;
					                 R.Parameter.Type = Type;
					if(Type==EIOValueType::None) R.bUseVariable=false;
				                 });
			                 }});
		      }
		      return Items;
	      }));
	if (Row.Parameter.Type != EIOValueType::None)
	{
		Field(TEXT("Value source"),Picker(Row.bUseVariable?TEXT("Variable"):TEXT("Literal"),[this]{
			return TArray<FChoice>{{TEXT("Literal"),[this]{EditRow(TEXT("Use literal"),[](auto& R){R.bUseVariable=false;});}},
				{TEXT("Variable"),[this]{EditRow(TEXT("Read variable"),[](auto& R){R.bUseVariable=true;});}}};
		}));
	}
	if(Row.bUseVariable)
	{
		Field(TEXT("Variable"),Picker(Row.Variable.Container.IsValid()?Row.Variable.Container->GetActorLabel()+TEXT(".")+Row.Variable.Name.ToString():TEXT("Select variable"),[this,Row]{
			TArray<FChoice> Choices;
			if(Source.IsValid()) for(TActorIterator<AIOVariables> It(Source->GetWorld());It;++It)
				for(const auto& Def:It->Definitions) if(Def.Value.Type==Row.Parameter.Type && !Def.Name.IsNone())
					Choices.Add({It->GetActorLabel()+TEXT(".")+Def.Name.ToString(),[this,Container=TSoftObjectPtr<AIOVariables>(*It),Name=Def.Name]{
						EditRow(TEXT("Select variable"),[&](auto& R){R.Variable.Container=Container;R.Variable.Name=Name;});
					}});
			return Choices;
		}));
	}
	else switch (Row.Parameter.Type)
	{
	case EIOValueType::Bool:
		Field(TEXT("Bool"), SNew(SCheckBox)
		                        .IsChecked(Row.Parameter.BoolValue ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
		                        .OnCheckStateChanged_Lambda([this](ECheckBoxState S) {
			                        EditRow(TEXT("Set bool"), [&](auto &R) { R.Parameter.BoolValue = S == ECheckBoxState::Checked; });
		                        }));
		break;
	case EIOValueType::Integer:
		Field(TEXT("Integer"), Number<int32>(Row.Parameter.IntValue, [this](int32 V) {
			      EditRow(TEXT("Set integer"), [&](auto &R) { R.Parameter.IntValue = V; });
		      }));
		break;
	case EIOValueType::Float:
		Field(TEXT("Float"), Number<float>(Row.Parameter.FloatValue, [this](float V) {
			      EditRow(TEXT("Set float"), [&](auto &R) { R.Parameter.FloatValue = V; });
		      }));
		break;
	case EIOValueType::Name:
		Field(TEXT("Name"), SNew(SEditableTextBox)
		                        .Text(Text(Row.Parameter.NameValue.ToString()))
		                        .OnTextCommitted_Lambda([this](const FText &V, ETextCommit::Type) {
			                        EditRow(TEXT("Set name"), [&](auto &R) { R.Parameter.NameValue = FName(*V.ToString()); });
		                        }));
		break;
	default:
		break;
	}
	Field(TEXT("Delay (s)"),
	      Number<float>(Row.Delay, [this](float V) { EditRow(TEXT("Set delay"), [&](auto &R) { R.Delay = FMath::Max(0.f, V); }); }));
	Field(TEXT("Limit (0 = ∞)"), Number<int32>(Row.MaxFires, [this](int32 V) {
		      EditRow(TEXT("Set limit"), [&](auto &R) { R.MaxFires = FMath::Max(0, V); });
	      }));
	return Fields;
}

void SIOExtendedPanel::ShowInputs(UIOExtendedComponent &C)
{
	auto Items = SNew(SScrollBox);
	Body->AddSlot().AutoHeight().Padding(2)[Label(TEXT("Incoming connections from loaded actors"))];
	Body->AddSlot().FillHeight(1)[Items];
	int32 Count = 0;
	for (auto *From : Loaded(C.GetWorld()))
	{
		for (int32 I = 0; I < From->Connections.Num(); ++I)
		{
			const auto &R = From->Connections[I];
			const bool bMatch = R.Address == EIOAddress::DirectActor ? R.DirectActor.Get() == C.GetOwner()
			                                                         : !C.TargetName.IsNone() && R.TargetName == C.TargetName;
			if (!bMatch)
			{
				continue;
			}
			++Count;
			const FString Line =
			    From->GetOwner()->GetActorLabel() + TEXT("  /  ") + R.Output.ToString() + TEXT("  →  ") + R.Input.ToString();
			Items->AddSlot().Padding(
			    2)[Button(Line, [this, Weak = TWeakObjectPtr<UIOExtendedComponent>(From), I] { SelectSource(Weak.Get(), I); })];
		}
	}
	if (!Count)
	{
		Items->AddSlot()[Label(TEXT("No incoming connections in loaded levels."))];
	}
}
