#pragma once
#include "IOExtendedComponent.h"
#include "GameFramework/Info.h"
#include "IOPartitionIndex.generated.h"

USTRUCT()
struct IOEXTENDED_API FIOIndexedEndpoint
{
	GENERATED_BODY()
	UPROPERTY() FString Key;
	UPROPERTY() FName Group;
	UPROPERTY() FSoftObjectPath ActorPath;
	UPROPERTY() TMap<FName,EIOValueType> Ports;
};

/** Always-loaded, reference-free routing information for the map's partitioned actors. */
UCLASS(NotBlueprintable)
class IOEXTENDED_API AIOPartitionIndex : public AInfo
{
	GENERATED_BODY()
public:
	AIOPartitionIndex();
	UPROPERTY(VisibleAnywhere, Category="I/O") TArray<FIOIndexedEndpoint> Endpoints;
};
