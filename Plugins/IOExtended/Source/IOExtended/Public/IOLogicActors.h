#pragma once
#include "IOExtendedComponent.h"
#include "GameFramework/Actor.h"
#include "IOLogicActors.generated.h"

class UBoxComponent;
class UCurveFloat;
class UDataLayerAsset;

UCLASS(Abstract, Blueprintable)
class IOEXTENDED_API AIOLogicActor : public AActor
{
	GENERATED_BODY()
  public:
	AIOLogicActor();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "I/O")
	TObjectPtr<UIOExtendedComponent> IO;

  protected:
	void PostInitializeComponents() override;
	virtual void Input(FName Port, const FIOValue &Value) {}
	void Send(FName Port);
	void Typed(FName Port, EIOValueType Type);
	void Report(const FString &Detail, bool Failed = false);

  private:
	UFUNCTION()
	void Receive(FName Port, const FIOValue &Value);
};

UCLASS(meta = (DisplayName = "I/O Counter"))
class IOEXTENDED_API AIOCounter : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOCounter();
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category = "Counter")
	int32 Count = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Counter")
	int32 Target = 3;

  protected:
	void Input(FName Port, const FIOValue &Value) override;
};

UCLASS(meta = (DisplayName = "I/O Branch"))
class IOEXTENDED_API AIOBranch : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOBranch();
	UPROPERTY(EditAnywhere, SaveGame, Category = "Branch")
	bool Condition = false;

  protected:
	void Input(FName Port, const FIOValue &Value) override;
};

USTRUCT(BlueprintType)
struct IOEXTENDED_API FIOOperand
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, Category = "Operand")
	bool bUseVariable = false;
	UPROPERTY(EditAnywhere, Category = "Operand", meta = (EditCondition = "!bUseVariable", EditConditionHides))
	FIOValue Literal;
	UPROPERTY(EditAnywhere, Category = "Operand", meta = (EditCondition = "bUseVariable", EditConditionHides))
	FIOVariableRef Variable;
	bool Read(const UWorld *World, FIOValue &Out, FString &Error) const;
};
UENUM(BlueprintType)
enum class EIOComparison : uint8
{
	Equal,
	NotEqual,
	Less,
	LessOrEqual,
	Greater,
	GreaterOrEqual
};
UCLASS(meta = (DisplayName = "I/O Compare"))
class IOEXTENDED_API AIOCompare : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOCompare();
	UPROPERTY(EditAnywhere, Category = "Compare")
	FIOOperand Left;
	UPROPERTY(EditAnywhere, Category = "Compare")
	FIOOperand Right;
	UPROPERTY(EditAnywhere, Category = "Compare")
	EIOComparison Operation = EIOComparison::Equal;
#if WITH_EDITOR
	void CheckForErrors() override;
#endif
  private:
	bool Evaluate(bool &Result, FString &Error) const;

  protected:
	void Input(FName Port, const FIOValue &Value) override;
};
UENUM(BlueprintType)
enum class EIOGateMode : uint8
{
	All,
	Any
};
UCLASS(meta = (DisplayName = "I/O Boolean Gate"))
class IOEXTENDED_API AIOBooleanGate : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOBooleanGate();
	UPROPERTY(EditAnywhere, Category = "Gate")
	EIOGateMode Mode = EIOGateMode::All;
	UPROPERTY(EditAnywhere, Category = "Gate")
	TArray<FIOOperand> Conditions;
#if WITH_EDITOR
	void CheckForErrors() override;
#endif
  private:
	bool Evaluate(bool &Result, FString &Error) const;

  protected:
	void Input(FName Port, const FIOValue &Value) override;
};

UCLASS(meta = (DisplayName = "I/O Case"))
class IOEXTENDED_API AIOCase : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOCase();
	UPROPERTY(EditAnywhere, Category = "Case")
	TArray<FName> Cases;
	void OnConstruction(const FTransform &Transform) override;

  protected:
	void PostInitializeComponents() override;
	void Input(FName Port, const FIOValue &Value) override;

  private:
	void RefreshPorts();
};

UCLASS(meta = (DisplayName = "I/O Timer"))
class IOEXTENDED_API AIOSignalTimer : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOSignalTimer();
	UPROPERTY(EditAnywhere, Category = "Timer", meta = (ClampMin = "0.001"))
	float Interval = 1.f;
	UPROPERTY(EditAnywhere, Category = "Timer")
	bool bRepeat = true;

  protected:
	void Input(FName Port, const FIOValue &Value) override;

  private:
	FTimerHandle Timer;
	void Fire();
};

UCLASS(meta = (DisplayName = "I/O Timeline"))
class IOEXTENDED_API AIOSignalTimeline : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOSignalTimeline();
	UPROPERTY(EditAnywhere, Category = "Timeline", meta = (ClampMin = "0.001"))
	float Duration = 1;
	UPROPERTY(EditAnywhere, Category = "Timeline")
	TObjectPtr<UCurveFloat> Curve;
	UPROPERTY(BlueprintReadOnly, Category = "Timeline")
	float Position = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Timeline")
	float Value = 0;
	void Tick(float DeltaSeconds) override;

  protected:
	void Input(FName Port, const FIOValue &Argument) override;

  private:
	int32 Direction = 0;
	void Sample();
};

UCLASS(meta = (DisplayName = "I/O Mover"))
class IOEXTENDED_API AIOMover : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOMover();
	UPROPERTY(EditInstanceOnly, Category = "Mover")
	TSoftObjectPtr<AActor> TargetActor;
	UPROPERTY(EditAnywhere, Category = "Mover")
	FVector Offset = FVector(0, 0, 200);
	UPROPERTY(EditAnywhere, Category = "Mover", meta = (ClampMin = "0.001"))
	float Duration = 1;
	void Tick(float DeltaSeconds) override;

  protected:
	void Input(FName Port, const FIOValue &Value) override;

  private:
	FVector Closed;
	float Position = 0;
	int32 Direction = 0;
	TWeakObjectPtr<AActor> MovingActor;
};

UCLASS(meta = (DisplayName = "I/O Spawner"))
class IOEXTENDED_API AIOSpawner : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOSpawner();
	UPROPERTY(EditAnywhere, Category = "Spawner")
	TSubclassOf<AActor> ActorClass;
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Spawner")
	TWeakObjectPtr<AActor> LastSpawned;

  protected:
	void Input(FName Port, const FIOValue &Value) override;
};

UCLASS(meta = (DisplayName = "I/O Global Event"))
class IOEXTENDED_API AIOGlobalEvent : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOGlobalEvent();
	UPROPERTY(EditAnywhere, Category = "Event")
	FName EventName;

  protected:
	void PostInitializeComponents() override;
	void Input(FName Port, const FIOValue &Value) override;

  private:
	void Hear(FName Name);
};

UCLASS(meta = (DisplayName = "I/O Auto"))
class IOEXTENDED_API AIOAuto : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOAuto();

  protected:
	void BeginPlay() override;

  private:
	void Fire();
};

UCLASS(meta = (DisplayName = "I/O Data Layer"))
class IOEXTENDED_API AIODataLayer : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIODataLayer();
	UPROPERTY(EditAnywhere, Category = "Data Layer")
	TObjectPtr<UDataLayerAsset> Layer;

  protected:
	void Input(FName Port, const FIOValue &Value) override;
};

UCLASS(meta = (DisplayName = "I/O Look Trigger"))
class IOEXTENDED_API AIOLookTrigger : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOLookTrigger();
	UPROPERTY(VisibleAnywhere, Category = "Look")
	TObjectPtr<UBoxComponent> Volume;
	UPROPERTY(EditInstanceOnly, Category = "Look")
	TSoftObjectPtr<AActor> FocusActor;
	UPROPERTY(EditAnywhere, Category = "Look", meta = (ClampMin = "0", ClampMax = "180"))
	float ConeHalfAngle = 15;
	void Tick(float DeltaSeconds) override;

  protected:
	void Input(FName Port, const FIOValue &Value) override;

  private:
	bool Looking = false;
};

UCLASS(meta = (DisplayName = "I/O Console Command"))
class IOEXTENDED_API AIOConsoleCommand : public AIOLogicActor
{
	GENERATED_BODY()
  public:
	AIOConsoleCommand();
	UPROPERTY(EditAnywhere, Category = "Command")
	FString Command;

  protected:
	void Input(FName Port, const FIOValue &Value) override;
};
