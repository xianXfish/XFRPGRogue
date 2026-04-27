#pragma once

#include "CoreMinimal.h"
#include "XFRPGComponentBase.h"
#include "NativeGameplayTags.h"

#include "XFRPGHealthComponent.generated.h"


class UXFRPGHealthComponent;

class UXFRPGAbilitySystemComponent;
class UXFRPGCharacterArrtibuteSet;

class UObject;
struct FFrame;
struct FGameplayEffectSpec;



//动态多播代理（蓝图上调用）
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FXFRPGHealth_DeathEvent, AActor*, OwningActor);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FXFRPGHealth_AttributeChanged,
	UXFRPGHealthComponent*, HealthComponent,
	float, OldValue,
	float, NewValue,
	AActor*, Instigator);

//声名多个tag
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_Damage);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_DamageImmunity);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_DamageSelfDestruct);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Gameplay_FellOutOfWorld);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Lyra_Damage_Message);

//创建死亡状态枚举
UENUM(BlueprintType)
enum class EXFRPGDeathState : uint8
{
	NotDead = 0,
	DeathStarted,
	DeathFinished
};


UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class XFRPG_API UXFRPGHealthComponent : public UXFRPGComponentBase
{
	GENERATED_BODY()


public:
	UXFRPGHealthComponent(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Lyra|Health")
	static UXFRPGHealthComponent* FindHealthComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<UXFRPGHealthComponent>() : nullptr); }

	// Initialize the component using an ability system component.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	void InitializeWithAbilitySystem(UXFRPGAbilitySystemComponent* InASC);

	// Uninitialize the component, clearing any references to the ability system.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	void UninitializeFromAbilitySystem();


	// Returns the current health value.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetHealth() const;


	// Returns the current maximum health value.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMaxHealth() const;

	// Returns the current health value.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMana() const;

	// Returns the current maximum health value.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMaxMana() const;

	// Returns the current health in the range [0.0, 1.0].
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetHealthNormalized() const;

	// Returns the current health in the range [0.0, 1.0].
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetManaNormalized() const;


	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	EXFRPGDeathState GetDeathState() const { return DeathState; }

	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Lyra|Health", Meta = (ExpandBoolAsExecs = "ReturnValue"))
	bool IsDeadOrDying() const { return (DeathState > EXFRPGDeathState::NotDead); }

	// Begins the death sequence for the owner.
	virtual void StartDeath();

	// Ends the death sequence for the owner.
	virtual void FinishDeath();

	//// Applies enough damage to kill the owner.
	//virtual void DamageSelfDestruct(bool bFellOutOfWorld = false);


public:

	//创建多个动态多播委托,方法在蓝图中进行绑定

	// Delegate fired when the health value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FXFRPGHealth_AttributeChanged OnHealthChanged;

	// Delegate fired when the max health value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FXFRPGHealth_AttributeChanged OnMaxHealthChanged;

	// Delegate fired when the mana value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FXFRPGHealth_AttributeChanged OnManaChanged;

	// Delegate fired when the max mana value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FXFRPGHealth_AttributeChanged OnMaxManaChanged;


	// Delegate fired when the death sequence has started.
	UPROPERTY(BlueprintAssignable)
	FXFRPGHealth_DeathEvent OnDeathStarted;

	// Delegate fired when the death sequence has finished.
	UPROPERTY(BlueprintAssignable)
	FXFRPGHealth_DeathEvent OnDeathFinished;


protected:

	virtual void OnUnregister() override;

	void ClearGameplayTags();

	virtual void HandleHealthChanged(AActor* DamageInstigator,
		AActor* DamageCauser,
		const FGameplayEffectSpec* DamageEffectSpec,
		float DamageMagnitude,
		float OldValue,
		float NewValue
	);

	virtual void HandleMaxHealthChanged(AActor* DamageInstigator,
		AActor* DamageCauser,
		const FGameplayEffectSpec* DamageEffectSpec,
		float DamageMagnitude,
		float OldValue,
		float NewValue
	);
	virtual void HandleOutOfHealth(AActor* DamageInstigator,
		AActor* DamageCauser,
		const FGameplayEffectSpec* DamageEffectSpec,
		float DamageMagnitude,
		float OldValue,
		float NewValue);

	virtual void HandleManaChanged(AActor* DamageInstigator,
		AActor* DamageCauser,
		const FGameplayEffectSpec* DamageEffectSpec,
		float DamageMagnitude,
		float OldValue,
		float NewValue);


	virtual void HandleMaxManaChanged(AActor* DamageInstigator,
		AActor* DamageCauser,
		const FGameplayEffectSpec* DamageEffectSpec,
		float DamageMagnitude,
		float OldValue,
		float NewValue);







	UFUNCTION()
	virtual void OnRep_DeathState(EXFRPGDeathState OldDeathState);


protected:

	// Ability system used by this component.
	//创建ASC组件
	UPROPERTY()
	TObjectPtr<UXFRPGAbilitySystemComponent> AbilitySystemComponent;

	// Health set used by this component.
	//Health的Attribute属性集
	UPROPERTY()
	TObjectPtr<const UXFRPGCharacterArrtibuteSet> HealthSet;


	// Replicated state used to handle dying.
	//创建死亡状态枚举
	UPROPERTY(ReplicatedUsing = OnRep_DeathState)
	EXFRPGDeathState DeathState;
};


