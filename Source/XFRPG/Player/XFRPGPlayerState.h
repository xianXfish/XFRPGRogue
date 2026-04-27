// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "System/XFRPGUpgradeDataAsset.h"
#include "XFRPGPlayerState.generated.h"

class UAbilitySystemComponent;
class UXFRPGAbilitySystemComponent;
class UXFRPGCharacterArrtibuteSet;
class AXFRPGCharacterBase;
class UGameplayAbility;
class UXFRPGGameplayAbility;
class UXFRPGLevelComponent;
struct FMyPlayerSaveData;

/**
 *
 */
UCLASS()
class XFRPG_API AXFRPGPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AXFRPGPlayerState(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|PlayerState")
	UXFRPGAbilitySystemComponent* GetXFRPGAbilitySystemComponent() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|PlayerState")
	const UXFRPGCharacterArrtibuteSet* GetXFRPGCharacterAttributeSet() const;

	void InitializeAbilitySystem(AXFRPGCharacterBase* InPawn);

	void ApplyMetaToASC(const FMyPlayerSaveData& Meta);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|XP")
	void AddExperience(float DeltaXP);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|XP")
	float GetCurrentXP() const { return CurrentXP; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|XP")
	int32 GetCurrentLevel() const { return CurrentLevel; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Shoot")
	float GetShootDamageMultiplier() const { return ShootDamageMultiplier; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Shoot")
	int32 GetShootPierceBonus() const { return ShootPierceBonus; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Shoot")
	int32 GetShootProjectileCount() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Shoot")
	void AddShootProjectileCount(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Shoot")
	void AddShootPierceBonus(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Shoot")
	void AddShootDamageMultiplier(float Delta);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Upgrade")
	int32 GetUpgradeLevel(FName UpgradeId) const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Upgrade")
	void AddUpgradeLevel(FName UpgradeId, int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Level")
	UXFRPGLevelComponent* GetLevelComponent() const { return LevelComponent; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Run")
	int32 GetRunKillCount() const { return RunKillCount; }

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Run")
	void AddRunKillCount(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|XP")
	void GrantLevelUpAbilities(int32 NewLevel);

	UFUNCTION(BlueprintImplementableEvent, Category = "XFRPG|Rogue|XP")
	void OnLevelUp(int32 NewLevel);

	UFUNCTION(BlueprintImplementableEvent, Category = "XFRPG|Rogue|Level")
	void K2_OpenLevelUpUI(const TArray<FXFRPGUpgradeChoiceViewData>& Choices, UXFRPGLevelComponent* LevelComponentRef);

	UFUNCTION(BlueprintImplementableEvent, Category = "XFRPG|Rogue|Level")
	void K2_CloseLevelUpUI();

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnExperienceChanged, float, NewXP, int32, NewLevel);

	UPROPERTY(BlueprintAssignable, Category = "XFRPG|Rogue|XP")
	FOnExperienceChanged OnExperienceChanged;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void GrantStartupAbilities(AXFRPGCharacterBase* InPawn);
	void BindAbilityCallbacks(AXFRPGCharacterBase* InPawn);
	void HandleAbilityCommitted(UGameplayAbility* InGameplayAbility);

	UPROPERTY(VisibleAnywhere, Category = "XFRPG|GAS")
	TObjectPtr<UXFRPGAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UXFRPGCharacterArrtibuteSet> CharacterSet;

	UPROPERTY(VisibleAnywhere, Category = "XFRPG|Rogue|Level")
	TObjectPtr<UXFRPGLevelComponent> LevelComponent;

	UPROPERTY(ReplicatedUsing = OnRep_Experience)
	float CurrentXP = 0.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Experience)
	int32 CurrentLevel = 1;

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Rogue|XP")
	float XPToNextLevel = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Rogue|XP")
	float LevelXPGrowth = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Rogue|XP")
	TArray<TSubclassOf<UXFRPGGameplayAbility>> LevelUpAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Rogue|Shoot")
	float ShootDamageMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Rogue|Shoot")
	int32 ShootPierceBonus = 0;

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Rogue|Shoot")
	int32 ShootProjectileCount = 1;

	UPROPERTY(Replicated)
	int32 RunKillCount = 0;

	UPROPERTY()
	TMap<FName, int32> UpgradeLevels;

	UFUNCTION()
	void OnRep_Experience();

	bool bAbilityActorInfoInitialized = false;
	bool bStartupAbilitiesGranted = false;
	bool bAbilityCallbacksBound = false;
};
