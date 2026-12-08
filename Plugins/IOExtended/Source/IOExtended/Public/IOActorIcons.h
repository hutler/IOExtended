#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR
class UBillboardComponent;
class UIOExtendedComponent;

namespace IOActorIcons
{
	/** Resolve the nearest built-in logic actor, including for inherited Blueprints. */
	IOEXTENDED_API const UClass* BuiltInClass(const UClass* ActorClass);
	/** Both the placement palette and the editor billboard read this image. */
	IOEXTENDED_API FString ImagePath(const UClass& NativeActorClass);
	UBillboardComponent* CreateBillboard(UIOExtendedComponent& Component);
}
#endif
