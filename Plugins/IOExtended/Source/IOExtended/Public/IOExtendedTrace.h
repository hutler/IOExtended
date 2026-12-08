#pragma once

#include "IOExtendedComponent.h"

#if WITH_EDITOR
enum class EIOTraceStage : uint8
{
	Output,
	Scheduled,
	Waiting,
	Delivered,
	Skipped,
	Restored,
	RequestSent,
	ServerReceived,
	Saved,
	CellReady,
	StateChanged,
	Evaluated
};

// A snapshot of the originating connection, shared by all deliveries on its row.
struct IOEXTENDED_API FIOTraceRoute
{
	uint64 Chain = 0;
	FGuid Origin;
	uint64 ParentDelivery = 0;
	uint64 Batch = 0;
	int32 Row = INDEX_NONE;
	FName Output, Input;
	EIOAddress AddressMode = EIOAddress::NamedGroup;
	FString AddressKey, VariableKey;
	int32 Limit = 0;
	FString Source, Address, EditorComponent, Map, WorldLabel;
	TWeakObjectPtr<UWorld> World;
	TOptional<FVector> Start;
	FIOValue Value;
	float Delay = 0;
};

struct IOEXTENDED_API FIOTraceEvent
{
	TSharedPtr<const FIOTraceRoute> Route;
	uint64 Delivery = 0;
	double Time = 0;
	double SessionTime = 0;
	FGuid Receipt;
	EIOTraceStage Stage = EIOTraceStage::Output;
	FString Target, Detail;
	TOptional<FVector> End;
};

class IOEXTENDED_API FIOExtendedTrace
{
  public:
	static TSharedPtr<FIOTraceRoute> Begin(UWorld *World, UIOExtendedComponent *Source, FName Output, uint64 Chain, uint64 Parent, FGuid Origin = {});
	static TSharedPtr<FIOTraceRoute> Connection(const TSharedPtr<FIOTraceRoute> &Source, const FIOExtendedConnection &Row, int32 Index,
												uint64 Batch);
	static void Record(const TSharedPtr<const FIOTraceRoute> &Route, EIOTraceStage Stage, const FString &Detail = {},
					   const UIOExtendedComponent *Target = nullptr, const FString &Key = {}, uint64 Delivery = 0, FGuid Receipt = {});
	static const TArray<FIOTraceEvent> &Events();
	static uint64 Revision();
	static void Reset();
};
#endif
