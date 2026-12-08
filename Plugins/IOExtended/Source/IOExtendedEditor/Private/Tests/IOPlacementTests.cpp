#if WITH_DEV_AUTOMATION_TESTS

#include "IOExtendedComponent.h"
#include "IOExtendedRelay.h"
#include "IOLogicActors.h"
#include "IOVariables.h"
#include "IPlacementModeModule.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIOPlacementTest, "IOExtended.Editor.PlaceActors",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FIOPlacementTest::RunTest(const FString&)
{
	auto& Placement = IPlacementModeModule::Get();
	const FName Category(TEXT("IOExtended"));
	if (!TestNotNull(TEXT("Place Actors category is registered"), Placement.GetRegisteredPlacementCategory(Category)))
		return false;

	Placement.RegenerateItemsForCategory(Category);
	TArray<TSharedPtr<FPlaceableItem>> Items;
	Placement.GetItemsForCategory(Category, Items);
	TSet<UClass*> Expected = {
		AIOExtendedRelay::StaticClass(), AIOAuto::StaticClass(), AIOGlobalEvent::StaticClass(), AIOCase::StaticClass(),
		AIOVariables::StaticClass(), AIOCounter::StaticClass(), AIOBranch::StaticClass(), AIOCompare::StaticClass(),
		AIOBooleanGate::StaticClass(), AIOSignalTimer::StaticClass(), AIOSignalTimeline::StaticClass(), AIOMover::StaticClass(),
		AIOSpawner::StaticClass(), AIOLookTrigger::StaticClass(), AIODataLayer::StaticClass(), AIOConsoleCommand::StaticClass()
	};
	TestEqual(TEXT("One entry for each built-in actor"), Items.Num(), Expected.Num());

	UWorld* Preview = UWorld::CreateWorld(EWorldType::EditorPreview, false);
	ON_SCOPE_EXIT { Preview->DestroyWorld(false); };
	for (const auto& Item : Items)
	{
		UClass* ActorClass = Cast<UClass>(Item->AssetData.GetAsset());
		if (!TestTrue(TEXT("Unique built-in class"), ActorClass && Expected.Remove(ActorClass) == 1) ||
			!TestNotNull(TEXT("Placement factory registered"), Item->Factory))
			continue;

		FText Error;
		if (!TestTrue(Item->DisplayName.ToString(), Item->Factory->CanCreateActorFrom(Item->AssetData, Error)))
			continue;
		AActor* Placed = Item->Factory->CreateActor(ActorClass, Preview->PersistentLevel, FTransform::Identity);
		TestTrue(TEXT("Placement creates the requested class with an I/O component"),
			Placed && Placed->GetClass() == ActorClass && Placed->FindComponentByClass<UIOExtendedComponent>() != nullptr);
	}
	return TestTrue(TEXT("All sixteen actors are present"), Expected.IsEmpty());
}

#endif
