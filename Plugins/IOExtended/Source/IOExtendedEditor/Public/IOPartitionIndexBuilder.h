#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "IOPartitionIndexBuilder.generated.h"

UCLASS()
class IOEXTENDEDEDITOR_API UIOPartitionIndexBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Rebuild after placing, renaming or changing ports on spatial endpoints. Save the map and its external actors afterwards. */
	UFUNCTION(BlueprintCallable,Category="I/O|World Partition")
	static bool RebuildPartitionIndex(UWorld* World);
};
