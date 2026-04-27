#include "XFRPGGameplayAbility_AutoShoot.h"
#include "Engine/OverlapResult.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Math/NumericLimits.h"
#include "GameFramework/Character.h"
#include "Combat/CombatTargetInterface.h"
#include "Combat/XFRPGProjectileActor.h"

#include "Components/CapsuleComponent.h"
#include "XFRPGCharacterArrtibuteSet.h"
#include "XFRPGGameplayTag.h"
#include "XFRPGPlayerController.h"
#include "XFRPGPlayerState.h"

UXFRPGGameplayAbility_AutoShoot::UXFRPGGameplayAbility_AutoShoot(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
 	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    bActivateOnGranted = true;
    SetByCallerDamageTag = XFRPGGameplayTags::FindTagByString(TEXT("Data.Damage"), true);
}

void UXFRPGGameplayAbility_AutoShoot::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                     const FGameplayAbilityActivationInfo ActivationInfo,
                                                     const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	//如果没有Pawn不激活
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar || !Avatar->HasAuthority())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!ProjectileClass)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	
	if (UWorld* World = GetWorld())
	{
		//设置全局定时器，
		World->GetTimerManager().SetTimer(FireTimerHandle, this, &ThisClass::FireOnce, FMath::Max(0.05f, ShootInterval), true);
	}
}

void UXFRPGGameplayAbility_AutoShoot::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
                                                bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FireTimerHandle);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UXFRPGGameplayAbility_AutoShoot::FireOnce()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar || !Avatar->HasAuthority())
	{
		return;
	}

	// 1) 先在角色附近搜索最近的敌人（通用接口目标）
	const FVector AvatarLocation = Avatar->GetActorLocation();
	AActor* Target = FindNearestTarget(AvatarLocation);
	if (!Target)
	{
		return;
	}

	// 2) 计算瞄准方向：永远指向敌人
	FVector TargetLocation = Target->GetActorLocation();
	if (const ACharacter* TargetCharacter = Cast<ACharacter>(Target))
	{
		if (const UCapsuleComponent* Capsule = TargetCharacter->GetCapsuleComponent())
		{
			TargetLocation.Z += Capsule->GetScaledCapsuleHalfHeight() * 0.5f;
		}
	}

	// 2D 瞄准：俯视角下只锁定 XY 平面，避免子弹“总是朝上”
	FVector AimDelta = TargetLocation - AvatarLocation;
	AimDelta.Z = 0.0f;
	const FVector AimDirection = AimDelta.GetSafeNormal();
	if (AimDirection.IsNearlyZero())
	{
		return;
	}

	// 3) 发射点：用“瞄准方向”偏移，避免角色朝向不同导致子弹偏射
	const FVector FromLocation = AvatarLocation + AimDirection * MuzzleForwardOffset + FVector(0.0f, 0.0f, MuzzleUpOffset);

	UAbilitySystemComponent* SourceASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Avatar);
	if (!SourceASC)
	{
		return;
	}

	const UXFRPGCharacterArrtibuteSet* AttrSet = SourceASC->GetSet<UXFRPGCharacterArrtibuteSet>();
	if (!AttrSet)
	{
		return;
	}

	const float BaseDamage = FMath::Max(0.0f, AttrSet->GetAttack());
	float DamageMultiplier = 1.0f;
	int32 PierceBonus = 0;
	int32 ProjectileCount = 1;

	if (const AXFRPGPlayerState* PS = GetXFRPGPlayerControllerFromActorInfo() ? GetXFRPGPlayerControllerFromActorInfo()->GetXFRPGPlayerState() : nullptr)
	{
		DamageMultiplier = PS->GetShootDamageMultiplier();
		PierceBonus = PS->GetShootPierceBonus();
		ProjectileCount = PS->GetShootProjectileCount();
	}

	const float FinalDamage = BaseDamage * FMath::Max(0.0f, DamageMultiplier);
	ProjectileCount = FMath::Max(1, ProjectileCount);

	FActorSpawnParameters Params;
	Params.Owner = Avatar;
	Params.Instigator = Cast<APawn>(Avatar);
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 扇形散射：围绕中心方向均匀分布
	const float TotalAngle = FMath::Max(0.0f, FanTotalAngleDeg);
	const float StepAngle = (ProjectileCount > 1) ? (TotalAngle / (ProjectileCount - 1)) : 0.0f;
	const float StartAngle = -TotalAngle * 0.5f;

	for (int32 Index = 0; Index < ProjectileCount; ++Index)
	{
		const float YawOffset = StartAngle + StepAngle * Index;
		const FVector ShootDir = AimDirection.RotateAngleAxis(YawOffset, FVector::UpVector);
		const FRotator SpawnRot = ShootDir.Rotation();

		AXFRPGProjectileActor* Projectile = World->SpawnActor<AXFRPGProjectileActor>(ProjectileClass, FromLocation, SpawnRot, Params);
		if (!Projectile)
		{
			continue;
		}

		// 4) 初始化子弹：方向/最终伤害/穿透/伤害GE配置
		Projectile->InitProjectile(ShootDir, FinalDamage, BasePierceCount + PierceBonus, DamageGEClass, SetByCallerDamageTag);
	}
}

AActor* UXFRPGGameplayAbility_AutoShoot::FindNearestTarget(const FVector& FromLocation) const
{
	UWorld* World = GetWorld();
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!World || !Avatar)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AutoShoot), false, Avatar);
	FCollisionObjectQueryParams ObjParams;
	ObjParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	const bool bHit = World->OverlapMultiByObjectType(Overlaps, FromLocation, FQuat::Identity, ObjParams, FCollisionShape::MakeSphere(SearchRadius), Params);
	if (!bHit)
	{
		return nullptr;
	}

	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (const FOverlapResult& R : Overlaps)
	{
		AActor* A = R.GetActor();
		if (!A || A == Avatar)
		{
			continue;
		}

		if (!A->GetClass()->ImplementsInterface(UCombatTargetInterface::StaticClass()))
		{
			continue;
		}

		if (!ICombatTargetInterface::Execute_IsAlive(A))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared2D(FromLocation, A->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = A;
		}
	}

	return Best;
}

