#pragma once
#include "IOExtendedComponent.h"
#include "GameFramework/SaveGame.h"
#include "IOExtendedSaveGame.generated.h"

USTRUCT()
struct FIOEndpointState
{
	GENERATED_BODY()
	UPROPERTY() TMap<FString,int32> Uses;
	UPROPERTY() TArray<uint8> OwnerData;
};

USTRUCT()
struct FIOSavedDelivery
{
	GENERATED_BODY()
	UPROPERTY() FString Key;
	UPROPERTY() FString Source;
	UPROPERTY() FName Input;
	UPROPERTY() FIOValue Value;
	UPROPERTY() float Remaining = 0;
	UPROPERTY() bool WaitForCell = false;
};

UCLASS(BlueprintType)
class IOEXTENDED_API UIOExtendedSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Format = 1;
	UPROPERTY() FString Map;
	UPROPERTY() TMap<FString,FIOEndpointState> Endpoints;
	UPROPERTY() TArray<FIOSavedDelivery> Pending;
	UPROPERTY() TSet<FString> Destroyed;
};
