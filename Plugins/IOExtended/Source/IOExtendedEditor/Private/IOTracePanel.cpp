#include "IOTracePanel.h"
#include "IOExtendedPanel.h"
#include "IOExtendedWorld.h"
#include "Components/LineBatchComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Framework/Docking/TabManager.h"
#include "SceneManagement.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
FText Txt(const FString &S)
{
	return FText::FromString(S);
}

FString Port(const FString &Who, FName Name)
{
	return Name.IsNone() ? Who : Who + TEXT(".") + Name.ToString();
}

FString Argument(const FIOValue &V)
{
	switch (V.Type)
	{
	case EIOValueType::Bool:
		return V.BoolValue ? TEXT("(true)") : TEXT("(false)");
	case EIOValueType::Integer:
		return FString::Printf(TEXT("(%d)"), V.IntValue);
	case EIOValueType::Float:
		return FString::Printf(TEXT("(%g)"), V.FloatValue);
	case EIOValueType::Name:
		return TEXT("(") + V.NameValue.ToString() + TEXT(")");
	default:
		return {};
	}
}

const TCHAR *Stage(EIOTraceStage S)
{
	switch (S)
	{
	case EIOTraceStage::RequestSent: return TEXT("Request sent");
	case EIOTraceStage::ServerReceived: return TEXT("Server received");
	case EIOTraceStage::Saved: return TEXT("Saved");
	case EIOTraceStage::StateChanged: return TEXT("Changed");
	case EIOTraceStage::Evaluated: return TEXT("Evaluated");
	case EIOTraceStage::CellReady: return TEXT("Cell ready");
	case EIOTraceStage::Output:
		return TEXT("Output");
	case EIOTraceStage::Scheduled:
		return TEXT("Scheduled");
	case EIOTraceStage::Waiting:
		return TEXT("Waiting");
	case EIOTraceStage::Delivered:
		return TEXT("Delivered");
	case EIOTraceStage::Skipped:
		return TEXT("Skipped");
	case EIOTraceStage::Restored:
		return TEXT("Restored");
	}
	return TEXT("");
}

FLinearColor Tint(EIOTraceStage S)
{
	switch (S)
	{
	case EIOTraceStage::Skipped:
		return FLinearColor(1.f, .39f, .29f);
	case EIOTraceStage::Waiting:
	case EIOTraceStage::Scheduled:
		return FLinearColor(1.f, .73f, .27f);
	case EIOTraceStage::Delivered:
		return FLinearColor(.29f, .92f, .72f);
	default:
		return FLinearColor(.62f, .78f, .98f);
	}
}

FString Describe(const FIOTraceEvent &E)
{
	const auto &R = *E.Route;
	FString S = Port(R.Source, R.Output);
	if (!R.Input.IsNone())
		S += TEXT("  →  ") + Port(R.Address, R.Input) + Argument(R.Value);
	return S;
}
} // namespace

void SIOTracePanel::Construct(const FArguments &)
{
	auto Tools = SNew(SHorizontalBox);
	Tools->AddSlot().FillWidth(1).Padding(
		0, 0, 6,
		0)[SNew(SSearchBox).HintText(Txt(TEXT("Filter by actor, port, chain or reason"))).OnTextChanged_Lambda([this](const FText &S) {
		Filter = S.ToString();
		Rebuild();
	})];
	Tools->AddSlot().AutoWidth()
		[SNew(SButton).Text_Lambda([this] { return Txt(Frozen ? TEXT("Resume") : TEXT("Freeze")); }).OnClicked_Lambda([this] {
			Frozen = !Frozen;
			UpdateHistory();
			return FReply::Handled();
		})];
	Tools->AddSlot().AutoWidth().Padding(
		4, 0)[SNew(SButton)
				  .Text(Txt(TEXT("Open connection")))
				  .IsEnabled_Lambda([this] { return FindSource() != nullptr; })
				  .OnClicked_Lambda([this] {
					  if (auto *C = FindSource())
						  if (auto Tab = FGlobalTabmanager::Get()->TryInvokeTab(FTabId(TEXT("IOExtended"))))
							  StaticCastSharedRef<SIOExtendedPanel>(Tab->GetContent())->SelectSource(C, Selected->First.Route->Row);
					  return FReply::Handled();
				  })];
	auto Header = SNew(SHorizontalBox);
	auto Heading = [&](float Width, const TCHAR *Name) {
		Header->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(
			Width)[SNew(STextBlock).Text(Txt(Name)).ColorAndOpacity(FLinearColor(.62f, .72f, .75f))]];
	};
	Heading(65, TEXT("Session"));
	Heading(114, TEXT("World"));
	Heading(44, TEXT("Chain"));
	Heading(105, TEXT("State"));
	Header->AddSlot().FillWidth(1)[SNew(STextBlock).Text(Txt(TEXT("Connection")))];
	ChildSlot[SNew(SBorder).Padding(
		10)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[Tools] +
			SVerticalBox::Slot().AutoHeight().Padding(2, 0, 0, 8)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] {
				if (Snapshot.IsEmpty())
					return Txt(TEXT("Waiting for signals. Start PIE and activate an I/O actor."));
				if (Lines.IsEmpty())
					return Txt(TEXT("No matching events. Change the filter to see more of the recorded history."));
				return Txt(FString::Printf(TEXT("%s   /   %d recent events   /   highlighted chain #%llu"),
										   Frozen				? TEXT("Frozen")
										   : GEditor->PlayWorld ? TEXT("Recording")
																: TEXT("Last PIE session"),
										   Snapshot.Num(), Chain));
			})] +
			SVerticalBox::Slot().AutoHeight().Padding(5, 2)[Header] +
			SVerticalBox::Slot().FillHeight(1)[SAssignNew(List, SListView<FItem>)
												   .ListItemsSource(&Lines)
												   .SelectionMode(ESelectionMode::Single)
												   .OnGenerateRow(this, &SIOTracePanel::MakeRow)
												   .OnSelectionChanged(this, &SIOTracePanel::Select)] +
			SVerticalBox::Slot().AutoHeight().Padding(2, 6)[SNew(SBox).MaxDesiredHeight(
				86)[SNew(SScrollBox) + SScrollBox::Slot()[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] {
						if (!Selected)
							return Txt(TEXT("Select a delivery to inspect its recipients and highlight its chain."));
						const auto &E = Selected->First;
						FString S = E.Route->WorldLabel + TEXT("   /   ") + Describe(E);
						if (E.Receipt.IsValid()) S += TEXT("   /   Delivery ") + E.Receipt.ToString(EGuidFormats::Digits).Left(8);
						if (!Selected->Targets.IsEmpty())
							S += TEXT("\n") + FString::Join(Selected->Targets, TEXT(", "));
						return Txt(S);
					})]]]]];
	BatchId = GetTypeHash(FGuid::NewGuid()) | 1u;
	UpdateHistory();
	RegisterActiveTimer(.12f, FWidgetActiveTimerDelegate::CreateLambda([this](double, float) {
							UpdateHistory();
							UpdateHighlight();
							return EActiveTimerReturnType::Continue;
						}));
}

SIOTracePanel::~SIOTracePanel()
{
	if (HighlightBatch.IsValid())
		HighlightBatch->ClearBatch(BatchId);
}

void SIOTracePanel::UpdateHistory()
{
	if (Frozen || Seen == FIOExtendedTrace::Revision())
		return;
	Seen = FIOExtendedTrace::Revision();
	Snapshot = FIOExtendedTrace::Events();
	Rebuild();
}

void SIOTracePanel::Rebuild()
{
	FItem Previous = Selected;
	FItem Match;
	Lines.Reset();
	for (const auto &E : Snapshot)
	{
		const auto &R = *E.Route;
		if (!Filter.IsEmpty())
		{
			const FString Search = FString::Printf(TEXT("#%llu %s %s %s %s %s"), R.Chain, *Describe(E), *E.Target, *E.Detail,
												   Stage(E.Stage), *R.WorldLabel);
			if (!Search.Contains(Filter) && (!E.Receipt.IsValid() || !E.Receipt.ToString().Contains(Filter)) && !R.Origin.ToString().Contains(Filter))
				continue;
		}
		FItem Line = Lines.IsEmpty() ? nullptr : Lines.Last();
		if (!Line || Line->First.Route != E.Route || Line->First.Stage != E.Stage || Line->First.Detail != E.Detail ||
			Line->First.Time != E.Time)
		{
			Line = MakeShared<FLine>();
			Line->First = E;
			Lines.Add(Line);
		}
		if (!E.Target.IsEmpty())
			Line->Targets.Add(E.Target);
		if (Previous && Previous->First.Route == E.Route && Previous->First.Stage == E.Stage && Previous->First.Delivery == E.Delivery)
			Match = Line;
	}
	List->RequestListRefresh();
	if (!Match && !Lines.IsEmpty())
		Match = Lines[0];
	List->SetSelection(Match);
	Select(Match, ESelectInfo::Direct);
}

void SIOTracePanel::Select(FItem Item, ESelectInfo::Type)
{
	Selected = Item;
	Chain = Item ? Item->First.Route->Chain : 0;
	Edges.Reset();
	for (const auto &E : Snapshot)
		if (E.Route->Chain == Chain && (!Item->First.Route->World.IsValid() || E.Route->World == Item->First.Route->World) && E.Route->Map == Item->First.Route->Map && E.Stage == EIOTraceStage::Delivered && E.Route->Start.IsSet() && E.End.IsSet())
			Edges.Add(E);
	UpdateHighlight(true);
}

TSharedRef<ITableRow> SIOTracePanel::MakeRow(FItem Item, const TSharedRef<STableViewBase> &Owner)
{
	const auto &E = Item->First;
	auto Cells = SNew(SHorizontalBox);
	auto Column = [&](float Width, const FString &S, FLinearColor Color) {
		Cells->AddSlot().AutoWidth().VAlign(
			VAlign_Center)[SNew(SBox).WidthOverride(Width)[SNew(STextBlock).Text(Txt(S)).ColorAndOpacity(Color)]];
	};
	Column(65, FString::Printf(TEXT("%.3f s"), E.SessionTime), FLinearColor(.73f, .78f, .8f));
	Column(114,E.Route->WorldLabel,FLinearColor(.71f,.82f,.86f));
	Column(44, FString::Printf(TEXT("#%llu"), E.Route->Chain), FLinearColor(.66f, .78f, .94f));
	Column(105, Stage(E.Stage), Tint(E.Stage));
	FString Summary = Describe(E);
	if (Item->Targets.Num() > 1)
		Summary += FString::Printf(TEXT("   × %d"), Item->Targets.Num());
	Cells->AddSlot().FillWidth(
		1)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Txt(Summary)).AutoWrapText(true)] +
		   SVerticalBox::Slot().AutoHeight()[SNew(STextBlock)
												 .Text(Txt(E.Detail))
												 .ColorAndOpacity(Tint(E.Stage))
												 .AutoWrapText(true)
												 .Visibility(E.Detail.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)]];
	return SNew(STableRow<FItem>, Owner).Padding(FMargin(5, 4))[Cells];
}

UIOExtendedComponent *SIOTracePanel::FindSource() const
{
	if (!Selected || !GEditor)
		return nullptr;
	const auto &R = *Selected->First.Route;
	if (R.Row == INDEX_NONE || R.EditorComponent.IsEmpty())
		return nullptr;
	auto *C = Cast<UIOExtendedComponent>(FSoftObjectPath(R.EditorComponent).ResolveObject());
	if (!C || C->GetWorld() != GEditor->GetEditorWorldContext().World() || !C->Connections.IsValidIndex(R.Row))
		return nullptr;
	const auto &Row = C->Connections[R.Row];
	const FString AddressKey = Row.Address == EIOAddress::NamedGroup
								   ? Row.TargetName.ToString()
								   : UWorld::RemovePIEPrefix(Row.DirectActor.ToSoftObjectPath().ToString());
	if (Row.Output != R.Output || Row.Input != R.Input || Row.Address != R.AddressMode || AddressKey != R.AddressKey ||
		Row.Parameter.Type != R.Value.Type || (Row.bUseVariable ? R.VariableKey != UWorld::RemovePIEPrefix(Row.Variable.Container.ToSoftObjectPath().ToString())+TEXT("/")+Row.Variable.Name.ToString() : !R.VariableKey.IsEmpty() || Argument(Row.Parameter) != Argument(R.Value)) || Row.Delay != R.Delay ||
		Row.MaxFires != R.Limit)
		return nullptr;
	return C;
}

void SIOTracePanel::UpdateHighlight(bool Force)
{
	UWorld *World = nullptr;
	if (!Edges.IsEmpty() && GEditor)
	{
		const auto &R = *Edges[0].Route;
		World = R.World.Get();
		if (!GEditor->PlayWorld)
		{
			World = GEditor->GetEditorWorldContext().World();
			if (World && UIOExtendedWorld::MapId(World) != R.Map)
				World = nullptr;
		}
	}
	auto *Batch = World ? World->GetLineBatcher(UWorld::ELineBatcherType::ForegroundPersistent) : nullptr;
	if (!Force && HighlightBatch.Get() == Batch)
		return;
	if (HighlightBatch.IsValid())
		HighlightBatch->ClearBatch(BatchId);
	HighlightBatch = Batch;
	if (Batch)
	{
		for (const auto &E : Edges)
		{
			const auto &R = *E.Route;
			const FLinearColor Color = R.ParentDelivery ? FLinearColor(1.f, .55f, .08f) : FLinearColor(.04f, .79f, .67f);
			Batch->DrawDirectionalArrow(*R.Start, *E.End, 10.f, Color, -1.f, SDPG_Foreground, 1.f, BatchId);
			Batch->DrawPoint(*E.End, Color, 5.f, SDPG_Foreground, -1.f, BatchId);
		}
	}
	if (GEditor)
		GEditor->RedrawLevelEditingViewports();
}
