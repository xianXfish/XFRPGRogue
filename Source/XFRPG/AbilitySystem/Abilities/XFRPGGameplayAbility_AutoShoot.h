#pragma once

#include "XFRPGGameplayAbility.h"

#include "XFRPGGameplayAbility_AutoShoot.generated.h"

class AXFRPGProjectileActor;
class UGameplayEffect;

UCLASS()
class XFRPG_API UXFRPGGameplayAbility_AutoShoot : public UXFRPGGameplayAbility
{
	GENERATED_BODY()

public:
	UXFRPGGameplayAbility_AutoShoot(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
	                        bool bWasCancelled) override;

	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	TSubclassOf<AXFRPGProjectileActor> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	TSubclassOf<UGameplayEffect> DamageGEClass;

	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	FGameplayTag SetByCallerDamageTag;

	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	float ShootInterval = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	float SearchRadius = 2000.0f;

	// 从枪口偏移
	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	float MuzzleForwardOffset = 10.0f;

	// 从枪口偏移
	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	float MuzzleUpOffset = 50.0f;

	// 基础穿透次数
	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot")
	int32 BasePierceCount = 0;

	// 扇形总角度（度），用于多发散射
	UPROPERTY(EditDefaultsOnly, Category = "AutoShoot", meta = (ClampMin = "0.0"))
	float FanTotalAngleDeg = 20.0f;

private:
	void FireOnce();
	AActor* FindNearestTarget(const FVector& FromLocation) const;

	FTimerHandle FireTimerHandle;
};

