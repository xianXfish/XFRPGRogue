#include "XFRPGGameplayAbility_Jump.h"

#include "XFRPGCharacterBase.h"

UXFRPGGameplayAbility_Jump::UXFRPGGameplayAbility_Jump(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{

	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

}

bool UXFRPGGameplayAbility_Jump::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		return false;
	}

	const AXFRPGCharacterBase* XFRPGCharacter = Cast<AXFRPGCharacterBase>(ActorInfo->AvatarActor.Get());

	if (!XFRPGCharacter || !XFRPGCharacter->CanJump())
	{
		return false;

	}


	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}


	return true;
}

void UXFRPGGameplayAbility_Jump::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// Stop jumping in case the ability blueprint doesn't call it.
	CharacterJumpStop();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

/**
 * @brief 开始角色跳跃操作
 * 
 * 该函数处理角色跳跃的启动逻辑。首先获取角色对象，然后检查角色是否由本地控制器控制
 * 且当前没有按下跳跃键。如果条件满足，则让角色取消蹲下状态并执行跳跃动作。
 * 
 * @note 该函数不接受任何参数，无返回值
 */
void UXFRPGGameplayAbility_Jump::CharacterJumpStart()
{
	// 获取角色对象并检查是否可以开始跳跃
	if (AXFRPGCharacterBase* XFRPGCharacter = GetXFRPGCharacterFromActorInfo())
	{
		// 只有当角色由本地控制器控制且未按下跳跃键时才执行跳跃
		if (XFRPGCharacter->IsLocallyControlled() && !XFRPGCharacter->bPressedJump)
		{
			// 取消蹲下状态并执行跳跃
			XFRPGCharacter->UnCrouch();
			XFRPGCharacter->Jump();
		}
	}

}

/**
 * @brief 停止角色跳跃操作
 * 
 * 该函数处理角色跳跃的停止逻辑。获取角色对象后，检查角色是否由本地控制器控制
 * 且当前正在按下跳跃键。如果条件满足，则停止角色的跳跃动作。
 * 
 * @note 该函数不接受任何参数，无返回值
 */
void UXFRPGGameplayAbility_Jump::CharacterJumpStop()
{

	// 获取角色对象并检查是否可以停止跳跃
	if (AXFRPGCharacterBase* XFRPGCharacter = GetXFRPGCharacterFromActorInfo())
	{
		// 只有当角色由本地控制器控制且正在按下跳跃键时才停止跳跃
		if (XFRPGCharacter->IsLocallyControlled() && XFRPGCharacter->bPressedJump)
		{
			// 停止跳跃动作
			XFRPGCharacter->StopJumping();
		}
	}

}
