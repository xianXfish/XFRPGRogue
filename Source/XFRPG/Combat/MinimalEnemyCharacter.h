#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"

#include "GameplayTagContainer.h"

#include "CombatTargetInterface.h"

#include "MinimalEnemyCharacter.generated.h"

class UGameplayEffect;
class UMinimalHealthComponent;
class AXFRPGPlayerState;

UCLASS()
class XFRPG_API AMinimalEnemyCharacter : public ACharacter, public ICombatTargetInterface
{
	GENERATED_BODY()

public:
	AMinimalEnemyCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// 伤害接口
	virtual bool ApplyDamage_Implementation(const FDamageData& DamageData) override;
	virtual bool IsAlive_Implementation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
	TSubclassOf<AActor> DropActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
	float DropSpawnRadius = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drop")
	float XPReward = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "XP")
	TSubclassOf<UGameplayEffect> XPRewardGEClass;

	UPROPERTY(EditDefaultsOnly, Category = "XP")
	FGameplayTag XPSetByCallerTag;
protected:
	virtual void BeginPlay() override;

private:
	//绑定给碰撞事件的函数
	UFUNCTION()
	void HandleCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                              UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                              const FHitResult& SweepResult);
	//绑定给碰撞结束的函数	
	UFUNCTION()
	void HandleCapsuleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                            UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void TickContactDamage();
	void TickChase();
	void TrySpawnDrop() const;
	void GrantExperienceToKiller();

	UFUNCTION()
	void HandleDeathStarted(AActor* OwningActor);

	UFUNCTION()
	void HandleDeathFinished(AActor* OwningActor);

	// 健康组件
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMinimalHealthComponent> HealthComp;
	// 伤害游戏效果类
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSubclassOf<UGameplayEffect> DamageGEClass;
	// 接触伤害间隔
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	float ContactDamageInterval = 1.0f;
	// 是否自动追逐玩家
	UPROPERTY(EditDefaultsOnly, Category = "Chase")
	bool bEnableAutoChase = true;
	// 追逐间隔
	UPROPERTY(EditDefaultsOnly, Category = "Chase", meta = (ClampMin = "0.05"))
	float ChaseUpdateInterval = 0.2f;
	// 追逐接受半径
	UPROPERTY(EditDefaultsOnly, Category = "Chase")
	float ChaseAcceptanceRadius = 120.0f;
	// 追逐最大距离
	UPROPERTY(EditDefaultsOnly, Category = "Chase", meta = (ClampMin = "0.0"))
	float ChaseMaxDistance = 3500.0f;		
	// 掉落物品概率
	UPROPERTY(EditDefaultsOnly, Category = "Drop", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropChance = 0.0f;

	

	// 死亡后生命周期
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	float DeathLifeSpan = 0.2f;

	TMap<TWeakObjectPtr<AActor>, float> LastDamageTimeMap;
	TWeakObjectPtr<AActor> LastHitInstigatorActor;

	FTimerHandle ContactDamageTimerHandle;
	FTimerHandle ChaseTimerHandle;
};

