#pragma once


#include "CoreMinimal.h"

#include "XFRPGItem.h"
#include "XFRPGComponentBase.h"

#include  "GameplayEffectTypes.h"

#include "XFRPGEquipmentComponent.generated.h"

class AXFRPGCharacterBase;
class UXFRPGAbilitySystemComponent;
class UXFRPGItem;
class UXFRPGEquipment;


USTRUCT(BlueprintType)
struct  FXFRPGEquipmentItem
{
	GENERATED_USTRUCT_BODY()

public:
	FXFRPGEquipmentItem();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RPGInventoryItem)
	TSubclassOf <UXFRPGEquipment> RPGEquimentItemPointer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RPGInventoryItem)
	FActiveGameplayEffectHandle ActiveEquipmentEffectHandle;

	UXFRPGEquipment* GetEquipmentDefaultObject() const; 

	bool IsValid() const;

	void ResetSelf();

};

DECLARE_DELEGATE_OneParam(FOnEquipmentItemChangedNative, const TArray<FXFRPGEquipmentItem>&);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class XFRPG_API UXFRPGEquipmentComponent : public UXFRPGComponentBase
{
	GENERATED_BODY()

public: 

    UXFRPGEquipmentComponent(const FObjectInitializer& ObjectInitializer);
	
	//声名委托，在
	FOnEquipmentItemChangedNative OnEquipmentItemChanged;

	UFUNCTION()
	void OnRep_EquipmentItems();

	//通过服务器更新客户端信息
	void CallServerDownLoadInfo();

protected:

	// Called when the game starts
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool AddEquipmentItem(const FXFRPGEquipmentItem& NewEquipmentItem);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void UndockEquipmentByID(int32 InUndockEquipmentID);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool RemoveEquipmentItemByID(int32 InRemoveEquipmentID);
	//添加到制定位置
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool ReplaceEquipmentItem(FXFRPGEquipmentItem NewEquipmentItem, int32 InReplace_ID);

	UFUNCTION(BlueprintCallable, Category = Inventory)
	void SwapEquipmentItem(int32 Index_i, int32 Index_j);

	UFUNCTION(BlueprintCallable, Category = Inventory)
	void SwapFromInvToEqu(int32 InInventory_Index, int32 InEquipment_Index);

	UFUNCTION(BlueprintCallable, Category = Inventory)
	void SwapFromEquToInv(int32 InEquipment_Index, int32 InInventory_Index);

	//通知UI刷新界面
	UFUNCTION(Client, Reliable)
	void EquipmentItemChanged(const TArray<FXFRPGEquipmentItem>& InEquipmentItems);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_EquipmentItems, Category = Inventory)
	TArray<FXFRPGEquipmentItem> EquipmentItems;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

};

 