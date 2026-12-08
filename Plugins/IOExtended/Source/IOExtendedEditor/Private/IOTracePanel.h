#pragma once

#include "IOExtendedTrace.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class ULineBatchComponent;

class SIOTracePanel : public SCompoundWidget
{
  public:
	SLATE_BEGIN_ARGS(SIOTracePanel)
	{
	}
	SLATE_END_ARGS()
	void Construct(const FArguments &);
	virtual ~SIOTracePanel() override;

  private:
	struct FLine
	{
		FIOTraceEvent First;
		TArray<FString> Targets;
	};
	using FItem = TSharedPtr<FLine>;
	void UpdateHistory();
	void Rebuild();
	void Select(FItem Item, ESelectInfo::Type);
	TSharedRef<ITableRow> MakeRow(FItem Item, const TSharedRef<STableViewBase> &Owner);
	void UpdateHighlight(bool Force = false);
	UIOExtendedComponent *FindSource() const;
	TArray<FIOTraceEvent> Snapshot;
	TArray<FItem> Lines;
	TArray<FIOTraceEvent> Edges;
	TSharedPtr<SListView<FItem>> List;
	FItem Selected;
	FString Filter;
	uint64 Chain = 0;
	uint64 Seen = MAX_uint64;
	bool Frozen = false;
	TWeakObjectPtr<ULineBatchComponent> HighlightBatch;
	uint32 BatchId = 0;
};
