#include "XFRPGProjectileActor.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameplayEffect.h"

#include "Combat/CombatTargetInterface.h"

AXFRPGProjectileActor::AXFRPGProjectileActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetupAttachment(RootComponent);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Sphere->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	// 让运动组件更新根组件，确保蓝图里挂在 Root 下的 StaticMesh 也会跟随移动
	ProjectileMovement->SetUpdatedComponent(RootComponent);

	bReplicates = true;
	SetReplicateMovement(true);
	bNetLoadOnClient = true;
}

void AXFRPGProjectileActor::InitProjectile(const FVector& InShootDirection, float InFinalDamage, int32 InPierceCount, TSubclassOf<UGameplayEffect> InDamageGEClass, FGameplayTag InSetByCallerDamageTag)
{
	ShootDirection = InShootDirection.GetSafeNormal();
	FinalDamage = FMath::Max(0.0f, InFinalDamage);
	PierceRemaining = FMath::Max(0, InPierceCount);
	DamageGEClass = InDamageGEClass;
	SetByCallerDamageTag = InSetByCallerDamageTag;

	// 修复：SpawnActor 会先走 BeginPlay，再由外部调用 InitProjectile。
	// 如果在 BeginPlay 里设置速度，会用默认 ShootDirection(ForwardVector)，导致子弹总是朝世界 +X 方向飞。
	// 因此把“速度/朝向”的设置放到 InitProjectile，保证使用外部传入的发射方向。
	if (ProjectileMovement)
	{
		ProjectileMovement->InitialSpeed = InitialSpeed;
		ProjectileMovement->MaxSpeed = InitialSpeed;
		ProjectileMovement->Velocity = ShootDirection * InitialSpeed;
	}

	SetActorRotation(ShootDirection.Rotation());
}

void AXFRPGProjectileActor::BeginPlay()
{
	Super::BeginPlay();

	Sphere->SetSphereRadius(CollisionRadius);
	Sphere->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleSphereBeginOverlap);

	SetLifeSpan(FMath::Max(0.01f, LifeSeconds));
}

void AXFRPGProjectileActor::HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!OtherActor || OtherActor == this || OtherActor == GetInstigator())
	{
		return;
	}

	if (HitActors.Contains(OtherActor))
	{
		return;
	}

	if (!ApplyDamageToActor(OtherActor, SweepResult))
	{
		return;
	}

	HitActors.AddUnique(OtherActor);

	if (PierceRemaining > 0)
	{
		--PierceRemaining;
		return;
	}

	Destroy();
}

bool AXFRPGProjectileActor::ApplyDamageToActor(AActor* OtherActor, const FHitResult& Hit)
{
	if (!OtherActor)
	{
		return false;
	}

	if (UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OtherActor))
	{
		UAbilitySystemComponent* SourceASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetInstigator());
		if (!SourceASC || !DamageGEClass)
		{
			return false;
		}

		FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
		Context.AddInstigator(GetInstigator(), this);
		Context.AddSourceObject(this);

		FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageGEClass, 1.0f, Context);
		if (!SpecHandle.IsValid())
		{
			return false;
		}

		if (SetByCallerDamageTag.IsValid())
		{
			SpecHandle.Data->SetSetByCallerMagnitude(SetByCallerDamageTag, FinalDamage);
		}

		SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
		return true;
	}

	if (OtherActor->GetClass()->ImplementsInterface(UCombatTargetInterface::StaticClass()))
	{
		FDamageData DamageData;
		DamageData.Damage = FinalDamage;
		DamageData.InstigatorActor = GetInstigator();
		DamageData.HitLocation = Hit.ImpactPoint;
		return ICombatTargetInterface::Execute_ApplyDamage(OtherActor, DamageData);
	}

	return false;
}

