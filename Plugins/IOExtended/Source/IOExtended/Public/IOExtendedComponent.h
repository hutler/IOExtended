#pragma once

#include "Components/ActorComponent.h"
#include "IOExtendedComponent.generated.h"

class AActor;
class AIOVariables;
class UIOExtendedWorld;

UENUM(BlueprintType)
enum class EIOAddress : uint8 { NamedGroup, DirectActor };

UENUM(BlueprintType)
enum class EIOValueType : uint8 { None, Bool, Integer, Float, Name };

USTRUCT(BlueprintType)
struct IOEXTENDED_API FIOValue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="I/O")
	EIOValueType Type = EIOValueType::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="I/O", meta=(EditCondition="Type == EIOValueType::Bool", EditConditionHides))
	bool BoolValue = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="I/O", meta=(EditCondition="Type == EIOValueType::Integer", EditConditionHides))
	int32 IntValue = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="I/O", meta=(EditCondition="Type == EIOValueType::Float", EditConditionHides))
	float FloatValue = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="I/O", meta=(EditCondition="Type == EIOValueType::Name", EditConditionHides))
	FName NameValue;
};

USTRUCT(BlueprintType)
struct IOEXTENDED_API FIOVariableRef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variable") TSoftObjectPtr<AIOVariables> Container;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variable") FName Name;
	bool Read(const UWorld* World, FIOValue& Out, FString& Error) const;
};

USTRUCT(BlueprintType)
struct IOEXTENDED_API FIOExtendedConnection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O")
	FName Output;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O")
	EIOAddress Address = EIOAddress::NamedGroup;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O")
	FName TargetName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O")
	TSoftObjectPtr<AActor> DirectActor;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O")
	FName Input;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O")
	FIOValue Parameter;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O", meta=(ClampMin="0"))
	float Delay = 0;
	/** Zero means unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O", meta=(ClampMin="0"))
	int32 MaxFires = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O") bool bUseVariable = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="I/O", meta=(EditCondition="bUseVariable")) FIOVariableRef Variable;

	bool Serialize(FArchive& Ar);
	void PostSerialize(const FArchive& Ar);
private:
	friend class UIOExtendedWorld;
	int32 TimesFired = 0;
};

template<> struct TStructOpsTypeTraits<FIOExtendedConnection> : TStructOpsTypeTraitsBase2<FIOExtendedConnection>
{
	enum { WithSerializer = true, WithPostSerialize = true };
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FIOExtendedInputReceived, FName, Input);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FIOExtendedValueReceived, FName, Input, const FIOValue&, Value);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FIOStateRestored);

UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class IOEXTENDED_API UIOExtendedComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UIOExtendedComponent();
	/** For runtime-spawned actors, supply a map-unique ID before registration to participate in save/load. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="I/O|Save")
	FName PersistentId;
	/** Set a unique ID in the owning actor's construction script, before play begins. */
	UFUNCTION(BlueprintCallable, Category="I/O|Save")
	bool AssignPersistentId(FName NewId);
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="I/O|Save")
	bool bSaveOwnerProperties = false;
	UPROPERTY(BlueprintAssignable, Category="I/O|Save")
	FIOStateRestored OnStateRestored;
	/** Outputs a client owning this actor may request via its component RPC. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="I/O|Network")
	TArray<FName> ClientRequestableOutputs;
	UFUNCTION(BlueprintCallable, Category="I/O|Network")
	void RequestOwnedOutput(FName Output);
	/** Optional presentation-only notification on relevant clients. Durable game state belongs in replicated properties. */
	UPROPERTY(EditDefaultsOnly, Category="I/O|Network")
	bool bNotifyRemoteClients = false;
	UPROPERTY(BlueprintAssignable, Category="I/O|Network")
	FIOExtendedValueReceived OnRemoteInput;
	UPROPERTY(EditAnywhere, BlueprintGetter=GetTargetName, BlueprintSetter=SetTargetName, Category="I/O")
	FName TargetName;
	UFUNCTION(BlueprintGetter)
	FName GetTargetName() const { return TargetName; }
	UFUNCTION(BlueprintSetter)
	void SetTargetName(FName NewName);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="I/O|Ports")
	TArray<FName> Inputs;
	/** Inputs not listed here take no parameter. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="I/O|Ports")
	TMap<FName, EIOValueType> InputTypes;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="I/O|Ports")
	TArray<FName> Outputs;
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="I/O", meta=(TitleProperty="Output"))
	TArray<FIOExtendedConnection> Connections;
	UPROPERTY(BlueprintAssignable, Category="I/O")
	FIOExtendedInputReceived OnInputReceived;
	UPROPERTY(BlueprintAssignable, Category="I/O")
	FIOExtendedValueReceived OnValueReceived;

	/** Returns the number of compatible recipients accepted for immediate or delayed delivery. */
	UFUNCTION(BlueprintCallable, Category="I/O")
	int32 EmitOutput(FName Output);
	bool Supports(FName Input, EIOValueType Type) const;

#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif
protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	friend class UIOExtendedWorld;
	UFUNCTION(Server,Reliable) void ServerRequestOutput(FName Output);
#if WITH_EDITOR
	UFUNCTION(Server,Reliable) void ServerRequestTracedOutput(FName Output, FGuid RequestOrigin);
#endif
	UFUNCTION(NetMulticast,Reliable) void NotifyRemoteInput(FName Input, FIOValue Value);
	uint32 Registration = 0;
#if WITH_EDITORONLY_DATA
	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<class UBillboardComponent> EditorBillboard;
#endif
	FName RegisteredName;
	FString RegisteredKey;
};
