#pragma once
#include "GameFramework/Actor.h"
#include "IOExtendedRelay.generated.h"

class UIOExtendedComponent;

/** Place or subclass this actor to forward Trigger to Then. */
UCLASS(Blueprintable, meta=(DisplayName="I/O Relay"))
class IOEXTENDED_API AIOExtendedRelay : public AActor
{
	GENERATED_BODY()
public:
	AIOExtendedRelay();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="I/O")
	TObjectPtr<UIOExtendedComponent> IO;
protected:
	virtual void PostInitializeComponents() override;
	UFUNCTION()
	void ReceiveInput(FName Input);
	UFUNCTION(BlueprintNativeEvent, Category="I/O")
	void Trigger();
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadOnly, Category="I/O") bool bEnabled = true;
};
