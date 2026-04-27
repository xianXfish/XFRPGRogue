#include "XFRPGGameplayAbility.h"

#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGPlayerController.h"
#include "XFRPGCharacterBase.h"

/**
 * @brief 构造函数，初始化游戏能力对象的基本配置。
 * 
 * 此构造函数用于设置能力的复制策略、实例化策略、网络执行策略和网络安全策略。
 * 
 * @param ObjectInitializer 用于初始化 UObject 子类的辅助对象。
 */
UXFRPGGameplayAbility::UXFRPGGameplayAbility(const FObjectInitializer& ObjectInitializer)
:Super(ObjectInitializer)
{

	// 设置能力不进行复制
	ReplicationPolicy = EGameplayAbilityReplicationPolicy::ReplicateNo;

	// 设置每个 Actor 实例化一个能力实例
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// 设置能力在网络中本地预测执行
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	// 设置能力可以在客户端或服务器上安全执行
	NetSecurityPolicy = EGameplayAbilityNetSecurityPolicy::ClientOrServer;


}

/**
 * @brief 从当前 Actor 信息中获取自定义能力系统组件。
 * 
 * 该函数尝试将当前 Actor 信息中的 AbilitySystemComponent 转换为 UXFRPGAbilitySystemComponent 类型。
 * 
 * @return 返回转换后的 UXFRPGAbilitySystemComponent 指针，如果失败则返回 nullptr。
 */
UXFRPGAbilitySystemComponent* UXFRPGGameplayAbility::GetXFRPGAbilitySystemComponentFromActorInfo() const
{
	return (CurrentActorInfo ? Cast<UXFRPGAbilitySystemComponent>(CurrentActorInfo->AbilitySystemComponent.Get()) : nullptr);
}

/**
 * @brief 从当前 Actor 信息中获取自定义玩家控制器。
 * 
 * 该函数尝试将当前 Actor 信息中的 PlayerController 转换为 AXFRPGPlayerController 类型。
 * 
 * @return 返回转换后的 AXFRPGPlayerController 指针，如果失败则返回 nullptr。
 */
AXFRPGPlayerController* UXFRPGGameplayAbility::GetXFRPGPlayerControllerFromActorInfo() const
{
	return (CurrentActorInfo ? Cast<AXFRPGPlayerController>(CurrentActorInfo->PlayerController.Get()) : nullptr);
}

/**
 * @brief 从当前 Actor 信息中获取控制器。
 * 
 * 该函数首先尝试直接从 Actor 信息中获取 PlayerController。
 * 如果失败，则沿着 Owner 链向上查找 Controller 或 Pawn，并从中获取 Controller。
 * 
 * @return 返回找到的 AController 指针，如果未找到则返回 nullptr。
 */
AController* UXFRPGGameplayAbility::GetControllerFromActorInfo() const
{
	if (CurrentActorInfo)
	{
		if (AController* PC = CurrentActorInfo->PlayerController.Get())
		{
			return PC;
		}


		// 沿着 Owner 链向上查找 Controller 或 Pawn
		AActor* TestActor = CurrentActorInfo->OwnerActor.Get();
		while (TestActor)
		{
			if (AController* C = Cast<AController>(TestActor))
			{
				return C;
			}

			if (APawn* Pawn = Cast<APawn>(TestActor))
			{
				return Pawn->GetController();
			}

			TestActor = TestActor->GetOwner();
		}


	}

	return nullptr;
}

/**
 * @brief 从当前 Actor 信息中获取自定义角色基类。
 * 
 * 该函数尝试将当前 Actor 信息中的 AvatarActor 转换为 AXFRPGCharacterBase 类型。
 * 
 * @return 返回转换后的 AXFRPGCharacterBase 指针，如果失败则返回 nullptr。
 */
AXFRPGCharacterBase* UXFRPGGameplayAbility::GetXFRPGCharacterFromActorInfo() const
{
	return (CurrentActorInfo ? Cast<AXFRPGCharacterBase>(CurrentActorInfo->AvatarActor.Get()) : nullptr);
}