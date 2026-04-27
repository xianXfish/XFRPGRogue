#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"

//#include "XFRPGAbilitySystemComponent.h"

#include "AbilitySystemInterface.h"
#include "GameplayCueInterface.h"
#include "GameplayTagAssetInterface.h"
#include "XFRPGAbilitySystemComponent.h"
#include "GameplayAbilitySpecHandle.h"


#include "XFRPGCharacterBase.generated.h"

class UXFRPGAbilitySystemComponent;
class AXFRPGPlayerController;
class AXFRPGPlayerState;
class UXFRPGGameplayAbility;
class UXFRPGComboComponent;
class UXFRPGHealthComponent;
class UXFRPGInventoryComponent;
class UXFRPGEquipmentComponent;

//动态委托，用于广播技能冷却时间变化
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGenericAbilityCoolDownDelegate, FGameplayTagContainer, OutAbilityTag, float, CooldownTime);

UCLASS(config = Game)
class XFRPG_API AXFRPGCharacterBase : public ACharacter, public IAbilitySystemInterface, public IGameplayCueInterface, public IGameplayTagAssetInterface
{
	GENERATED_BODY()
public:
	AXFRPGCharacterBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
public:
	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	AXFRPGPlayerController* GetXFRPGPlayerController() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	AXFRPGPlayerState* GetXFRPGPlayerState() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	FVector GetDropItemLocation() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	FORCEINLINE UXFRPGAbilitySystemComponent* GetXFRPGAbilitySystemComponent() const { return Cast<UXFRPGAbilitySystemComponent>(GetAbilitySystemComponent()); };

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	FORCEINLINE UXFRPGHealthComponent* GetXFRPGHealthComponent() const { return HealthComponent; };

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	FORCEINLINE UXFRPGComboComponent* GetXFRPGComboComponent() const { return ComboComponent; };

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	FORCEINLINE UXFRPGInventoryComponent* GetXFRPGInventoryComponent() const { return InventoryComponent; };

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Character")
	FORCEINLINE UXFRPGEquipmentComponent* GetXFRPGEquipmentComponent() const { return EquipmentComponent; };

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const;



	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override;
	virtual bool HasMatchingGameplayTag(FGameplayTag TagToCheck) const override;
	virtual bool HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
	virtual bool HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
protected:
public:
	//客户端调用，但是服务器执行，刷新UI
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void ClientRPCFunction(FGameplayTagContainer OutAbilityTag, float CooldownTime);

	//只客户端调用，但是服务器执行
	UFUNCTION(Server, Reliable)
	void ActiveSkillByInventoryId(int32  InInventoryId);

	UFUNCTION(Server, Reliable)
	void CallServerDownLoadInfo();

	UFUNCTION(Server, Reliable)
	void SwapInventoryItem(int32 Index_i, int32 Index_j);

	UFUNCTION(Server, Reliable)
	void UndockEquipmentByID(int32 InUndockEquipmentID);

	UFUNCTION(Server, Reliable)
	void SwapEquipmentItem(int32 Index_i, int32 Index_j);

	UFUNCTION(Server, Reliable)
	void SwapFromInvToEqu(int32 InInventory_Index, int32 InEquipment_Index);

	UFUNCTION(Server, Reliable)
	void SwapFromEquToInv(int32 InEquipment_Index, int32 InInventory_Index);
public:

	//动态委托，用于广播技能冷却时间变化（蓝图绑定）
	UPROPERTY(BlueprintAssignable)
	FGenericAbilityCoolDownDelegate AbilityCoolDownDelegate;

protected:
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	virtual void OnDeathStarted(AActor* OwningActor);

	// Ends the death sequence for the character (detaches controller, destroys pawn, etc...)
	UFUNCTION()
	virtual void OnDeathFinished(AActor* OwningActor);

	void DisableMovementAndCollision();

	void DestroyDueToDeath();
	void UninitAndDestroy();

	// Called when the death sequence for the character has completed
	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "OnDeathFinished"))
	void K2_OnDeathFinished();

private:
	void InitializePlayerStateAbilitySystem();

public:
	const TMap<FGameplayTag, TSubclassOf<UXFRPGGameplayAbility>>& GetStartupAbilities() const { return AbilitiesToAdd; }
	TSubclassOf<UXFRPGGameplayAbility> GetDeathAbilityClass() const { return DeathAbilityClass; }

protected:

	//存储ability的Map,在蓝图中配置tag和ability
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "XFRPG|Ability", meta = (AllowPrivateAccess = "true"))
	TMap<FGameplayTag, TSubclassOf<UXFRPGGameplayAbility>> AbilitiesToAdd;

	//存储绑定ability的handle的map
	TMap<FGameplayTag, FGameplayAbilitySpecHandle> AbilitiesToActive;

	//存储死亡ability的类	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "XFRPG|Ability", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UXFRPGGameplayAbility> DeathAbilityClass;

	FGameplayAbilitySpecHandle DeathAbilityHandle;

protected:
	//声名ASC，引入GAS组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "XFRPG|GAS",meta= (AllowPrivateAccess = "true"))
	TObjectPtr<UXFRPGAbilitySystemComponent> AbilitySystemComponent;


	// Health attribute set used by this actor.
	//角色数值set属性集
	UPROPERTY()
	TObjectPtr<const class UXFRPGCharacterArrtibuteSet> CharacterSet;

	//连击组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "XFRPG|Character", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UXFRPGComboComponent> ComboComponent;

	//状态组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "XFRPG|Character", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UXFRPGHealthComponent> HealthComponent;

	//库存组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "XFRPG|Character", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UXFRPGInventoryComponent> InventoryComponent ;

	//装备组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "XFRPG|Character", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UXFRPGEquipmentComponent> EquipmentComponent ;


};
