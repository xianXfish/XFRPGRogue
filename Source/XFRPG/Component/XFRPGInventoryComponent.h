#pragma once

#include "CoreMinimal.h"

#include "XFRPGItem.h"

#include "Components/GameFrameworkComponent.h"
#include "XFRPGComponentBase.h"
#include "Net/UnrealNetwork.h"

#include "XFRPGInventoryComponent.generated.h"



class AXFRPGCharacterBase;
class UXFRPGAbilitySystemComponent;
class UXFRPGItem;
class AActor;

USTRUCT(BlueprintType)
struct  FXFRPGInventoryItem
{
	GENERATED_USTRUCT_BODY()

public:
	FXFRPGInventoryItem();


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RPGInventoryItem)
	TSubclassOf<UXFRPGItem> RPGItem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RPGInventoryItem)
	int32 ItemCount;

	bool IsValid() const;

	void ResetSelf();
	// 辅助：获取默认对象指针（可能为 nullptr）
	UXFRPGItem* GetItemDefaultObject() const;
};

//声名c++委托
DECLARE_DELEGATE_OneParam(FOnInventoryItemChangedNative, const TArray<FXFRPGInventoryItem>&);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class XFRPG_API UXFRPGInventoryComponent : public UXFRPGComponentBase
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UXFRPGInventoryComponent(const FObjectInitializer& ObjectInitializer);

	//给UI绑定的代理
	//仓库的代理
	FOnInventoryItemChangedNative OnInventoryItemChanged;

	UFUNCTION()
	void OnRep_InventoryItems();

protected:

	// Called when the game starts
	virtual void BeginPlay() override;

public:

	void ActiveSkillByInventoryId(int32  InInventoryId);

	void CallServerDownLoadInfo();

	//仅供内部使用
	//通知UI刷新界面
	//为什么会有参数 因为是RPC需要同步,如果在方法体内执行内,拖取的数据是客户端的
	UFUNCTION(Client, Reliable)
	void InventoryItemChanged(const TArray<FXFRPGInventoryItem>& InInventoryItems);

	UFUNCTION(Server, Reliable)
	void Server_SpawnDroppedItem(int32 InInventoryId);

	UFUNCTION(Client, Reliable)
	void Client_UpdateInventoryUI(const TArray<FXFRPGInventoryItem>& InInventoryItems);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnItemDropped(int32 InInventoryId, FVector_NetQuantize Location, TSubclassOf<AActor> DroppedActorClass);


	UFUNCTION(BlueprintCallable, Category = Inventory)
	bool AddInventoryItem(FXFRPGInventoryItem NewItem);

	UFUNCTION(BlueprintPure, Category = Inventory)
	bool HasThisInventoryItem(FXFRPGInventoryItem NewItem);

	//添加到制定位置
	UFUNCTION(BlueprintCallable, Category = Inventory)
	bool ReplaceInventoryItem(FXFRPGInventoryItem NewItem, int32 InReplace_ID);

	UFUNCTION(BlueprintCallable, Category = Inventory)
	void RemoveInventoryItem(int32 Index_Remove);

	UFUNCTION(BlueprintCallable, Category = Inventory)
	void RemoveInventoryItemNyItem(FXFRPGInventoryItem NewItem);

	UFUNCTION(BlueprintCallable, Category = Inventory)
	void SwapInventoryItem(int32 Index_i, int32 Index_j);

	//获取制定仓库指定栏位的物品
	UFUNCTION(BlueprintCallable, Category = Inventory)
	UXFRPGItem* GetInventoryItemByID(int32 i);

	//获取指定栏位的物品
	UFUNCTION(BlueprintCallable, Category = Inventory)
	FXFRPGInventoryItem GetInventoryItemInfoByID(int32 i);





protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_InventoryItems, Category = Inventory)
	TArray<FXFRPGInventoryItem> InventoryItems;

	FORCEINLINE bool HasAuthority() const
	{
		const AActor* Owner = GetOwner();
		return Owner && Owner->HasAuthority();
	}

	UPROPERTY(EditDefaultsOnly, Category = Inventory)
	float DropMinInterval = 0.2f;

	double LastDropTime = -1.0;

	TMap<TSubclassOf<AActor>, TArray<TWeakObjectPtr<AActor>>> DroppedActorPool;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;



};

