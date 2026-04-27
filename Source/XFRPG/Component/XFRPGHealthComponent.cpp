#include "XFRPGHealthComponent.h"

#include "Net/UnrealNetwork.h"


#include "XFRPGLogChannels.h"
#include "XFRPGGameplayTag.h"


#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGCharacterArrtibuteSet.h"
#include "XFRPGGameplayAbility.h"
#include "XFRPGPlayerState.h"

#include "XFRPGAssetManager.h"
#include "XFRPGGameData.h"

//定义标签
UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_Damage, "Gameplay.Damage");
UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_DamageImmunity, "Gameplay.DamageImmunity");
UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_DamageSelfDestruct, "Gameplay.Damage.SelfDestruct");
UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_FellOutOfWorld, "Gameplay.Damage.FellOutOfWorld");
UE_DEFINE_GAMEPLAY_TAG(TAG_Lyra_Damage_Message, "Lyra.Damage.Message");
UXFRPGHealthComponent::UXFRPGHealthComponent(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{

	PrimaryComponentTick.bStartWithTickEnabled = false; // 禁用Tick（无需帧更新）
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true); // 开启网络复制（确保客户端/服务器状态一致）

	AbilitySystemComponent = nullptr; // GAS核心：能力系统组件（后续绑定）
	HealthSet = nullptr; // GAS属性集：存储生命值、法力值的容器
	DeathState = EXFRPGDeathState::NotDead; // 初始死亡状态：未死亡
}

void UXFRPGHealthComponent::InitializeWithAbilitySystem(UXFRPGAbilitySystemComponent* InASC)
{
	//校验并初始化ASC
	AActor* Owner= GetOwner();
	check(InASC);

	if (AbilitySystemComponent)
	{
		UE_LOG(LogXFRPG, Error, TEXT("XFRPGHealthComponent: Health component for owner [%s] has already been initialized with an ability system."),
			*GetNameSafe(Owner));
	}
	AbilitySystemComponent = InASC;
	if (!AbilitySystemComponent)
	{
		UE_LOG(LogXFRPG, Error, TEXT("XFRPGHealthComponent:cannot initialize Health Component for owner [%s] with null ability system"),
			*GetNameSafe(Owner));
        return;
	}
	//获取角色属性
	HealthSet = AbilitySystemComponent->GetSet<UXFRPGCharacterArrtibuteSet>();
	if (!HealthSet)
	{
		UE_LOG(LogXFRPG, Error, TEXT("XFRPGHealthComponent:cannot initialize Health Component for owner [%s] with null HealthSet set on the ability system"),
			*GetNameSafe(Owner));
        return;
	}

	/**
 * 初始化角色属性系统并广播初始属性值变更事件
 * 
 * 该函数负责设置角色的属性系统，包括生命值、魔法值等属性的监听器绑定，
 * 设置基础属性值，并广播初始属性变更事件以确保UI和其他系统能正确初始化。
 * 
 * 主要功能包括：
 * 1. 绑定属性变更事件处理器
 * 2. 设置基础生命值属性
 * 3. 清除游戏标签状态
 * 4. 广播初始属性值变更事件
 */

	//Attributeset中的多播委托(非动态)  绑定生命值相关属性变更事件处理器->多播委托(OnRep调用)->hand调用动态多播->调用蓝图方法
	//当生命值发生修改时->通过OnRep函数的调用多播
	HealthSet->OnHealthChanged.AddUObject(this, &ThisClass::HandleHealthChanged);
	HealthSet->OnMaxHealthChanged.AddUObject(this, &ThisClass::HandleMaxHealthChanged);
	HealthSet->OnOutOfHealth.AddUObject(this, &ThisClass::HandleOutOfHealth);

	// 绑定魔法值相关属性变更事件处理器
	HealthSet->OnManaChanged.AddUObject(this, &ThisClass::HandleManaChanged);
	HealthSet->OnMaxManaChanged.AddUObject(this, &ThisClass::HandleMaxManaChanged);

	// 设置角色基础生命值属性
	AbilitySystemComponent->SetNumericAttributeBase(UXFRPGCharacterArrtibuteSet::GetHealthAttribute(), HealthSet->GetMaxHealth());

	// 清除当前的游戏标签状态
	ClearGameplayTags();

	// 广播初始生命值变更事件，通知相关系统属性初始化
	OnHealthChanged.Broadcast(this, HealthSet->GetHealth(), HealthSet->GetHealth(), nullptr);
	OnMaxHealthChanged.Broadcast(this, HealthSet->GetHealth(), HealthSet->GetHealth(), nullptr);

	// 广播初始魔法值变更事件，通知相关系统属性初始化
	OnManaChanged.Broadcast(this, HealthSet->GetMana(), HealthSet->GetMana(), nullptr);
	OnMaxManaChanged.Broadcast(this, HealthSet->GetMaxMana(), HealthSet->GetMaxMana(), nullptr);


}

void UXFRPGHealthComponent::UninitializeFromAbilitySystem()
{
	ClearGameplayTags();

	if (HealthSet)
	{
		HealthSet->OnHealthChanged.RemoveAll(this);
		HealthSet->OnMaxHealthChanged.RemoveAll(this);
		HealthSet->OnOutOfHealth.RemoveAll(this);
		HealthSet = nullptr;
	}

	AbilitySystemComponent = nullptr;
}

float UXFRPGHealthComponent::GetHealth() const
{
	return (HealthSet ? HealthSet->GetHealth() : 0.0f);
}
float UXFRPGHealthComponent::GetMaxHealth() const
{
	return (HealthSet ? HealthSet->GetMaxHealth() : 0.0f);
}
float UXFRPGHealthComponent::GetMana() const
{
	//as拿到数据
	return (HealthSet ? HealthSet->GetMana() : 0.0f);
}
float UXFRPGHealthComponent::GetMaxMana() const
{
	return (HealthSet ? HealthSet->GetMaxMana() : 0.0f);
}
/**
 * @brief 获取标准化的健康值
 * 
 * 计算当前健康值与最大健康值的比值，返回0.0到1.0之间的标准化健康值
 * 
 * @return float 标准化的健康值，范围为0.0到1.0之间
 *               - 0.0表示没有生命值
 *               - 1.0表示满生命值
 *               - 如果HealthSet为空或最大生命值为0，则返回0.0
 */
float UXFRPGHealthComponent::GetHealthNormalized() const
{
	// 检查HealthSet是否有效
	if (HealthSet)
	{
		// 获取当前健康值和最大健康值
		const float Health = HealthSet->GetHealth();
		const float MaxHealth = HealthSet->GetMaxHealth();

		// 计算标准化健康值，避免除零错误
		return ((MaxHealth > 0.0f) ? (Health / MaxHealth) : 0.0f);
	}

	// HealthSet为空时返回0.0
	return 0.0f;
}

// 获取标准化的魔法值
float UXFRPGHealthComponent::GetManaNormalized() const
{
	if (HealthSet)
	{
		const float Mana = HealthSet->GetMana();
		const float MaxMana = HealthSet->GetMaxMana();

		return ((MaxMana > 0.0f) ? (Mana / MaxMana) : 0.0f);
	}

	return 0.0f;
}


/**
 * @brief 开始角色死亡流程
 * 
 * 当角色死亡状态为未死亡时，设置死亡状态为死亡开始，并广播死亡开始事件。
 * 同时添加死亡中标签并强制网络更新。
 * 
 * @note 该函数不接受参数
 * @note 该函数没有返回值
 */
void UXFRPGHealthComponent::StartDeath()
{
	// 检查当前是否处于存活状态，只有活着才能死
	if (DeathState != EXFRPGDeathState::NotDead)
	{
		return;
	}

	// 设置死亡状态为死亡开始
	DeathState = EXFRPGDeathState::DeathStarted;

	// 如果存在能力系统组件，则添加死亡中标签
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetLooseGameplayTagCount(XFRPGGameplayTags::Status_Death_Dying, 1);
	}

	// 获取拥有者Actor并确保其存在
	AActor* Owner = GetOwner();
	check(Owner);

	// 广播死亡开始事件（蓝图）
	OnDeathStarted.Broadcast(Owner);

	// 强制网络更新
	Owner->ForceNetUpdate();
}

/**
 * @brief 完成角色死亡流程
 * 
 * 当角色死亡状态为死亡开始时，设置死亡状态为死亡完成，并广播死亡完成事件。
 * 同时添加死亡标签并强制网络更新。
 * 
 * @note 该函数不接受参数
 * @note 该函数没有返回值
 */
void UXFRPGHealthComponent::FinishDeath()
{
	// 检查当前死亡状态是否为死亡开始，如果不是则直接返回
	if (DeathState !=  EXFRPGDeathState::DeathStarted)
	{
		return;
	}

	// 设置死亡状态为死亡完成
	DeathState = EXFRPGDeathState::DeathFinished;

	// 如果存在能力系统组件，则添加死亡标签
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetLooseGameplayTagCount(XFRPGGameplayTags::Status_Death_Dead, 1);
	}

	// 获取拥有者Actor并确保其存在
	AActor* Owner = GetOwner();
	check(Owner);

	// 广播死亡完成事件
	OnDeathFinished.Broadcast(Owner);

	// 强制网络更新
	Owner->ForceNetUpdate();
}

//void UXFRPGHealthComponent::DamageSelfDestruct(bool bFellOutOfWorld)
//{
//
//
//}

/**
 * @brief 覆盖基类GetLifetimeReplicatedProps方法，注册需要网络复制的属性
 *
 * 该函数用于收集当前组件需要在网络复制时同步的属性生命周期信息，
 * 通过调用基类实现确保继承链的完整性，并显式注册DeathState属性
 * 的网络复制状态。
 *
 * @param OutLifetimeProps 输出参数，存储收集到的生命周期属性列表
 * @return void
 */
void UXFRPGHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 注册DeathState属性的网络复制生命周期
	// 该宏确保DeathState变量在网络同步时被正确序列化和复制
	DOREPLIFETIME(UXFRPGHealthComponent, DeathState);
}

void UXFRPGHealthComponent::OnUnregister()
{
	UninitializeFromAbilitySystem();

	Super::OnUnregister();
}

void UXFRPGHealthComponent::ClearGameplayTags()
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetLooseGameplayTagCount(XFRPGGameplayTags::Status_Death_Dying, 0);
		AbilitySystemComponent->SetLooseGameplayTagCount(XFRPGGameplayTags::Status_Death_Dead, 0);
	}
}

void UXFRPGHealthComponent::HandleHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{

	OnHealthChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}


void UXFRPGHealthComponent::HandleMaxHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	OnMaxHealthChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);

}

void UXFRPGHealthComponent::HandleOutOfHealth(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{	
	// 仅在服务器代码中启用死亡事件处理
#if WITH_SERVER_CODE

	// 检查能力系统组件和伤害效果规范有效性
	if (AbilitySystemComponent && DamageEffectSpec)
	{
		if (AActor* Owner = GetOwner())
		{
			const APawn* OwnerPawn = Cast<APawn>(Owner);
			const bool bIsPlayerPawn = OwnerPawn && OwnerPawn->IsPlayerControlled();
			if (!bIsPlayerPawn)
			{
				if (const APawn* InstigatorPawn = Cast<APawn>(DamageInstigator))
				{
					if (AXFRPGPlayerState* PS = InstigatorPawn->GetPlayerState<AXFRPGPlayerState>())
					{
						PS->AddRunKillCount(1);
					}
				}
			}
		}

		// 构造并广播死亡游戏事件，用于触发死亡相关能力
		{
			// 初始化事件数据载荷
			FGameplayEventData Payload;

			// 设置死亡事件标签
			Payload.EventTag = XFRPGGameplayTags::GameplayEvent_Death;
			// 记录伤害发起者
			Payload.Instigator = DamageInstigator;
			// 设置目标为能力系统的拥有者
			Payload.Target = AbilitySystemComponent->GetAvatarActor();
			// 记录触发死亡的Gameplay Effect sepc的定义
			Payload.OptionalObject = DamageEffectSpec->Def;
			// 拷贝效果上下文
			Payload.ContextHandle = DamageEffectSpec->GetEffectContext();
			// 记录源伤害标签
			Payload.InstigatorTags = *DamageEffectSpec->CapturedSourceTags.GetAggregatedTags();
			// 记录目标标签
			Payload.TargetTags = *DamageEffectSpec->CapturedTargetTags.GetAggregatedTags();
			// 记录伤害数值
			Payload.EventMagnitude = DamageMagnitude;

			// 创建预测窗口以支持服务器权威处理
			FScopedPredictionWindow NewScopedWindow(AbilitySystemComponent, true);

			// 通过能力系统组件广播死亡事件
			AbilitySystemComponent->HandleGameplayEvent(Payload.EventTag, &Payload);
		}
	}

#endif // #if WITH_SERVER_CODE
}

void UXFRPGHealthComponent::HandleManaChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	//调用动态委托(蓝图)
	OnManaChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}

void UXFRPGHealthComponent::HandleMaxManaChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	OnMaxManaChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}

/**
 * 处理死亡状态的复制更新，根据新旧状态变化触发相应的死亡流程。
 * 
 * @param OldDeathState 复制发生前的死亡状态
 * @return 无返回值
 */
void UXFRPGHealthComponent::OnRep_DeathState(EXFRPGDeathState OldDeathState)
{
	//存储当前状态
	const EXFRPGDeathState NewDeathState = DeathState;

	// Revert the death state for now since we rely on StartDeath and FinishDeath to change it.
	DeathState = OldDeathState;

	/**
	 * 检测服务器状态同步异常：
	 * 当客户端预测状态领先于服务器时，服务器试图回退状态会导致此警告
	 */
	if (OldDeathState > NewDeathState)
	{
		UE_LOG(LogXFRPG, Warning, TEXT("XFRPGHealthComponent: Predicted past server death state [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
		return;
	}

	/**
	 * 处理死亡状态转换逻辑：
	 * 根据新旧状态组合执行对应的死亡流程控制
	 */
	if (OldDeathState == EXFRPGDeathState::NotDead)
	{
		if (NewDeathState == EXFRPGDeathState::DeathStarted)
		{
			StartDeath();
		}
		else if (NewDeathState == EXFRPGDeathState::DeathFinished)
		{
			StartDeath();
			FinishDeath();
		}
		else
		{
			UE_LOG(LogXFRPG, Error, TEXT("XFRPGHealthComponent: Invalid death transition [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
		}
	}
	else if (OldDeathState == EXFRPGDeathState::DeathStarted)
	{
		if (NewDeathState == EXFRPGDeathState::DeathFinished)
		{
			FinishDeath();
		}
		else
		{
			UE_LOG(LogXFRPG, Error, TEXT("XFRPGHealthComponent: Invalid death transition [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
		}
	}

	/**
	 * 状态转换验证：
	 * 确保最终死亡状态与目标状态一致，否则触发调试错误
	 */
	ensureMsgf((DeathState == NewDeathState), TEXT("XFRPGHealthComponent: Death transition failed [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
}
