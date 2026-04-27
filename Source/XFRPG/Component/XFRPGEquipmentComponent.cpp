#include "XFRPGEquipmentComponent.h"

#include "XFRPGPotion.h"
#include "XFRPGEquipment.h"
#include "Net/UnrealNetwork.h"
#include "AbilitySystemComponent.h"
#include "XFRPGCharacterBase.h"
#include "XFRPGGameplayAbility.h"
#include "XFRPGInventoryComponent.h"
FXFRPGEquipmentItem::FXFRPGEquipmentItem()
:RPGEquimentItemPointer(nullptr)
{

}

UXFRPGEquipment* FXFRPGEquipmentItem::GetEquipmentDefaultObject() const
{
	return RPGEquimentItemPointer ? Cast<UXFRPGEquipment>(RPGEquimentItemPointer->GetDefaultObject()) : nullptr;
}

bool FXFRPGEquipmentItem::IsValid() const
{

	if (GetEquipmentDefaultObject())
	{
		return true;
	}

	return false;

}

void FXFRPGEquipmentItem::ResetSelf()
{

	ActiveEquipmentEffectHandle.Invalidate();
	RPGEquimentItemPointer=nullptr;

}

UXFRPGEquipmentComponent::UXFRPGEquipmentComponent(const FObjectInitializer& ObjectInitializer)
:Super(ObjectInitializer)
{

	PrimaryComponentTick.bCanEverTick = false;

	EquipmentItems.AddDefaulted(6);

	SetIsReplicatedByDefault(true);

}

void UXFRPGEquipmentComponent::OnRep_EquipmentItems()
{
	//执行委托	
	//当装备数组发生改变，则执行回调（一般为修改UI刷新）
	OnEquipmentItemChanged.ExecuteIfBound(EquipmentItems);

}

void UXFRPGEquipmentComponent::CallServerDownLoadInfo()
{
	//执行客户端可靠函数修改客户端UI
	//执行委托
	EquipmentItemChanged(EquipmentItems);
}

void UXFRPGEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UXFRPGEquipmentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

}

bool UXFRPGEquipmentComponent::AddEquipmentItem(const FXFRPGEquipmentItem& NewEquipmentItem)
{
	//获取ASC组件（用于创建GE实例）
	UAbilitySystemComponent* AbilitySystemComponent = Cast<AXFRPGCharacterBase>(GetOwner())->GetAbilitySystemComponent();
	if (HasAuthority())
	{
		if (!NewEquipmentItem.IsValid())
		{
		UE_LOG(LogTemp, Error, TEXT("UXFRPGEquipmentComponent::AddEquipmentItem: Invalid NewItem"));
		return false;
		}
		
		for (int32 i = 0; i < EquipmentItems.Num(); i++)
		{
			if (!EquipmentItems[i].IsValid())
			{
				EquipmentItems[i] = NewEquipmentItem;

				
				const FGameplayEffectSpecHandle NewHandle =
					AbilitySystemComponent->MakeOutgoingSpec(EquipmentItems[i].GetEquipmentDefaultObject()->GameplayEffectClass,
						1,
						AbilitySystemComponent->MakeEffectContext());

				//应用GE存储激活的效果
				EquipmentItems[i].ActiveEquipmentEffectHandle = AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*NewHandle.Data);

				//EquipmentItemChanged(EquipmentItems);

				return true;

			}
		}

	}
	return false;

}

void UXFRPGEquipmentComponent::UndockEquipmentByID(int32 InUndockEquipmentID)
{
	if (HasAuthority())
	{
		UXFRPGInventoryComponent* InventoryComponent = GetOwner()->FindComponentByClass<UXFRPGInventoryComponent>();

		if (EquipmentItems[InUndockEquipmentID].IsValid())
		{
			//获取要移除的装备的指针
			FXFRPGEquipmentItem* UndockEquipment = &EquipmentItems[InUndockEquipmentID];

			//2.尝试添加到仓库组件
			FXFRPGInventoryItem AddInventoryItem;

			AddInventoryItem.RPGItem = UndockEquipment->RPGEquimentItemPointer;
			AddInventoryItem.ItemCount = 1;

			if (InventoryComponent->AddInventoryItem(AddInventoryItem))
			{
				//3.添加成功了,移除自己
				RemoveEquipmentItemByID(InUndockEquipmentID);


			}			

		}
	}

}

bool UXFRPGEquipmentComponent::RemoveEquipmentItemByID(int32 InRemoveEquipmentID)
{
	if (!EquipmentItems.IsValidIndex(InRemoveEquipmentID))
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveEquipmentItemByID: Invalid index %d"), InRemoveEquipmentID);
		return false;
	}

	FXFRPGEquipmentItem& UndockEquipment = EquipmentItems[InRemoveEquipmentID];
	if (!UndockEquipment.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveEquipmentItemByID: Equipment at index %d invalid"), InRemoveEquipmentID);
		return false;
	}

	AXFRPGCharacterBase* Character = Cast<AXFRPGCharacterBase>(GetOwner());
	if (!Character)
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveEquipmentItemByID: Owner cast failed"));
		return false;
	}

	UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
	if (!AbilitySystemComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveEquipmentItemByID: AbilitySystemComponent is nullptr"));
		return false;
	}

	if (!UndockEquipment.ActiveEquipmentEffectHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveEquipmentItemByID: Effect handle invalid"));
		return false;
	}

	const bool bRemoveGameplayEffect = AbilitySystemComponent->RemoveActiveGameplayEffect(UndockEquipment.ActiveEquipmentEffectHandle);

	if (bRemoveGameplayEffect)
	{
		UndockEquipment.ResetSelf();
		UE_LOG(LogTemp, Log, TEXT("RemoveEquipmentItemByID: Effect removed and equipment reset"));
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveEquipmentItemByID: Failed to remove effect"));
	}

	return false;
}




bool UXFRPGEquipmentComponent::ReplaceEquipmentItem(FXFRPGEquipmentItem NewEquipmentItem, int32 InReplace_ID)
{
	AXFRPGCharacterBase* Character = Cast<AXFRPGCharacterBase>(GetOwner());

	UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();


	if (HasAuthority())
	{
		//UE_LOG(LogTemp, Warning, TEXT("ReplaceInventoryItem: No authority"));

		if (!NewEquipmentItem.IsValid())
		{
			return RemoveEquipmentItemByID(InReplace_ID);
		}
		if (!EquipmentItems.IsValidIndex(InReplace_ID))
		{
			UE_LOG(LogTemp, Error, TEXT("ReplaceInventoryItem: Invalid EquipmentItems index %d"), InReplace_ID);
			return false;
		}


		RemoveEquipmentItemByID(InReplace_ID);
		
			EquipmentItems[InReplace_ID] = NewEquipmentItem;
			const FGameplayEffectSpecHandle NewHandle =
				AbilitySystemComponent->MakeOutgoingSpec(
					EquipmentItems[InReplace_ID].GetEquipmentDefaultObject()->GameplayEffectClass,
					1,
					AbilitySystemComponent->MakeEffectContext());

			if (!NewHandle.IsValid())
			{
				UE_LOG(LogTemp, Error, TEXT("ReplaceInventoryItem: Failed to create GameplayEffectSpec"));
				return false;
			}

			EquipmentItems[InReplace_ID].ActiveEquipmentEffectHandle = AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*NewHandle.Data);
			
			return true;
		
	}
	return false;
}

void UXFRPGEquipmentComponent::SwapEquipmentItem(int32 Index_i, int32 Index_j)
{
	if (Index_i < EquipmentItems.Num() && Index_j < EquipmentItems.Num()&&Index_i!=Index_j&& Index_i>INDEX_NONE&& Index_j>INDEX_NONE)
	{
			EquipmentItems.Swap(Index_i, Index_j);
			//通知客户端更新
			EquipmentItemChanged(EquipmentItems);
	}

}

void UXFRPGEquipmentComponent::SwapFromInvToEqu(int32 InInventory_Index, int32 InEquipment_Index)
{
	//获取仓库组件方便交互
	UXFRPGInventoryComponent* InventoryComponent =Cast<UXFRPGInventoryComponent>(GetOwner()->FindComponentByClass(UXFRPGInventoryComponent::StaticClass()));
	UAbilitySystemComponent* AbilitySystemComponent =Cast<AXFRPGCharacterBase>(GetOwner())->GetAbilitySystemComponent();
	//获取要交换的仓库物品
	if (UXFRPGItem* InInventoryRPGItem = InventoryComponent->GetInventoryItemByID(InInventory_Index))
	{
		if (Cast<UXFRPGEquipment>(InInventoryRPGItem))
		{
            FXFRPGEquipmentItem NewEquipmentItem;
			FXFRPGInventoryItem NewInventoryItem;

			NewEquipmentItem.RPGEquimentItemPointer = Cast<UXFRPGEquipment>(InInventoryRPGItem)->GetClass();

			NewInventoryItem.RPGItem=EquipmentItems[InEquipment_Index].RPGEquimentItemPointer;
			NewInventoryItem.ItemCount = 1;

			ReplaceEquipmentItem(NewEquipmentItem, InEquipment_Index);
			InventoryComponent->ReplaceInventoryItem(NewInventoryItem, InInventory_Index);
            //刷新仓库和背包
			CallServerDownLoadInfo();
			InventoryComponent->CallServerDownLoadInfo();

		}
		else
		{
			return;
		}
	}

}

void UXFRPGEquipmentComponent::SwapFromEquToInv(int32 InEquipment_Index, int32 InInventory_Index)
{
	UXFRPGInventoryComponent* InventoryComponent = Cast<UXFRPGInventoryComponent>(GetOwner()->FindComponentByClass(UXFRPGInventoryComponent::StaticClass()));
	UAbilitySystemComponent* AbilitySystemComponent = Cast<AXFRPGCharacterBase>(GetOwner())->GetAbilitySystemComponent();

	FXFRPGEquipmentItem NewEquipmentItem;
	FXFRPGInventoryItem NewInventoryItem;
	bool Equip = false;
	//
	if (UXFRPGItem* InInventoryRPGItem = InventoryComponent->GetInventoryItemByID(InInventory_Index))
	{
		if (Cast<UXFRPGPotion>(InInventoryRPGItem))
		{
			return;
		}

		if (Cast<UXFRPGEquipment>(InInventoryRPGItem))
		{
			NewEquipmentItem.RPGEquimentItemPointer = Cast<UXFRPGEquipment>(InInventoryRPGItem)->GetClass();
			Equip = true;
		}
		else
		{
			NewEquipmentItem.RPGEquimentItemPointer = nullptr;
		}
	}
	else
	{
		NewEquipmentItem.RPGEquimentItemPointer = nullptr;
	}

	NewInventoryItem.RPGItem = (EquipmentItems[InEquipment_Index].RPGEquimentItemPointer);
	NewInventoryItem.ItemCount = 1;
	ReplaceEquipmentItem(NewEquipmentItem, InEquipment_Index);

	InventoryComponent->ReplaceInventoryItem(NewInventoryItem, InInventory_Index);
	//g	刷新仓库和装备
	CallServerDownLoadInfo();
	InventoryComponent->CallServerDownLoadInfo();

}

void UXFRPGEquipmentComponent::EquipmentItemChanged_Implementation(const TArray<FXFRPGEquipmentItem>& InEquipmentItems)
{
	//执行委托
	//执行回调通知UI修改
	OnEquipmentItemChanged.ExecuteIfBound(InEquipmentItems);

}

void UXFRPGEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//注册需要复制的属性
	DOREPLIFETIME(UXFRPGEquipmentComponent, EquipmentItems);

}
