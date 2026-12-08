#pragma once

#include "IOExtendedComponent.h"
#include "EditorUndoClient.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

struct FIOFocusedRow
{
	TWeakObjectPtr<UIOExtendedComponent> Component;
	int32 Index = INDEX_NONE;
};

class SIOExtendedPanel : public SCompoundWidget, public FEditorUndoClient
{
public:
	SLATE_BEGIN_ARGS(SIOExtendedPanel) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&);
	virtual ~SIOExtendedPanel() override;
	virtual void PostUndo(bool) override { bRefresh = true; }
	virtual void PostRedo(bool) override { bRefresh = true; }
	static FIOFocusedRow Focus;
private:
	friend class SIOTracePanel;
	friend class FIOEditorWorkflowTest;
	void Refresh();
	void ShowOutputs(UIOExtendedComponent& C);
	void ShowInputs(UIOExtendedComponent& C);
	void SelectSource(UIOExtendedComponent* C, int32 Index);
	void Edit(const TCHAR* What, TFunctionRef<void(UIOExtendedComponent&)> Change);
	void EditRow(const TCHAR* What, TFunctionRef<void(FIOExtendedConnection&)> Change);
	void Copy();
	void Paste();
	void Duplicate();
	TSharedRef<SWidget> RowEditor(UIOExtendedComponent& C, int32 Index);
	void Changed() { bRefresh = true; }
	void ActorChanged(AActor*) { Changed(); }
	void PropertyChanged(UObject*, FPropertyChangedEvent&) { Changed(); }
	TWeakObjectPtr<UIOExtendedComponent> Source;
	TSharedPtr<SVerticalBox> Body;
	bool bInputs = false;
	bool bRefresh = true;
};
