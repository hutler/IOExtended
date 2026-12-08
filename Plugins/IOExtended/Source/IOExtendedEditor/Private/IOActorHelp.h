#pragma once

#include "CoreMinimal.h"

class SWidget;
namespace IOActorHelp
{
	bool Read(const UClass& BuiltInClass, FString& English, FString& Russian);
	TSharedRef<SWidget> MakeMenu(const UClass& BuiltInClass);
}
