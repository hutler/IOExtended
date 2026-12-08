#include "IOExtendedRelay.h"
#include "IOExtendedComponent.h"
#include "Components/SceneComponent.h"

AIOExtendedRelay::AIOExtendedRelay()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	IO = CreateDefaultSubobject<UIOExtendedComponent>(TEXT("IO"));
	IO->bSaveOwnerProperties = true;
	IO->Inputs = {TEXT("Trigger"),TEXT("Enable"),TEXT("Disable"),TEXT("Toggle")};
	IO->Outputs.Add(TEXT("Then"));
}

void AIOExtendedRelay::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	IO->OnInputReceived.AddUniqueDynamic(this, &AIOExtendedRelay::ReceiveInput);
}

void AIOExtendedRelay::ReceiveInput(FName Input)
{
	if (Input == TEXT("Enable")) bEnabled=true;
	else if (Input == TEXT("Disable")) bEnabled=false;
	else if (Input == TEXT("Toggle")) bEnabled=!bEnabled;
	else if (bEnabled && Input == TEXT("Trigger"))
		Trigger();
}

void AIOExtendedRelay::Trigger_Implementation()
{
	IO->EmitOutput(TEXT("Then"));
}
