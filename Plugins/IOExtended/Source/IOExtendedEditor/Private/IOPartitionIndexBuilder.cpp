#include "IOPartitionIndexBuilder.h"
#include "IOPartitionIndex.h"
#include "IOExtendedWorld.h"
#include "EngineUtils.h"
#include "ScopedTransaction.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionHelpers.h"
#include "WorldPartition/WorldPartitionActorDescInstance.h"

bool UIOPartitionIndexBuilder::RebuildPartitionIndex(UWorld *World)
{
	if (!World || World->IsGameWorld() || !World->GetWorldPartition())
		return false;
	TMap<FString, FIOIndexedEndpoint> Results;
	TMap<FString, FString> ComponentPaths;
	bool Valid = true;
	auto Collect = [&](AActor *A) {
		if (!IsValid(A) || !A->GetIsSpatiallyLoaded())
			return;
		for (auto *C : TInlineComponentArray<UIOExtendedComponent *>(A))
		{
			const FString Key = UIOExtendedWorld::EndpointKey(*C);
			auto &E = Results.FindOrAdd(Key);
			const FString ComponentPath = C->GetPathName();
			if (!E.Key.IsEmpty() && ComponentPaths.FindRef(Key) != ComponentPath)
			{
				UE_LOG(LogTemp, Error, TEXT("IOExtended: duplicate persistent identity %s"), *Key);
				Valid = false;
				continue;
			}
			ComponentPaths.Add(Key, ComponentPath);
			E.Key = Key;
			E.Group = C->TargetName;
			E.ActorPath = FSoftObjectPath(A);
			for (FName Port : C->Inputs)
				if (!Port.IsNone())
					E.Ports.Add(Port, C->InputTypes.FindRef(Port));
		}
	};
	FWorldPartitionHelpers::ForEachActorWithLoading(World->GetWorldPartition(), [&](const FWorldPartitionActorDescInstance *Desc) {
		Collect(Desc->GetActor());
		return true;
	});
	for (TActorIterator<AActor> It(World); It; ++It)
		Collect(*It);
	if (!Valid)
		return false;
	FScopedTransaction Transaction(NSLOCTEXT("IOExtended", "RebuildIndex", "Rebuild I/O partition index"));
	AIOPartitionIndex *Index = nullptr;
	for (TActorIterator<AIOPartitionIndex> It(World); It; ++It)
	{
		if (Index)
			return false;
		Index = *It;
	}
	if (!Index)
	{
		FActorSpawnParameters Params;
		Params.bCreateActorPackage = true;
		Index = World->SpawnActor<AIOPartitionIndex>(AIOPartitionIndex::StaticClass(), FTransform::Identity, Params);
		if (!Index)
			return false;
		Index->SetActorLabel(TEXT("I/O partition index"));
	}
	Index->Modify();
	Results.KeySort([](const FString &A, const FString &B) { return A < B; });
	Results.GenerateValueArray(Index->Endpoints);
	Index->MarkPackageDirty();
	UE_LOG(LogTemp, Display, TEXT("IOExtended indexed %d spatial endpoints in %s"), Index->Endpoints.Num(), *World->GetName());
	return true;
}
