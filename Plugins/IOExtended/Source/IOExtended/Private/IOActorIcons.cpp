#include "IOActorIcons.h"

#if WITH_EDITOR
#include "IOExtendedComponent.h"
#include "IOExtendedRelay.h"
#include "IOLogicActors.h"
#include "Components/BillboardComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "ImageUtils.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

const UClass* IOActorIcons::BuiltInClass(const UClass* ActorClass)
{
	const UClass* Base = AIOLogicActor::StaticClass();
	if (!ActorClass || (!ActorClass->IsChildOf(Base) && !ActorClass->IsChildOf(AIOExtendedRelay::StaticClass())))
		return nullptr;
	while (ActorClass->GetOutermost() != Base->GetOutermost())
		ActorClass = ActorClass->GetSuperClass();
	return ActorClass == Base ? nullptr : ActorClass;
}

FString IOActorIcons::ImagePath(const UClass& NativeActorClass)
{
	static const FString Directory = IPluginManager::Get().FindPlugin(TEXT("IOExtended"))->GetBaseDir()
		/ TEXT("Resources/ActorIcons");
	return Directory / (NativeActorClass.GetName() + TEXT(".png"));
}

UBillboardComponent* IOActorIcons::CreateBillboard(UIOExtendedComponent& Component)
{
	AActor* Owner = Component.GetOwner();
	if (!Owner || !Owner->GetRootComponent() || Component.GetWorld()->IsGameWorld() || IsRunningCommandlet())
		return nullptr;

	const auto* Logic = Cast<AIOLogicActor>(Owner);
	const auto* Relay = Cast<AIOExtendedRelay>(Owner);
	if (!(Logic && Logic->IO == &Component) && !(Relay && Relay->IO == &Component))
		return nullptr;

	const UClass* IconClass = BuiltInClass(Owner->GetClass());
	if (!IconClass)
		return nullptr;

	static TMap<FName, TWeakObjectPtr<UTexture2D>> Textures;
	auto& Entry = Textures.FindOrAdd(IconClass->GetFName());
	if (!Entry.IsValid())
		Entry = FImageUtils::ImportFileAsTexture2D(ImagePath(*IconClass));
	if (!Entry.IsValid())
		return nullptr;

	auto* Sprite = NewObject<UBillboardComponent>(Owner, NAME_None, RF_Transient | RF_DuplicateTransient | RF_TextExportTransient);
	Sprite->SetIsVisualizationComponent(true);
	Sprite->SetHiddenInGame(true);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SpriteInfo.Category = TEXT("IOExtended");
	Sprite->SpriteInfo.DisplayName = NSLOCTEXT("IOExtended", "SpriteCategory", "IOExtended");
	Sprite->bIsScreenSizeScaled = true;
	Sprite->SetRelativeScale3D(FVector(0.6f));
	Sprite->SetSprite(Entry.Get());
	Sprite->SetupAttachment(Owner->GetRootComponent());
	Sprite->RegisterComponent();
	return Sprite;
}
#endif
