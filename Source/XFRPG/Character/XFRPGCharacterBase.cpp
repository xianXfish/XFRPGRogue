#include "XFRPGCharacterBase.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"


#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGPlayerController.h"
#include "XFRPGPlayerState.h"
#include "XFRPGGameplayAbility.h"

#include "XFRPGCharacterArrtibuteSet.h"

#include "XFRPGComboComponent.h"
#include "XFRPGHealthComponent.h"
#include "XFRPGInventoryComponent.h"
#include "XFRPGEquipmentComponent.h"

AXFRPGCharacterBase::AXFRPGCharacterBase(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	// Avoid ticking characters if possible.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;


	AbilitySystemComponent = nullptr;
	CharacterSet = nullptr;


	//连击组件
	ComboComponent = CreateDefaultSubobject<UXFRPGComboComponent>(TEXT("ComboComponent"));
	ComboComponent->SetIsReplicated(false);

	//生命组件
	HealthComponent = CreateDefaultSubobject<UXFRPGHealthComponent>(TEXT("HealthComponent"));
	HealthComponent->SetIsReplicated(true);
	HealthComponent->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStarted);
	HealthComponent->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinished);

	InventoryComponent=CreateDefaultSubobject<UXFRPGInventoryComponent>(TEXT("InventoryComponent"));
	InventoryComponent->SetIsReplicated(true);

	EquipmentComponent=CreateDefaultSubobject<UXFRPGEquipmentComponent>(TEXT("EquipmentComponent"));
    EquipmentComponent->SetIsReplicated(true);
   

	NetUpdateFrequency = 100.f;
}

/**
 * 获取当前角色的玩家控制器对象
 * 
 * @return 返回转换后的 AXFRPGPlayerController 对象，如果 Controller 为空则返回 nullptr
 */
AXFRPGPlayerController* AXFRPGCharacterBase::GetXFRPGPlayerController() const
{
	return CastChecked<AXFRPGPlayerController>(Controller, ECastCheckedType::NullAllowed);
}

/**
 * 获取当前角色的玩家状态对象
 * 
 * @return 返回转换后的 AXFRPGPlayerState 对象，如果 PlayerState 为空则返回 nullptr
 */
AXFRPGPlayerState* AXFRPGCharacterBase::GetXFRPGPlayerState() const
{
	return CastChecked<AXFRPGPlayerState>(GetPlayerState(), ECastCheckedType::NullAllowed);
}

//
FVector AXFRPGCharacterBase::GetDropItemLocation() const
{
	const float CapsuleHalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
	return GetActorLocation() + (GetActorForwardVector() * 100.f) + FVector(0.f, 0.f, CapsuleHalfHeight * 0.5f);
}

/**
 * 获取当前角色的能力系统组件
 * 
 * @return 返回 AbilitySystemComponent 成员变量
 */
UAbilitySystemComponent* AXFRPGCharacterBase::GetAbilitySystemComponent() const
{
	if (const AXFRPGPlayerState* PS = GetPlayerState<AXFRPGPlayerState>())
  	{
    return PS->GetAbilitySystemComponent();
  	}
  
	return AbilitySystemComponent;
}

/**
 * 获取当前角色拥有的所有 GameplayTag
 * 
 * @param TagContainer 用于接收 GameplayTag 的容器
 */
void AXFRPGCharacterBase::GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const
{
	// 通过 AbilitySystemComponent 获取角色拥有的所有 GameplayTag
	if (const UXFRPGAbilitySystemComponent* XFRPGASC = GetXFRPGAbilitySystemComponent())
	{
		XFRPGASC->GetOwnedGameplayTags(TagContainer);
	}
}

/**
 * 检查当前角色是否拥有指定的 GameplayTag
 * 
 * @param TagToCheck 需要检查的 GameplayTag
 * @return 如果角色拥有该标签则返回 true，否则返回 false
 */
bool AXFRPGCharacterBase::HasMatchingGameplayTag(FGameplayTag TagToCheck) const
{
	// 通过 AbilitySystemComponent 检查是否拥有指定标签
	if (const UXFRPGAbilitySystemComponent* XFRPGASC = GetXFRPGAbilitySystemComponent())
	{
		return XFRPGASC->HasMatchingGameplayTag(TagToCheck);
	}

	return false;
}

/**
 * 检查当前角色是否拥有容器中所有的 GameplayTag
 * 
 * @param TagContainer 包含需要检查的 GameplayTag 的容器
 * @return 如果角色拥有容器中的所有标签则返回 true，否则返回 false
 */
bool AXFRPGCharacterBase::HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	// 通过 AbilitySystemComponent 检查是否拥有所有指定标签
	if (const UXFRPGAbilitySystemComponent* XFRPGASC = GetXFRPGAbilitySystemComponent())
	{
		return XFRPGASC->HasAllMatchingGameplayTags(TagContainer);
	}

	return false;
}

/**
 * 检查当前角色是否拥有容器中任意一个 GameplayTag
 * 
 * @param TagContainer 包含需要检查的 GameplayTag 的容器
 * @return 如果角色拥有容器中的任意一个标签则返回 true，否则返回 false
 */
bool AXFRPGCharacterBase::HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	// 通过 AbilitySystemComponent 检查是否拥有任意一个指定标签
	if (const UXFRPGAbilitySystemComponent* XFRPGASC = GetXFRPGAbilitySystemComponent())
	{
		return XFRPGASC->HasAnyMatchingGameplayTags(TagContainer);
	}

	return false;
}

//客户端监听冷却时间的RPC
void AXFRPGCharacterBase::ClientRPCFunction_Implementation(FGameplayTagContainer OutAbilityTag, float CooldownTime)
{

	//广播CD
	AbilityCoolDownDelegate.Broadcast(OutAbilityTag, CooldownTime);

}
//服务器监听技能激活的RPC
void AXFRPGCharacterBase::ActiveSkillByInventoryId_Implementation(int32 InInventoryId)
{
	if (InventoryComponent)
	{

		InventoryComponent->ActiveSkillByInventoryId(InInventoryId);

	}


}
void AXFRPGCharacterBase::CallServerDownLoadInfo_Implementation()
{
	if (InventoryComponent)
	{
		InventoryComponent->CallServerDownLoadInfo();
	}

	/*if (EquipmentComponent)
	{
		EquipmentComponent->CallServerDownLoadInfo();
	}*/


}
void AXFRPGCharacterBase::SwapInventoryItem_Implementation(int32 Index_i, int32 Index_j)
{
	if (InventoryComponent)
	{

		InventoryComponent->SwapInventoryItem(Index_i, Index_j);

	}

}

void AXFRPGCharacterBase::UndockEquipmentByID_Implementation(int32 InUndockEquipmentID)
{
	if (EquipmentComponent)
	{

		EquipmentComponent->UndockEquipmentByID(InUndockEquipmentID);

	}


}

void AXFRPGCharacterBase::SwapEquipmentItem_Implementation(int32 Index_i, int32 Index_j)
{

	if (EquipmentComponent)
	{

		EquipmentComponent->SwapEquipmentItem(Index_i, Index_j);

	}

}

void AXFRPGCharacterBase::SwapFromInvToEqu_Implementation(int32 InInventory_Index, int32 InEquipment_Index)
{

	if (EquipmentComponent)
	{

		EquipmentComponent->SwapFromInvToEqu(InInventory_Index, InEquipment_Index);

	}

}

void AXFRPGCharacterBase::SwapFromEquToInv_Implementation(int32 InEquipment_Index, int32 InInventory_Index)
{
	if (EquipmentComponent)
	{
		EquipmentComponent->SwapFromEquToInv(InEquipment_Index, InInventory_Index);
	}

}

/**
 * @brief 开始游戏时的初始化函数，处理GAS组件和能力注册，以及健康组件的初始化。
 * 
 * 该函数在角色开始游戏时调用，负责初始化Gameplay能力系统组件和健康组件。
 * 主要完成以下功能：
 * 1. 在服务器端初始化GAS组件信息
 * 2. 批量注册预定义的游戏能力
 * 3. 初始化健康组件与GAS系统的关联
 * 
 * @param 无 参数。
 * @return 无 返回值。
 */
void AXFRPGCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	InitializePlayerStateAbilitySystem();
}

void AXFRPGCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializePlayerStateAbilitySystem();
}

void AXFRPGCharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	InitializePlayerStateAbilitySystem();
}

void AXFRPGCharacterBase::InitializePlayerStateAbilitySystem()
{
	if (AXFRPGPlayerState* PS = GetXFRPGPlayerState())
	{
		PS->InitializeAbilitySystem(this);
	}
}

/**
 * @brief 结束游戏时的清理操作
 * @param EndPlayReason 结束游戏的原因类型
 * @return 无返回值
 */
void AXFRPGCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

/**
 * @brief 死亡动画开始时的回调处理
 * @param OwningActor 触发死亡的拥有者Actor
 * @return 无返回值
 */
void AXFRPGCharacterBase::OnDeathStarted(AActor* OwningActor)
{
	// 禁用角色移动控制和碰撞检测
	DisableMovementAndCollision();
}

/**
 * @brief 死亡动画结束时的回调处理
 * @param OwningActor 触发死亡的拥有者Actor
 * @return 无返回值
 */
void AXFRPGCharacterBase::OnDeathFinished(AActor* OwningActor)
{
	// 设置定时器在下一帧执行销毁操作
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::DestroyDueToDeath);
}

/**
 * @brief 禁用角色移动和碰撞的综合处理
 * @return 无返回值
 */
void AXFRPGCharacterBase::DisableMovementAndCollision()
{
	// 禁用控制器输入
	if(Controller)
	{ 
		Controller->SetIgnoreMoveInput(true);
	}

	// 获取并配置胶囊碰撞组件
	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	check(CapsuleComp);
    CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CapsuleComp->SetCollisionResponseToAllChannels(ECR_Ignore);

	// 获取并禁用移动组件
	UCharacterMovementComponent* CharMoveComp = Cast<UCharacterMovementComponent>(GetMovementComponent());
    if (CharMoveComp)
    {
        CharMoveComp->StopMovementImmediately();
        CharMoveComp->DisableMovement();
    }
}

/**
 * @brief 延迟执行角色销毁操作
 * @return 无返回值
 */
void AXFRPGCharacterBase::DestroyDueToDeath()
{
	// 触发蓝图实现的死亡完成事件
	K2_OnDeathFinished();
	// 执行销毁前的反初始化操作
	UninitAndDestroy();
}

/**
 * @brief 执行销毁前的资源清理和Actor销毁
 * @return 无返回值
 */
void AXFRPGCharacterBase::UninitAndDestroy()
{
	// 仅在权威端执行销毁逻辑
	if (GetLocalRole() == ROLE_Authority)
	{
		// 从控制器分离并设置极短生命周期
		DetachFromControllerPendingDestroy();
		SetLifeSpan(0.1f);
	}
	// 通知健康组件与能力系统解绑
	HealthComponent->UninitializeFromAbilitySystem();
	// 隐藏Actor避免视觉残留
	SetActorHiddenInGame(true);
}

