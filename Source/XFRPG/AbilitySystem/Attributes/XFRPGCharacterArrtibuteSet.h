
#pragma once

#include "CoreMinimal.h"
#include "XFRPGArrtibuteSet.h"

#include "XFRPGCharacterArrtibuteSet.generated.h"

UCLASS()
class XFRPG_API UXFRPGCharacterArrtibuteSet : public UXFRPGAttributeSet
{
	GENERATED_BODY()

public:

	UXFRPGCharacterArrtibuteSet();

	//使用宏快速创建初始化getset函数
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Damage);

	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Level);

	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Health);
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, MaxHealth);

	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Mana);
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, MaxMana);

	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Stamina);
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, MaxStamina);

	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Attack);
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Defense);
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, Exp);
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, MaxExp);
	ATTRIBUTE_ACCESSORS(UXFRPGCharacterArrtibuteSet, ShootProjectileCount);

	//创建多播事件
	// Delegate when health changes due to damage/healing, some information may be missing on the client
	mutable FXFRPGAttributeEvent OnHealthChanged;

	// Delegate when max health changes
	mutable FXFRPGAttributeEvent OnMaxHealthChanged;

	// Delegate to broadcast when the health attribute reaches zero
	mutable FXFRPGAttributeEvent OnOutOfHealth;


	// Delegate when health changes due to damage/healing, some information may be missing on the client
	mutable FXFRPGAttributeEvent OnManaChanged;

	// Delegate when max health changes
	mutable FXFRPGAttributeEvent OnMaxManaChanged;

protected:

	//声名回调函数，当修改时调用

	UFUNCTION()
	virtual void OnRep_Damage(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	virtual void OnRep_Level(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_Health(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	virtual void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);


	UFUNCTION()
	virtual void OnRep_Mana(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	virtual void OnRep_MaxMana(const FGameplayAttributeData& OldValue);


	UFUNCTION()
	virtual void OnRep_Stamina(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	virtual void OnRep_MaxStamina(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_Attack(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	virtual void OnRep_Defense(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_Exp(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	virtual void OnRep_MaxExp(const FGameplayAttributeData& OldValue);
	UFUNCTION()
	virtual void OnRep_ShootProjectileCount(const FGameplayAttributeData& OldValue);

	virtual bool PreGameplayEffectExecute(FGameplayEffectModCallbackData& Data) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

	void ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const;


private:
	//声名attributedata变量

	UPROPERTY(BlueprintReadOnly, Category = "XFRPG|Attribute", ReplicatedUsing = OnRep_Damage, Meta = (HideFromModifiers, AllowPrivateAccess = true))
	FGameplayAttributeData Damage;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_Level, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Level;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_Health, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Health;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_MaxHealth, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxHealth;

	
	// 用于跟踪当健康值达到0时的事件
	bool bOutOfHealth;

	// 用于存储属性值前的健康值
	float MaxHealthBeforeAttributeChange;
	float HealthBeforeAttributeChange;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_Mana, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Mana;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_MaxMana, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxMana;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_Stamina, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Stamina;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_MaxStamina, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxStamina;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_Attack, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Attack;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_Defense, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Defense;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_Exp, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Exp;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_MaxExp, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxExp;

	UPROPERTY(BlueprintReadOnly, Category = "Attribute", ReplicatedUsing = OnRep_ShootProjectileCount, Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData ShootProjectileCount;

};
