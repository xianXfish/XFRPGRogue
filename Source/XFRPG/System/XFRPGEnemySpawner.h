#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "XFRPGEnemySpawner.generated.h"

UCLASS(BlueprintType)
class XFRPG_API AXFRPGEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	AXFRPGEnemySpawner(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void BeginPlay() override;

private:
	void SpawnTick();
	void CleanupDeadEntries();
	bool GetSpawnCenter(FVector& OutCenter) const;
	bool FindSpawnLocation(const FVector& Center, FVector& OutLocation) const;
	TSubclassOf<ACharacter> PickEnemyClass() const;

	UFUNCTION()
	void HandleSpawnedEnemyDestroyed(AActor* DestroyedActor);

	// 敌人类
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (AllowPrivateAccess = "true"))
	TArray<TSubclassOf<ACharacter>> EnemyClasses;

	// 敌人生成间隔
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (ClampMin = "0.1", AllowPrivateAccess = "true"))
	float SpawnInterval = 2.0f;

	// 最大同时存在敌人数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (ClampMin = "1", AllowPrivateAccess = "true"))
	int32 MaxAliveEnemies = 10;

	// 每个Tick生成的敌人数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (ClampMin = "1", AllowPrivateAccess = "true"))
	int32 SpawnCountPerTick = 1;

	// 敌人生成半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float SpawnMinRadius = 800.0f;
	// 敌人生成半径最大值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float SpawnMaxRadius = 1500.0f;
	// 敌人生成高度偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (AllowPrivateAccess = "true"))
	float SpawnZOffset = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (AllowPrivateAccess = "true"))
	bool bProjectToGround = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (AllowPrivateAccess = "true"))
	TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_Visibility;
	// 地面检测高度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float GroundTraceHeight = 1000.0f;
	// 地面检测深度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float GroundTraceDepth = 3000.0f;
	// 地面检测碰撞处理方法
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "XFRPG|Spawner", meta = (AllowPrivateAccess = "true"))
	ESpawnActorCollisionHandlingMethod CollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	// 敌人生成定时器句柄
	FTimerHandle SpawnTimerHandle;
	TSet<TWeakObjectPtr<AActor>> AliveEnemies;
};
