#if WITH_DEV_AUTOMATION_TESTS

#include "IOExtendedComponent.h"
#include "IOActorIcons.h"
#include "IOActorHelp.h"
#include "Components/BillboardComponent.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateIconFinder.h"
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
	UWorld* Game = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { Game->DestroyWorld(false); Preview->DestroyWorld(false); };
	TSet<UTexture2D*> Sprites;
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
		const auto* Endpoint = Placed ? Placed->FindComponentByClass<UIOExtendedComponent>() : nullptr;
		if (!Endpoint)
			continue;

		FString EnglishHelp, RussianHelp;
		TestTrue(TEXT("Both languages have bundled help for the placed actor"), IOActorHelp::Read(*ActorClass, EnglishHelp, RussianHelp)
			&& EnglishHelp.Contains(TEXT("### Inputs")) && RussianHelp.Contains(TEXT("### Входы")));
		const auto* DefaultActor = Item->Factory->GetDefaultActor(Item->AssetData);
		if (TestNotNull(TEXT("Placement entry exposes its actor class for the tooltip"), DefaultActor))
		{
			const FString Tip = DefaultActor->GetClass()->GetToolTipText().ToString();
			TestEqual(TEXT("Short tooltips also describe the actor"), DefaultActor->GetClass()->GetToolTipText(true).ToString(), Tip);
			TArray<FString> Lines;
			TestTrue(TEXT("Purpose, inputs and outputs on separate lines"), Tip.ParseIntoArrayLines(Lines) >= 3);
			for (FName Port : Endpoint->Inputs)
			{
				FString Signature = Port.ToString();
				if (const auto* Type = Endpoint->InputTypes.Find(Port))
					Signature += TEXT("(") + StaticEnum<EIOValueType>()->GetNameStringByValue(static_cast<int64>(*Type)) + TEXT(")");
				TestTrue(Signature, Tip.Contains(Signature));
			}
			for (FName Port : Endpoint->Outputs)
				TestTrue(Port.ToString(), Tip.Contains(Port.ToString()));
			if (ActorClass == AIOVariables::StaticClass())
				for (const TCHAR* Pattern : {TEXT("Set."), TEXT("Add."), TEXT("Toggle."), TEXT("Changed."), TEXT("Get Variable")})
					TestTrue(Pattern, Tip.Contains(Pattern));
			if (ActorClass == AIOCase::StaticClass())
				TestTrue(TEXT("Case documents its configured outputs"), Tip.Contains(TEXT("Case.")));
		}
		const FName File(*IOActorIcons::ImagePath(*ActorClass));
		const auto* Icon = FSlateIconFinder::FindIcon(Item->ClassIconBrushOverride).GetOptionalIcon();
		const auto* Thumbnail = FSlateIconFinder::FindIcon(Item->ClassThumbnailBrushOverride).GetOptionalIcon();
		TestTrue(TEXT("Both palette sizes use this actor's image"), Icon && Thumbnail &&
			Icon->GetResourceName() == File && Thumbnail->GetResourceName() == File);
		auto* Billboard = Placed->FindComponentByClass<UBillboardComponent>();
		if (TestTrue(TEXT("Editor billboard has a sprite"), Billboard && Billboard->Sprite))
		{
			TestTrue(TEXT("Billboard is an editor-only visualization"), Billboard->IsEditorOnly() &&
				Billboard->IsVisualizationComponent() && Billboard->bHiddenInGame && Billboard->HasAnyFlags(RF_Transient));
			TestFalse(TEXT("Every actor type has a distinct texture"), Sprites.Contains(Billboard->Sprite));
			UTexture2D* OriginalSprite = Billboard->Sprite;
			Sprites.Add(OriginalSprite);
			auto* IO = Placed->FindComponentByClass<UIOExtendedComponent>();
			IO->ReregisterComponent();
			TInlineComponentArray<UBillboardComponent*> Refreshed(Placed);
			TestTrue(TEXT("Reregistering keeps one billboard with the same icon"),
				Refreshed.Num() == 1 && Refreshed[0]->Sprite == OriginalSprite);
		}
		AActor* InGame = Game->SpawnActor<AActor>(ActorClass);
		TestTrue(TEXT("A gameplay world creates no editor billboard"),
			InGame && InGame->FindComponentByClass<UBillboardComponent>() == nullptr);
	}
	return TestTrue(TEXT("All sixteen actors are present"), Expected.IsEmpty());
}

#endif
