#include "XFRPGInventoryComponent.h"

#include "Net/UnrealNetwork.h"

#include "XFRPGPotion.h"
#include "XFRPGEquipment.h"

#include "AbilitySystemComponent.h"
#include "XFRPGGameplayAbility.h"
#include "XFRPGCharacterBase.h"

#include "XFRPGEquipmentComponent.h"
#include "XFRPGAssetManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Engine/EngineTypes.h"
#include "Components/PrimitiveComponent.h"

FXFRPGInventoryItem::FXFRPGInventoryItem()
	: RPGItem(nullptr)
	, ItemCount(0)
{
}

UXFRPGItem* FXFRPGInventoryItem::GetItemDefaultObject() const
{
	return RPGItem ? Cast<UXFRPGItem>(RPGItem->GetDefaultObject()) : nullptr;
}

bool FXFRPGInventoryItem::IsValid() const
{
	UXFRPGItem* DefaultObj = GetItemDefaultObject();
	return (DefaultObj != nullptr && ItemCount > 0);
}

void FXFRPGInventoryItem::ResetSelf()
{
	RPGItem = nullptr;
	ItemCount = 0;
}

UXFRPGInventoryComponent::UXFRPGInventoryComponent(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{

// 禁用主组件的自动tick功能，避免不必要的性能开销
PrimaryComponentTick.bCanEverTick = false;

// 为库存物品数组预留30个默认槽位，确保初始容量满足需求
InventoryItems.AddDefaulted(30);

// 设置该组件默认为可复制状态，使其在网络环境中能够同步数据
SetIsReplicatedByDefault(true);


}

//执行代理（ 刷新UI）
void UXFRPGInventoryComponent::OnRep_InventoryItems()
{

	OnInventoryItemChanged.ExecuteIfBound(InventoryItems);
}

void UXFRPGInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UXFRPGInventoryComponent::ActiveSkillByInventoryId(int32 InInventoryId)
{
	if (InventoryItems[InInventoryId].IsValid())
	{

		// 获取物品类的默认对象（CDO）
		UXFRPGItem* ItemCDO = InventoryItems[InInventoryId].GetItemDefaultObject();
		if (!ItemCDO)
		{
			return;
		}
		// 尝试将物品转换为药水类型并处理

		if (UXFRPGPotion* InPotion = Cast<UXFRPGPotion>(ItemCDO))
		{
			// 获取角色的能力系统组件
			UAbilitySystemComponent* AbilitySystemComponent = Cast<AXFRPGCharacterBase>(GetOwner())->GetAbilitySystemComponent();

			// 获取药水授予的游戏能力实例
			UXFRPGGameplayAbility* InGA = Cast<UXFRPGGameplayAbility>(InPotion->GrantedAbility->GetDefaultObject());

			// 授予能力并获取能力句柄
			FGameplayAbilitySpecHandle  Handle = AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(InGA));

			// 尝试激活指定的能力
			AbilitySystemComponent->TryActivateAbility(Handle);

			// 设置能力在结束时自动移除
		}
		else if (UXFRPGEquipment* InEquipment = Cast<UXFRPGEquipment>(ItemCDO))
		{
			UXFRPGEquipmentComponent* EquipmentComponent =
				Cast<UXFRPGEquipmentComponent>(GetOwner()->FindComponentByClass(UXFRPGEquipmentComponent::StaticClass()));


			//通知服务器装备装备
			FXFRPGEquipmentItem InEquipmentItem;
			InEquipmentItem.RPGEquimentItemPointer = InEquipment->GetClass();

			//通知装备组件装备一个装备
			if (EquipmentComponent)
			{
				bool bAddEquipment = EquipmentComponent->AddEquipmentItem(InEquipmentItem);
				if (bAddEquipment)
				{
					RemoveInventoryItem(InInventoryId);

				}

			}


		}
	}
}

void UXFRPGInventoryComponent::CallServerDownLoadInfo()
{
	//执行客户端RPC函数，刷新UI
	InventoryItemChanged(InventoryItems);
} 

//在服务器执行
void UXFRPGInventoryComponent::InventoryItemChanged_Implementation(const TArray<FXFRPGInventoryItem>& InInventoryItems)
{
	//执行代理，刷新UI
	OnInventoryItemChanged.ExecuteIfBound(InventoryItems);
}

// 添加库存物品
bool UXFRPGInventoryComponent::AddInventoryItem(FXFRPGInventoryItem NewItem)
{
	//只在服务器操作数据
	if (HasAuthority())
	{

		if (!NewItem.IsValid())
		{
			UE_LOG(LogTemp, Warning, TEXT("AddInventoryItem: Failed trying to add null item!"));
			return false;

		}

		//找一找 原先的仓库有没有
		bool bFind = false;
		for (size_t i = 0; i < InventoryItems.Num(); i++)
		{
			if (InventoryItems[i].RPGItem == NewItem.RPGItem)
			{
				//获取默认object
				UXFRPGItem* ItemDefaultObj = InventoryItems[i].GetItemDefaultObject();
				if (ItemDefaultObj&&ItemDefaultObj->MaxCount > 1)
				{

					int32 Current = InventoryItems[i].ItemCount;
					int32 Space = ItemDefaultObj->MaxCount - Current;
					if (Space <= 0)
					{
						// 当前槽已满，尝试下一个槽
						continue;
					}

					int32 ToAdd = FMath::Min(Space, NewItem.ItemCount);
					InventoryItems[i].ItemCount = Current + ToAdd;
					NewItem.ItemCount -= ToAdd;

					if (NewItem.ItemCount <= 0)
					{
						return true;
					}
				}
			}

		}

		//去找一下有米有空的位置
		for (size_t i = 0; i < InventoryItems.Num(); i++)
		{
			if (!InventoryItems[i].IsValid())
			{
				InventoryItems[i] = NewItem;
				return true;
			}
		}


	}
	//	仓库满了
	return false;
}

//
bool UXFRPGInventoryComponent::HasThisInventoryItem(FXFRPGInventoryItem NewItem)
{
	for (size_t i = 0; i < InventoryItems.Num(); i++)
	{
		if (InventoryItems[i].RPGItem == NewItem.RPGItem && InventoryItems[i].ItemCount == NewItem.ItemCount)
		{
			return true;

		}
	}
	return false;
}

bool UXFRPGInventoryComponent::ReplaceInventoryItem(FXFRPGInventoryItem NewItem, int32 InReplace_ID)
{
	if (HasAuthority())
	{
		InventoryItems[InReplace_ID] = NewItem;

		return true;
	}

	return false;
}

void UXFRPGInventoryComponent::RemoveInventoryItem(int32 Index_Remove)
{
	if (HasAuthority())
	{

		InventoryItems[Index_Remove].ResetSelf();


	}
}

void UXFRPGInventoryComponent::RemoveInventoryItemNyItem(FXFRPGInventoryItem NewItem)
{

	if (HasAuthority())
	{
		for (size_t i = 0; i < InventoryItems.Num(); i++)
		{
			if (InventoryItems[i].RPGItem == NewItem.RPGItem)
			{
				//减去目标数量
				InventoryItems[i].ItemCount -= NewItem.ItemCount;

				if (InventoryItems[i].ItemCount < 0)
				{
					InventoryItems[i].ResetSelf();
				}
				break;
			}

		}
	}
}


void UXFRPGInventoryComponent::SwapInventoryItem(int32 Index_i, int32 Index_j)
{

	if (HasAuthority())
	{
		InventoryItems.Swap(Index_i, Index_j);
	}

}

UXFRPGItem* UXFRPGInventoryComponent::GetInventoryItemByID(int32 i)
{
	if (!InventoryItems[i].IsValid())
	{
		return nullptr;
	}



	return InventoryItems[i].GetItemDefaultObject();
}

FXFRPGInventoryItem UXFRPGInventoryComponent::GetInventoryItemInfoByID(int32 i)
{
	return InventoryItems[i];
}

void UXFRPGInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UXFRPGInventoryComponent, InventoryItems);
}

static AActor* AcquirePooledActor(UWorld* World, TMap<TSubclassOf<AActor>, TArray<TWeakObjectPtr<AActor>>>& Pool, TSubclassOf<AActor> Class)
{
    TArray<TWeakObjectPtr<AActor>>& List = Pool.FindOrAdd(Class);
    for (int32 i = List.Num() - 1; i >= 0; --i)
    {
        if (AActor* A = List[i].Get())
        {
            if (!IsValid(A) || A->IsActorBeingDestroyed())
            {
                List.RemoveAt(i);
                continue;
            }
            if (A->IsHidden())
            {
                A->SetActorHiddenInGame(false);
                A->SetActorEnableCollision(true);
                return A;
            }
        }
        else
        {
            List.RemoveAt(i);
        }
    }
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    AActor* NewA = World->SpawnActor<AActor>(Class, FTransform::Identity, Params);
    if (NewA)
    {
        NewA->SetReplicates(true);
    }
    return NewA;
}

void UXFRPGInventoryComponent::Server_SpawnDroppedItem_Implementation(int32 InInventoryId)
{
    if (!HasAuthority())
    {
        return;
    }
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }
    const double Now = World->GetTimeSeconds();
    if ((Now - LastDropTime) < DropMinInterval)
    {
        Client_UpdateInventoryUI(InventoryItems);
        return;
    }
    LastDropTime = Now;

    if (InInventoryId < 0 || InInventoryId >= InventoryItems.Num())
    {
        Client_UpdateInventoryUI(InventoryItems);
        return;
    }
    FXFRPGInventoryItem ItemInfo = InventoryItems[InInventoryId];
    if (!ItemInfo.IsValid())
    {
        Client_UpdateInventoryUI(InventoryItems);
        return;
    }

    AXFRPGCharacterBase* OwnerChar = Cast<AXFRPGCharacterBase>(GetOwner());
    if (!OwnerChar)
    {
        Client_UpdateInventoryUI(InventoryItems);
        return;
    }

    FVector DropLoc = OwnerChar->GetDropItemLocation();

    TSubclassOf<AActor> DroppedClass = nullptr;
    if (UXFRPGEquipment* Eq = Cast<UXFRPGEquipment>(ItemInfo.GetItemDefaultObject()))
    {
        DroppedClass = UXFRPGAssetManager::GetSubclass<AActor>(Eq->DroppedActorClass, true);
    }

    if (!DroppedClass)
    {
        Client_UpdateInventoryUI(InventoryItems);
        return;
    }

    FCollisionShape Shape = FCollisionShape::MakeSphere(30.f);
    FHitResult Hit;
    bool bBlocked = World->SweepSingleByChannel(Hit, DropLoc, DropLoc, FQuat::Identity, ECC_WorldStatic, Shape);
    if (bBlocked)
    {
        DropLoc = Hit.Location + Hit.Normal * 30.f;
    }

    AActor* Dropped = AcquirePooledActor(World, DroppedActorPool, DroppedClass);
    if (!Dropped)
    {
        Client_UpdateInventoryUI(InventoryItems);
        return;
    }
    Dropped->SetActorLocation(DropLoc);
    Dropped->SetActorHiddenInGame(false);
    Dropped->SetActorEnableCollision(true);
    if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Dropped->GetRootComponent()))
    {
        Prim->SetSimulatePhysics(true);
        float Strength = 300.f;
        if (UXFRPGEquipment* EqCfg = Cast<UXFRPGEquipment>(ItemInfo.GetItemDefaultObject()))
        {
            Strength = EqCfg->DropImpulseStrength;
            if (EqCfg->DropCollisionProfileName != NAME_None)
            {
                Prim->SetCollisionProfileName(EqCfg->DropCollisionProfileName);
            }
        }
        Prim->AddImpulse(OwnerChar->GetActorForwardVector() * Strength, NAME_None, true);
    }

    RemoveInventoryItem(InInventoryId);
    Multicast_OnItemDropped(InInventoryId, DropLoc, DroppedClass);
}

void UXFRPGInventoryComponent::Client_UpdateInventoryUI_Implementation(const TArray<FXFRPGInventoryItem>& InInventoryItems)
{
    OnInventoryItemChanged.ExecuteIfBound(InInventoryItems);
}

void UXFRPGInventoryComponent::Multicast_OnItemDropped_Implementation(int32 InInventoryId, FVector_NetQuantize Location, TSubclassOf<AActor> DroppedActorClass)
{
    OnInventoryItemChanged.ExecuteIfBound(InventoryItems);
}
