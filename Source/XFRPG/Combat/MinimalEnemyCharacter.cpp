#include "MinimalEnemyCharacter.h"

#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

#include "MinimalHealthComponent.h"
#include "XFRPGCharacterArrtibuteSet.h"
#include "XFRPGGameplayTag.h"
#include "XFRPGPlayerState.h"

AMinimalEnemyCharacter::AMinimalEnemyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	HealthComp = CreateDefaultSubobject<UMinimalHealthComponent>(TEXT("HealthComp"));

	XPSetByCallerTag = XFRPGGameplayTags::SetByCaller_XP;
}

void AMinimalEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	//初始化Health组件
	if (HealthComp)
	{
		//绑定给死亡事件的函数,角色表现死亡
		HealthComp->OnDeathStarted.AddDynamic(this, &ThisClass::HandleDeathStarted);
		HealthComp->OnDeathFinished.AddDynamic(this, &ThisClass::HandleDeathFinished);
		HealthComp->InitializeHealth(HealthComp->MaxHealth);
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleCapsuleBeginOverlap);
		Capsule->OnComponentEndOverlap.AddDynamic(this, &ThisClass::HandleCapsuleEndOverlap);
	}

	if (HasAuthority() && bEnableAutoChase)
	{
		GetWorldTimerManager().SetTimer(ChaseTimerHandle, this, &ThisClass::TickChase, ChaseUpdateInterval, true);
	}
}

bool AMinimalEnemyCharacter::IsAlive_Implementation() const
{
	return (HealthComp && HealthComp->IsAlive());
}

bool AMinimalEnemyCharacter::ApplyDamage_Implementation(const FDamageData& DamageData)
{
	if (!HasAuthority() || !HealthComp)
	{
		return false;
	}

	const float Damage = FMath::Max(0.0f, DamageData.Damage);
	const bool bApplied = HealthComp->ApplyDamage(Damage, DamageData.InstigatorActor.Get());
	if (bApplied)
	{
		LastHitInstigatorActor = DamageData.InstigatorActor;
	}
	return bApplied;
}

//给Health组件广播的死亡事件
void AMinimalEnemyCharacter::HandleDeathStarted(AActor* OwningActor)
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	GetWorldTimerManager().ClearTimer(ContactDamageTimerHandle);
	GetWorldTimerManager().ClearTimer(ChaseTimerHandle);
	LastDamageTimeMap.Reset();

	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
}

//敌人死亡后处理（生成掉落物、奖励经验）
void AMinimalEnemyCharacter::HandleDeathFinished(AActor* OwningActor)
{
	if (HasAuthority())
	{
		UE_LOG(LogTemp, Log, TEXT("[XP] Enemy death finished: %s"), *GetName());
		TrySpawnDrop();
		GrantExperienceToKiller();
	}

	SetActorHiddenInGame(true);
	SetLifeSpan(FMath::Max(0.01f, DeathLifeSpan));
}

void AMinimalEnemyCharacter::HandleCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                                      bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || !OtherActor || OtherActor == this)
	{
		return;
	}

	if (!UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OtherActor))
	{
		return;
	}

	LastDamageTimeMap.FindOrAdd(OtherActor) = -BIG_NUMBER;

	if (!GetWorldTimerManager().IsTimerActive(ContactDamageTimerHandle))
	{
		GetWorldTimerManager().SetTimer(ContactDamageTimerHandle, this, &ThisClass::TickContactDamage, 0.1f, true);
	}
}

void AMinimalEnemyCharacter::HandleCapsuleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority() || !OtherActor)
	{
		return;
	}

	LastDamageTimeMap.Remove(OtherActor);

	if (LastDamageTimeMap.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(ContactDamageTimerHandle);
	}
}

void AMinimalEnemyCharacter::TickContactDamage()
{
	if (!HasAuthority() || !IsAlive_Implementation())
	{
		GetWorldTimerManager().ClearTimer(ContactDamageTimerHandle);
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	for (auto It = LastDamageTimeMap.CreateIterator(); It; ++It)
	{
		AActor* TargetActor = It.Key().Get();
		if (!TargetActor)
		{
			It.RemoveCurrent();
			continue;
		}

		if ((Now - It.Value()) < ContactDamageInterval)
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetActor);
		if (!TargetASC)
		{
			It.RemoveCurrent();
			continue;
		}

		if (!DamageGEClass)
		{
			It.Value() = Now;
			continue;
		}

		FGameplayEffectContextHandle Context = TargetASC->MakeEffectContext();
		Context.AddSourceObject(this);

		FGameplayEffectSpecHandle SpecHandle = TargetASC->MakeOutgoingSpec(DamageGEClass, 1.0f, Context);
		if (SpecHandle.IsValid())
		{
			TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}

		It.Value() = Now;
	}

	if (LastDamageTimeMap.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(ContactDamageTimerHandle);
	}
}

void AMinimalEnemyCharacter::TickChase()
{
	if (!HasAuthority() || !bEnableAutoChase || !IsAlive_Implementation())
	{
		return;
	}

	APawn* TargetPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	AAIController* AI = Cast<AAIController>(GetController());
	if (!TargetPawn || !AI)
	{
		return;
	}

	if (ChaseMaxDistance > 0.0f)
	{
		const float DistSq = FVector::DistSquared2D(GetActorLocation(), TargetPawn->GetActorLocation());
		if (DistSq > FMath::Square(ChaseMaxDistance))
		{
			AI->StopMovement();
			return;
		}
	}

	AI->MoveToActor(TargetPawn, ChaseAcceptanceRadius);
}

//生成掉落物函数
void AMinimalEnemyCharacter::TrySpawnDrop() const
{
	if (!DropActorClass)
	{
		return;
	}

	if (FMath::FRand() > FMath::Clamp(DropChance, 0.0f, 1.0f))
	{
		return;
	}

	const FVector RandOffset = FMath::VRand() * FMath::FRandRange(0.0f, DropSpawnRadius);
	const FVector SpawnLocation = GetActorLocation() + FVector(RandOffset.X, RandOffset.Y, 8.0f);
	GetWorld()->SpawnActor<AActor>(DropActorClass, SpawnLocation, FRotator::ZeroRotator);
}

//奖励经验函数
void AMinimalEnemyCharacter::GrantExperienceToKiller()
{
	APawn* KillerPawn = Cast<APawn>(LastHitInstigatorActor.Get());
	if (!KillerPawn)
	{
		// 最小规则：若无法确定击杀者，则只要场上存在玩家，就把经验发给 Player(0)
		KillerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	if (!KillerPawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("[XP] Skip grant because no killer/player pawn found on %s"), *GetName());
		return;
	}

	if (AXFRPGPlayerState* KillerPS = KillerPawn->GetPlayerState<AXFRPGPlayerState>())
	{
		KillerPS->AddRunKillCount(1);
	}

	if (XPReward <= 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("[XP] Skip grant because XPReward <= 0 on %s"), *GetName());
		return;
	}

	UAbilitySystemComponent* KillerASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(KillerPawn);
	if (!KillerASC)
	{
		UE_LOG(LogTemp, Warning, TEXT("[XP] Skip grant because KillerASC is invalid. KillerPawn=%s"), *GetNameSafe(KillerPawn));
		return;
	}

	bool bGrantedByGE = false;
	if (XPRewardGEClass && XPSetByCallerTag.IsValid())
	{
		FGameplayEffectContextHandle Context = KillerASC->MakeEffectContext();
		Context.AddInstigator(KillerPawn, this);
		Context.AddSourceObject(this);

		FGameplayEffectSpecHandle SpecHandle = KillerASC->MakeOutgoingSpec(XPRewardGEClass, 1.0f, Context);
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->SetSetByCallerMagnitude(XPSetByCallerTag, XPReward);
			KillerASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			bGrantedByGE = true;
			UE_LOG(LogTemp, Log, TEXT("[XP] Granted by GE. Enemy=%s Killer=%s XP=%.2f Tag=%s"),
				*GetName(), *GetNameSafe(KillerPawn), XPReward, *XPSetByCallerTag.ToString());
		}
	}

	// 兜底：若 GE 配置缺失/失效，直接给 Exp 属性加值，保证击杀必加经验。
	if (!bGrantedByGE)
	{
		KillerASC->ApplyModToAttribute(UXFRPGCharacterArrtibuteSet::GetExpAttribute(), EGameplayModOp::Additive, XPReward);
		UE_LOG(LogTemp, Warning, TEXT("[XP] GE path failed, fallback Additive Exp. Enemy=%s Killer=%s XP=%.2f"),
			*GetName(), *GetNameSafe(KillerPawn), XPReward);
	}
}

