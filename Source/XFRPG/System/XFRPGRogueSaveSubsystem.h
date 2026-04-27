#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "XFRPGRogueSaveSubsystem.generated.h"

class UXFRPGRogueSaveGame;

UCLASS()
class XFRPG_API UXFRPGRogueSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Save")
	UXFRPGRogueSaveGame* GetSave() const { return CurrentSave; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Save")
	void SaveNow();

private:
	void LoadOrCreate();

	UPROPERTY()
	TObjectPtr<UXFRPGRogueSaveGame> CurrentSave;
};

