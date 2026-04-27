#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "GameplayTagContainer.h"

#include "XFRPGUpgradeDataAsset.generated.h"

class UGameplayEffect;

USTRUCT(BlueprintType)
struct FXFRPGUpgradeChoiceViewData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName UpgradeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Desc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CurrentLevel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxLevel = 1;
};

UCLASS(BlueprintType)
class XFRPG_API UXFRPGUpgradeDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName UpgradeId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Name;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Desc;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 Weight = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 MaxLevel = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag UpgradeTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> ApplyGE;

	// 子弹数量增量（用于射击多发）
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 ProjectileCountDelta = 0;

	// 穿透次数增量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 PierceDelta = 0;

	// 伤害倍率增量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float DamageMultiplierDelta = 0.0f;
};
