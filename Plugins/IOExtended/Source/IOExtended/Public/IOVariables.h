#pragma once
#include "IOLogicActors.h"
#include "IOVariables.generated.h"

USTRUCT(BlueprintType)
struct IOEXTENDED_API FIONamedValue
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Variable")
	FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Variable")
	FIOValue Value;
};

USTRUCT(BlueprintType)
struct IOEXTENDED_API FIOVariableDefinition : public FIONamedValue
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, Category = "Variable")
	bool bSave = false;
};

UCLASS(meta = (DisplayName = "I/O Variables"))
class IOEXTENDED_API AIOVariables : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOVariables();
	UPROPERTY(EditAnywhere, Category = "Variables", meta = (TitleProperty = "Name"))
	TArray<FIOVariableDefinition> Definitions;
	UFUNCTION(BlueprintPure, Category = "Variables")
	bool GetVariable(FName Name, FIOValue &Value) const;
	void OnConstruction(const FTransform &Transform) override;
	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &Out) const override;
#if WITH_EDITOR
	void CheckForErrors() override;
#endif
  protected:
	void PostInitializeComponents() override;
	void Input(FName Port, const FIOValue &Value) override;

  private:
	UPROPERTY(Replicated)
	TArray<FIONamedValue> Values;
	UPROPERTY(SaveGame)
	TArray<FIONamedValue> SavedValues;
	UFUNCTION()
	void RestoreValues();
	void BuildPorts();
};
