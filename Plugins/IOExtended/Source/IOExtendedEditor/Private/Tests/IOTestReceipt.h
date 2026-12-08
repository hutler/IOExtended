#pragma once

#include "IOExtendedComponent.h"
#include "IOTestReceipt.generated.h"

UCLASS(Transient)
class UIOTestReceipt : public UObject
{
	GENERATED_BODY()
public:
	TArray<FIOValue> Values;
	FName Reemit;
	UFUNCTION()
	void Record(FName Input, const FIOValue& Value)
	{
		Values.Add(Value);
		if (!Reemit.IsNone()) CastChecked<UIOExtendedComponent>(GetOuter())->EmitOutput(Reemit);
	}
};
