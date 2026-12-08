#pragma once

#include "IOExtendedSaveGame.h"
#include "IOPartitionIndex.h"
#include "IOExtendedTrace.h"
#include "Subsystems/WorldSubsystem.h"
#include "IOExtendedWorld.generated.h"

UCLASS()
class IOEXTENDED_API UIOExtendedWorld : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	void Add(UIOExtendedComponent& Component);
	void Remove(UIOExtendedComponent& Component);
	void EndEndpoint(UIOExtendedComponent& Component, EEndPlayReason::Type Reason);
	int32 Emit(UIOExtendedComponent& Source, FName Output, FGuid RequestOrigin = {});
	void FindTargets(const FIOExtendedConnection& Row, TArray<UIOExtendedComponent*>& Out) const;
	#if WITH_EDITOR
	TArray<FIOIndexedEndpoint> FindOfflineTargets(const FIOExtendedConnection* Filter = nullptr) const;
#endif
#if WITH_EDITOR
	void TraceLogic(UIOExtendedComponent& Source, EIOTraceStage Stage, const FString& Detail);
#endif
	DECLARE_MULTICAST_DELEGATE_OneParam(FGlobalEvent, FName);
	FGlobalEvent OnGlobalEvent;
	static FString EndpointKey(const UIOExtendedComponent& Component);
	static FString MapId(const UWorld* World);
	UFUNCTION(BlueprintCallable, Category="I/O|Save") UIOExtendedSaveGame* CaptureIOSave();
	UFUNCTION(BlueprintCallable, Category="I/O|Save") bool RestoreIOSave(const UIOExtendedSaveGame* Save);
	UFUNCTION(BlueprintCallable, Category="I/O|Save") bool SaveIOSlot(const FString& Slot, int32 UserIndex=0);
	UFUNCTION(BlueprintCallable, Category="I/O|Save") bool LoadIOSlot(const FString& Slot, int32 UserIndex=0);
	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Deinitialize() override;
private:
	struct FJob
	{
		FIOSavedDelivery Data;
		uint64 Batch = 0;
#if WITH_EDITOR
		TSharedPtr<const FIOTraceRoute> Trace;
		bool WaitingForEndpoint = false;
#endif
		TWeakObjectPtr<UIOExtendedComponent> Receiver;
		uint32 Registration = 0;
		FTimerHandle Timer;
		bool Due = false;
	};
	void Activate(FString Key);
	void Dispatch(uint64 Id);
	void Schedule(uint64 Id);
	void ReadState(UIOExtendedComponent& C, const FIOEndpointState& State);
	FIOEndpointState WriteState(UIOExtendedComponent& C) const;
	void ClearJobs();
	bool RestoreSnapshot(const UIOExtendedSaveGame* Save, const FString& Context);
	TMap<FName,TArray<TWeakObjectPtr<UIOExtendedComponent>>> Groups;
	TMap<FString,TWeakObjectPtr<UIOExtendedComponent>> Live;
	TArray<FIOIndexedEndpoint> Catalog;
	TMap<FString,FIOEndpointState> Dormant;
	TSet<FString> Destroyed;
	TMap<uint64,FJob> Jobs;
	TArray<FString> Chain;
#if WITH_EDITOR
	uint64 CurrentTraceChain = 0;
	FGuid CurrentTraceOrigin;
	uint64 CurrentDelivery = 0;
#endif
	uint64 Sequence = 0;
	int32 InDelivery = 0;
};
