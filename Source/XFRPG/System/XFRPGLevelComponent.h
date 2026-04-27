#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "XFRPGUpgradeDataAsset.h"

#include "XFRPGLevelComponent.generated.h"


class UAbilitySystemComponent;
class UXFRPGUpgradeDataAsset;
struct FOnAttributeChangeData;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class XFRPG_API UXFRPGLevelComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UXFRPGLevelComponent(const FObjectInitializer& ObjectInitializer);

	void InitializeWithASC(UAbilitySystemComponent* InASC);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Level")
	int32 GetLevel() const { return CurrentLevel; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Level")
	float GetXPProgress() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Level")
	float GetXPToNext() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Level")
	void RequestOpenLevelUpUI();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category="Upgrades")
	void ServerSelectUpgrade(FName UpgradeId);

	UFUNCTION(BlueprintImplementableEvent, Category = "XFRPG|Rogue|Level")
	void K2_OpenLevelUpUI(const TArray<FXFRPGUpgradeChoiceViewData>& Choices);

	UFUNCTION(BlueprintImplementableEvent, Category = "XFRPG|Rogue|Level")
	void K2_CloseLevelUpUI();

	// 等级经验基础值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Rogue|Level")
	float XPToNextLevelBase = 100.0f;

	// 等级经验增长系数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Rogue|Level")
	float LevelXPGrowth = 1.2f;

	// 升级池选项
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Rogue|Upgrade")
	TArray<TObjectPtr<UXFRPGUpgradeDataAsset>> UpgradePool;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void HandleExperienceChanged(const FOnAttributeChangeData& Data);
	void TryOpenLevelUpUI();
	void GenerateUpgradeChoices(TArray<TObjectPtr<UXFRPGUpgradeDataAsset>>& OutChoices) const;
	void ApplyUpgrade(const UXFRPGUpgradeDataAsset* Upgrade);
	void RecalculatePendingLevelUps();
	void ConsumeOneLevelUp();

	UFUNCTION(Client, Reliable)
	void ClientOpenLevelUpUI(const TArray<FXFRPGUpgradeChoiceViewData>& Choices);

	UFUNCTION(Client, Reliable)
	void ClientCloseLevelUpUI();

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> ASC;

	UPROPERTY(Replicated)
	int32 CurrentLevel = 1;

	UPROPERTY(Replicated)
	float CurrentXPProgress = 0.0f;

	// 累计经验值
	float TotalXPSeen = 0.0f;

	int32 PendingLevelUps = 0;
	bool bLevelUpUIOpen = false;

	UPROPERTY()
	TArray<TObjectPtr<UXFRPGUpgradeDataAsset>> PendingChoices;
};
