#include "XFRPGRogueSaveSubsystem.h"

#include "Kismet/GameplayStatics.h"

#include "XFRPGRogueSaveGame.h"
#include "XFRPGSaveSettings.h"

void UXFRPGRogueSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadOrCreate();
}

void UXFRPGRogueSaveSubsystem::LoadOrCreate()
{
	const UXFRPGSaveSettings& Settings = UXFRPGSaveSettings::Get();

	if (UGameplayStatics::DoesSaveGameExist(Settings.SaveSlotName, Settings.UserIndex))
	{
		USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(Settings.SaveSlotName, Settings.UserIndex);
		CurrentSave = Cast<UXFRPGRogueSaveGame>(Loaded);
	}

	if (!CurrentSave)
	{
		CurrentSave = Cast<UXFRPGRogueSaveGame>(UGameplayStatics::CreateSaveGameObject(UXFRPGRogueSaveGame::StaticClass()));
		SaveNow();
	}
}

void UXFRPGRogueSaveSubsystem::SaveNow()
{
	if (!CurrentSave)
	{
		return;
	}

	const UXFRPGSaveSettings& Settings = UXFRPGSaveSettings::Get();
	UGameplayStatics::SaveGameToSlot(CurrentSave, Settings.SaveSlotName, Settings.UserIndex);
}

