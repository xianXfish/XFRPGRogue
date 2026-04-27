#include "XFRPGGameplayAbility_Death.h"
#include "XFRPGGameplayAbility.h"
#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGHealthComponent.h"
#include "XFRPGGameplayTag.h"
#include "XFRPGLogChannels.h"

/**
 * 构造函数：初始化死亡能力实例的默认配置。
 * 设置能力实例化策略为每个角色实例化一次，网络执行策略为服务器初始化，
 * 并配置自动启动死亡标志。在类默认对象(CDO)中注册死亡事件触发标签。
 *
 * @param ObjectInitializer 对象初始化器，用于构造时配置对象属性
 */
UXFRPGGameplayAbility_Death::UXFRPGGameplayAbility_Death(const FObjectInitializer& ObjectInitializer)
{
	// 每个角色实例化一次该能力（而不是所有角色共享一个实例）
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// 该能力由服务器发起执行（Server Initiated）客户端被动同步。
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;

	// 默认自动启动死亡流程
	bAutoStartDeath = true;

	// 如果当前是类默认对象（CDO），则注册触发条件
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		// 定义一个触发数据结构
		FAbilityTriggerData TriggerData;
		// 触发标签为“死亡事件”
		TriggerData.TriggerTag = XFRPGGameplayTags::GameplayEvent_Death;
		// 触发来源为 GameplayEvent（即收到该事件时激活能力）
		TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
		// 添加到能力触发器列表
		AbilityTriggers.Add(TriggerData);
	}
}


/**
 * 激活死亡能力时执行的核心逻辑。
 * 取消角色当前所有可取消能力（排除标记为"SurvivesDeath"的能力），
 * 设置能力不可取消，并根据配置自动触发死亡流程。
 * 
 * @param Handle 能力规格句柄，标识当前激活的能力实例
 * @param ActorInfo 能力所有者的角色信息
 * @param ActivationInfo 激活上下文信息（如激活类型、预测信息等）
 * @param TriggerEventData 触发此能力的事件数据（可能为nullptr）
 */
void UXFRPGGameplayAbility_Death::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	check(ActorInfo); // 确保 ActorInfo 有效

	// 获取自定义的 AbilitySystemComponent
	UXFRPGAbilitySystemComponent* XFRPGASC =
		CastChecked<UXFRPGAbilitySystemComponent>(ActorInfo->AbilitySystemComponent.Get());

	// 定义一个标签容器，存放不应被取消的能力类型
	FGameplayTagContainer AbilityTypesToIgnore;
	AbilityTypesToIgnore.AddTag(XFRPGGameplayTags::Ability_Behavior_SurvivesDeath);

	// 取消所有可取消的能力，排除带有 SurvivesDeath 标签的能力
	XFRPGASC->CancelAbilities(nullptr, &AbilityTypesToIgnore, this);

	// 设置该能力不可被取消（防止中途打断死亡流程）
	SetCanBeCanceled(false);

	// 如果配置了自动启动死亡流程，则调用 StartDeath()
	if (bAutoStartDeath)
	{
		StartDeath();
	}

	// 调用父类的激活逻辑（可能处理标签、冷却等）
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}


/**
 * 结束死亡能力时执行的清理逻辑。
 * 确保死亡流程被正确完成（即使能力提前结束），然后调用父类结束逻辑。
 * 
 * @param Handle 能力规格句柄
 * @param ActorInfo 能力所有者的角色信息
 * @param ActivationInfo 激活上下文信息
 * @param bReplicateEndAbility 是否需要网络复制结束操作
 * @param bWasCancelled 标识能力是否被取消（而非正常结束）
 */
void UXFRPGGameplayAbility_Death::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	check(ActorInfo);

	// Always try to finish the death when the ability ends in case the ability doesn't.
	// This won't do anything if the death hasn't been started.
	FinishDeath();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

/**
 * 启动角色死亡流程。
 * 通过健康组件触发死亡状态转换，仅当角色当前处于"未死亡"状态时执行。
 * 此操作会进入死亡动画/逻辑阶段，但不会立即完成死亡。
 */
void UXFRPGGameplayAbility_Death::StartDeath()
{
	if (UXFRPGHealthComponent* HealthComponent = UXFRPGHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
	{
		if (HealthComponent->GetDeathState() == EXFRPGDeathState::NotDead)
		{
			HealthComponent->StartDeath();
		}
	}
}

/**
 * 完成角色死亡流程。
 * 通过健康组件结束死亡状态转换，仅当死亡流程已启动但未完成时执行。
 * 此操作将角色标记为完全死亡状态，触发最终死亡效果（如角色销毁）。
 */
void UXFRPGGameplayAbility_Death::FinishDeath()
{
	if (UXFRPGHealthComponent* HealthComponent = UXFRPGHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
	{
		if (HealthComponent->GetDeathState() == EXFRPGDeathState::DeathStarted)
		{
			HealthComponent->FinishDeath();
		}
	}
}
