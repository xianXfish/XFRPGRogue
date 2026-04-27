#include "XFRPGCharacterArrtibuteSet.h"
#include "Net/UnrealNetwork.h"
#include "AttributeSet.h"
#include "GameplayEffectExtension.h"


#include "AbilitySystemComponent.h"
#include "XFRPGAbilitySystemComponent.h"

UXFRPGCharacterArrtibuteSet::UXFRPGCharacterArrtibuteSet()
	:Health(100.f)
	,MaxHealth(100.f)
	,Mana(80.0f)
	, MaxMana(80.0f)
	, Stamina(50.0F)
	, MaxStamina(50.0f)
	, Attack(10.f)
	, Defense(2.0f)
	, Exp(0.0),
	MaxExp(120.f)
	, ShootProjectileCount(1.0f)
{
	bOutOfHealth = false;

	MaxHealthBeforeAttributeChange = 0.0f;
	HealthBeforeAttributeChange = 0.0f;

}
//注册到网络复制变量
void UXFRPGCharacterArrtibuteSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	/**
 * @brief 为UXFRPGCharacterArrtibuteSet类的Damage属性配置网络复制_lifetime、条件和通知策略
 * 
 * @param UXFRPGCharacterArrtibuteSet 要配置网络复制的属性集类名
 * @param Damage 需要配置网络复制的属性成员变量名
 * @param COND_None 网络复制条件枚举值，表示无特殊条件限制
 * @param REPNOTIFY_Always 网络复制通知策略枚举值，表示总是触发通知
 * 
 * @note 该宏用于UE4/UE5中配置游戏属性的网络同步机制，确保Damage属性在客户端和服务端之间正确同步
 */
    DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Damage, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Level, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, MaxHealth, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, MaxMana, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, MaxStamina, COND_None, REPNOTIFY_Always);

	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Attack, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Defense, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, Exp, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, MaxExp, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UXFRPGCharacterArrtibuteSet, ShootProjectileCount, COND_None, REPNOTIFY_Always);

}


// 在 GameplayEffect 修改属性之前调用
bool UXFRPGCharacterArrtibuteSet::PreGameplayEffectExecute(FGameplayEffectModCallbackData& Data)
{
	Super::PreGameplayEffectExecute(Data);

	//存储当前生命值
	 MaxHealthBeforeAttributeChange=GetMaxHealth();
	 HealthBeforeAttributeChange=GetMaxHealth();

	return true;
}

// 在 GameplayEffect 修改属性之后调用
void UXFRPGCharacterArrtibuteSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	float MinimumHealth = 0.0f; // 最低生命值限制

	// 获取效果上下文（包含施加者、来源等信息）
	const FGameplayEffectContextHandle& EffectContext = Data.EffectSpec.GetEffectContext();
	AActor* Instigator = EffectContext.GetOriginalInstigator(); // 最初的施加者
	AActor* Causer = EffectContext.GetEffectCauser();           // 直接造成效果的对象

	// 判断是哪一个属性被修改

	if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		// 将 Damage 转换为减少生命值，并限制范围
		SetHealth(FMath::Clamp(GetHealth() - GetDamage(), MinimumHealth, GetMaxHealth()));
		SetDamage(0.0f); // 重置伤害值
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		// 直接修改生命值时，限制范围
		SetHealth(FMath::Clamp(GetHealth(), MinimumHealth, GetMaxHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		// TODO: 这里可以加逻辑，确保当前生命值不超过新的最大生命值

		// 广播最大生命值变化事件
		OnMaxHealthChanged.Broadcast(
			Instigator, Causer, &Data.EffectSpec,
			Data.EvaluatedData.Magnitude, // 改变量
			MaxHealthBeforeAttributeChange,
			GetMaxHealth()
		);
	}
	else if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		// 限制法力值范围
		SetMana(FMath::Clamp(GetMana(), 0, GetMaxMana()));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxManaAttribute())
	{
		// TODO: 同步当前法力值到新上限

		// 广播最大法力值变化事件
		OnMaxManaChanged.Broadcast(
			Instigator, Causer, &Data.EffectSpec,
			Data.EvaluatedData.Magnitude,
			MaxHealthBeforeAttributeChange, // 这里可能是笔误，应该是 MaxManaBeforeAttributeChange
			GetMaxHealth()                   // 这里也可能是笔误，应该是 GetMaxMana()
		);
	}

	// 如果生命值发生了变化，广播生命值变化事件
	if (GetHealth() != HealthBeforeAttributeChange)
	{
		OnHealthChanged.Broadcast(
			Instigator, Causer, &Data.EffectSpec,
			Data.EvaluatedData.Magnitude,
			HealthBeforeAttributeChange, GetHealth()
		);
	}

	// 如果生命值降到 0 且之前不是死亡状态，广播死亡事件
	if ((GetHealth() <= 0.0f) && !bOutOfHealth)
	{
		OnOutOfHealth.Broadcast(
			Instigator, Causer, &Data.EffectSpec,
			Data.EvaluatedData.Magnitude,
			HealthBeforeAttributeChange, GetHealth()
		);
	}

	// 更新死亡状态标记
	bOutOfHealth = (GetHealth() <= 0.0f);
}

// 在基础属性值变化前调用（很少重写
void UXFRPGCharacterArrtibuteSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	return Super::PreAttributeBaseChange(Attribute, NewValue);
}

// 在属性值变化前调用（可以在这里限制范围）
void UXFRPGCharacterArrtibuteSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	return Super::PreAttributeChange(Attribute, NewValue);
}
// 在属性值变化后调用
void UXFRPGCharacterArrtibuteSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{    
		// 如果当前生命值超过新的最大生命值，则强制同步到新上限
		// Make sure current health is not greater than the new max health.
		if (GetHealth() > NewValue)
		{
			UXFRPGAbilitySystemComponent* XFRPGASC = GetXFRPGAbilitySystemComponent();
			check(XFRPGASC);

			XFRPGASC->ApplyModToAttribute(
				GetHealthAttribute(), //要被修改的属性
				EGameplayModOp::Override, //修改方式
				NewValue//修改的数值
			);
		}
	}

	if (bOutOfHealth && (GetHealth() > 0.0f))
	{
		bOutOfHealth = false;
	}

}

//限制生命值范围；还有最大生命值不低于1
void UXFRPGCharacterArrtibuteSet::ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	if (Attribute == GetMaxHealthAttribute())
	{

		NewValue = FMath::Max(NewValue, 1.0f);
	}
}
void UXFRPGCharacterArrtibuteSet::OnRep_Damage(const FGameplayAttributeData& OldValue)
{
	//在属性通过网络复制到客户端时，自动调用 GAS 的属性变更通知，让订阅者（UI、蓝图、逻辑）收到旧值和新值的更新事件。
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Damage, OldValue);

}

void UXFRPGCharacterArrtibuteSet::OnRep_Level(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Level, OldValue);
}

void UXFRPGCharacterArrtibuteSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Health, OldValue);

	// Call the change callback, but without an instigator
	// This could be changed to an explicit RPC in the future
	// These events on the client should not be changing attributes

	const float CurrentHealth = GetHealth();
	const float EstimatedMagnitude = CurrentHealth - OldValue.GetCurrentValue();

	OnHealthChanged.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentHealth);

	if (!bOutOfHealth && CurrentHealth <= 0.0f)
	{
		OnOutOfHealth.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentHealth);
	}

	bOutOfHealth = (CurrentHealth <= 0.0f);

}

void UXFRPGCharacterArrtibuteSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, MaxHealth, OldValue);

	// Call the change callback, but without an instigator
	//This could be changed to an explicit RPC in the future
	OnMaxHealthChanged.Broadcast(nullptr, nullptr, nullptr, GetMaxHealth() - OldValue.GetCurrentValue(), OldValue.GetCurrentValue(), GetMaxHealth());

}

void UXFRPGCharacterArrtibuteSet::OnRep_Mana(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Mana, OldValue);

	const float CurrentMana = GetMana();
	const float EstimatedMagnitude = CurrentMana - OldValue.GetCurrentValue();

	OnManaChanged.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentMana);
}

void UXFRPGCharacterArrtibuteSet::OnRep_MaxMana(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, MaxMana, OldValue);

	OnMaxManaChanged.Broadcast(nullptr, nullptr, nullptr, GetMaxMana() - OldValue.GetCurrentValue(), OldValue.GetCurrentValue(), GetMaxMana());
}

void UXFRPGCharacterArrtibuteSet::OnRep_Stamina(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Stamina, OldValue);
}

void UXFRPGCharacterArrtibuteSet::OnRep_MaxStamina(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, MaxStamina, OldValue);
}

void UXFRPGCharacterArrtibuteSet::OnRep_Attack(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Attack, OldValue);
}

void UXFRPGCharacterArrtibuteSet::OnRep_Defense(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Defense, OldValue);
}

void UXFRPGCharacterArrtibuteSet::OnRep_Exp(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, Exp, OldValue);
}

void UXFRPGCharacterArrtibuteSet::OnRep_MaxExp(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, MaxExp, OldValue);
}

void UXFRPGCharacterArrtibuteSet::OnRep_ShootProjectileCount(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UXFRPGCharacterArrtibuteSet, ShootProjectileCount, OldValue);
}
