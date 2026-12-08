#include "IOExtendedRelay.h"
#include "IOExtendedComponent.h"
#include "Components/SceneComponent.h"

AIOExtendedRelay::AIOExtendedRelay()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	IO = CreateDefaultSubobject<UIOExtendedComponent>(TEXT("IO"));
	IO->Inputs.Add(TEXT("Trigger"));
	IO->Outputs.Add(TEXT("Then"));
}

void AIOExtendedRelay::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	IO->OnInputReceived.AddUniqueDynamic(this, &AIOExtendedRelay::ReceiveInput);
}

void AIOExtendedRelay::ReceiveInput(FName Input)
{
	if (Input == TEXT("Trigger"))
		Trigger();
}

void AIOExtendedRelay::Trigger_Implementation()
{
	IO->EmitOutput(TEXT("Then"));
}
