
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "XFRPGRogueSaveGame.generated.h"

USTRUCT(BlueprintType)
struct FXFRPGRogueMetaProgression
{
	  GENERATED_BODY()

		UPROPERTY() int32 Gold = 0;
		UPROPERTY() int32 MetaLevel = 1;              // 你说的“等级/成长”，这里建议作为局外等级或账号等级
		UPROPERTY() TMap<FName, int32> TalentLevels;  // 天赋ID -> 等级
		UPROPERTY() float BestRecordTime = 0.f;		//最多存活时长
};

UCLASS()
class XFRPG_API UXFRPGRogueSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rogue")
	FXFRPGRogueMetaProgression MetaProgression;
};

