#include "XFRPGAbilitySystemComponent.h"

#include "XFRPGGameplayAbility.h"
/**
 * @brief 构造函数，初始化UXFRPGAbilitySystemComponent实例。
 *        重置所有输入相关的技能规格句柄集合。
 * @param ObjectInitializer 用于对象初始化的FObjectInitializer实例。
 */
UXFRPGAbilitySystemComponent::UXFRPGAbilitySystemComponent(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	

// 包括按下、释放和持续按住三种输入状态的处理器。
// - 该操作会清除之前注册的所有输入事件处理器
// - 通常在游戏状态切换或系统初始化时调用
InputPressedSpecHandles.Reset();
InputReleasedSpecHandles.Reset();
InputHeldSpecHandles.Reset();


}

/**
 * @brief 处理指定输入标签被按下的事件。
 *        将匹配到的技能规格句柄添加到按下和持续按下的集合中。
 * @param InputTag 被按下的输入标签（必须是有效的GameplayTag）。
 */
void UXFRPGAbilitySystemComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	// 如果传入的 InputTag 是有效的（非空且已注册的 GameplayTag）
	if (InputTag.IsValid())
	{
		// 遍历当前 AbilitySystemComponent 中所有可激活的技能（ActivatableAbilities）
		for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
		{
			// 检查：
			// 1. 这个技能规格（AbilitySpec）里有绑定的技能类（Ability 不为空）
			// 2. 这个技能的动态标签（DynamicAbilityTags）中，是否有与 InputTag 完全匹配的标签
			if (AbilitySpec.Ability && (AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag)))
			{
				// 如果匹配：
				// 把这个技能的 Handle 加入“按下输入”的集合（避免重复）
				InputPressedSpecHandles.AddUnique(AbilitySpec.Handle);

				// 同时加入“持续按下输入”的集合（避免重复）
				InputHeldSpecHandles.AddUnique(AbilitySpec.Handle);
			}
		}
	}

}

/**
 * @brief 处理指定输入标签被释放的事件。
 *        将匹配到的技能规格句柄添加到释放集合中，并从持续按下集合中移除。
 * @param InputTag 被释放的输入标签（必须是有效的GameplayTag）。
 */
void UXFRPGAbilitySystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	if (InputTag.IsValid())
	{
		for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
		{
			if (AbilitySpec.Ability && (AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag)))
			{
				// 如果匹配：
				// 把这个技能的 Handle 加入“释放输入”的集合（避免重复）
				InputReleasedSpecHandles.AddUnique(AbilitySpec.Handle);

				// 同时移除“持续按下输入”的集合（避免重复）
				InputHeldSpecHandles.Remove(AbilitySpec.Handle);
			}
		}
	}

}

/**
 * @brief 处理能力输入系统的核心逻辑，每帧调用。
 *        包括激活技能、传递输入事件和清理输入状态。
 *
 * @param DeltaTime 自上一帧以来的时间（秒）。
 * @param bGamePaused 游戏是否处于暂停状态。
 */
void UXFRPGAbilitySystemComponent::ProcessAbilityInput(float DeltaTime, bool bGamePaused)
{
	static TArray<FGameplayAbilitySpecHandle> AbilitiesToActivate;

	AbilitiesToActivate.Reset();

	//
	// 遍历本帧所有被按下的输入操作，处理技能激活或事件传递
	//
	for (const FGameplayAbilitySpecHandle& SpecHandle : InputPressedSpecHandles)
	{
		if (FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle))
		{
			if (AbilitySpec->Ability)
			{
				// 设置输入状态为按下
				AbilitySpec->InputPressed = true;

				if (AbilitySpec->IsActive())
				{
					// 技能已激活 → 把“按下”事件传递给技能实例
					AbilitySpecInputPressed(*AbilitySpec);
				}
				else
				{
					// 技能未激活 → 加入待激活列表
					AbilitiesToActivate.AddUnique(AbilitySpec->Handle);
				}
			}
		}
	}

	//
	// 尝试激活所有在本帧按下但尚未激活的技能
	// 统一处理按下与长按逻辑，避免重复触发
	//
	for (const FGameplayAbilitySpecHandle& AbilitySpecHandle : AbilitiesToActivate)
	{
		TryActivateAbility(AbilitySpecHandle);
	}

	//
	// 处理本帧释放的所有输入操作
	//
	for (const FGameplayAbilitySpecHandle& SpecHandle : InputReleasedSpecHandles)
	{
		if (FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle))
		{
			if (AbilitySpec->Ability)
			{
				// 设置输入状态为未按下
				AbilitySpec->InputPressed = false;

				if (AbilitySpec->IsActive())
				{
					// 技能已激活 → 把“释放”事件传递给技能实例
					AbilitySpecInputReleased(*AbilitySpec);
				}
			}
		}
	}

	//
	// 清理本帧缓存的输入状态句柄
	//
	InputPressedSpecHandles.Reset();
	InputReleasedSpecHandles.Reset();
}

/**
 * @brief 清除所有输入状态，重置所有输入相关的句柄集合。
 */
void UXFRPGAbilitySystemComponent::ClearAbilityInput()
{
	InputPressedSpecHandles.Reset();
	InputReleasedSpecHandles.Reset();
	InputHeldSpecHandles.Reset();

}


/**
 * @brief 重写父类方法，处理技能规格的输入按下事件。
 *        在调用父类逻辑后，触发可复制的输入按下事件（仅当技能处于激活状态）。
 * @param Spec 需要处理的技能规格。
 */
void UXFRPGAbilitySystemComponent::AbilitySpecInputPressed(FGameplayAbilitySpec& Spec)
{
	// 调用父类逻辑（会更新 InputPressed 标志等基础行为）
	Super::AbilitySpecInputPressed(Spec);

	// 不使用 UGameplayAbility::bReplicateInputDirectly，而是用可复制事件来同步输入
	if (Spec.IsActive()) // 只有技能当前是激活状态才处理
	{
		// 5.5 版本的写法：优先从技能实例获取预测键（PredictionKey），否则用spce里的
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
			const UGameplayAbility* Instance = Spec.GetPrimaryInstance();
		FPredictionKey OriginalPredictionKey = Instance? Instance->GetCurrentActivationInfo().GetActivationPredictionKey(): Spec.ActivationInfo.GetActivationPredictionKey();
		PRAGMA_ENABLE_DEPRECATION_WARNINGS

		// 触发“输入按下”事件（本地调用，不直接复制；监听方可选择复制到服务器）
		InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, Spec.Handle, OriginalPredictionKey);

	}
}


/**
 * @brief 重写父类方法，处理技能规格的输入释放事件。
 *        在调用父类逻辑后，触发可复制的输入释放事件（仅当技能处于激活状态）。
 * @param Spec 需要处理的技能规格。
 */
void UXFRPGAbilitySystemComponent::AbilitySpecInputReleased(FGameplayAbilitySpec& Spec)
{
	// 调用父类逻辑（会更新 InputPressed 标志等基础行为）
	Super::AbilitySpecInputReleased(Spec);

	// 不使用 UGameplayAbility::bReplicateInputDirectly，而是用可复制事件来同步输入
	if (Spec.IsActive()) // 只有技能当前是激活状态才处理
	{
		// 同样获取预测键
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
			const UGameplayAbility* Instance = Spec.GetPrimaryInstance();
		FPredictionKey OriginalPredictionKey = Instance
			? Instance->GetCurrentActivationInfo().GetActivationPredictionKey()
			: Spec.ActivationInfo.GetActivationPredictionKey();
		PRAGMA_ENABLE_DEPRECATION_WARNINGS

			// 触发“输入释放”事件
			InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputReleased, Spec.Handle, OriginalPredictionKey);
	}
}
