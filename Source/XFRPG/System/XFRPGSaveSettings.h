#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "XFRPGSaveSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "XFRPG Save Settings"))
class XFRPG_API UXFRPGSaveSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UXFRPGSaveSettings& Get();

	UPROPERTY(EditAnywhere, Config, Category = "Save")
	FString SaveSlotName = TEXT("XFRPG_Rogue");

	UPROPERTY(EditAnywhere, Config, Category = "Save")
	int32 UserIndex = 0;
};

