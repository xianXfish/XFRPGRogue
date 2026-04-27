#include "XFRPGHitBox_ApplyGameEffect.h"

#include "Components/BoxComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "XFRPGCharacterBase.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Combat/CombatTargetInterface.h"
#include "Combat/XFRPGCombatBlueprintLibrary.h"



/**
 * @brief AXFRPGHitBox_ApplyGameEffect类的构造函数
 * @param ObjectInitializer 对象初始化器，用于初始化对象属性和子对象
 * 
 * 该构造函数初始化了一个用于RPG游戏的命中盒组件，设置其碰撞、伤害区域、
 * 投射物运动等属性，并配置了网络复制相关参数。
 */
AXFRPGHitBox_ApplyGameEffect::AXFRPGHitBox_ApplyGameEffect(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	// 禁用每帧更新
	PrimaryActorTick.bCanEverTick = false;

	// 创建并设置根组件
	HitCollisionRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("CollisionRootComponent"));
	RootComponent = HitCollisionRootComponent;

	// 创建伤害碰撞组件并附加到根组件
	HitDamage = CreateDefaultSubobject<UBoxComponent>((TEXT("HitDamage")));
	HitDamage->SetupAttachment(RootComponent);

	// 设置初始生命周期为4秒
	InitialLifeSpan = 4.f;
	
	// 启用客户端网络加载和网络复制
	bNetLoadOnClient = true;
	bReplicates = true;
	SetReplicatingMovement(true);

	// 创建投射物运动组件并配置相关参数
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	
	// 设置投射物最大速度
	ProjectileMovement->MaxSpeed = 2000.f;
	
	// 设置投射物初始速度
	ProjectileMovement->InitialSpeed = 1600.f;
	
	// 关闭重力影响，使投射物沿直线飞行
	ProjectileMovement->ProjectileGravityScale = 0.f;
	
	// 设置更新组件和启用网络复制
	ProjectileMovement->SetUpdatedComponent(RootComponent);
	ProjectileMovement->SetIsReplicated(true);
	
	// 设置默认碰撞类型为近程攻击
	HitCollisionType = EXFRPGHitCollisionType::HITCOLLISIONTYPE_SHORT_RANGE_ATTACK;
}

/**
 * @brief 初始化碰撞前的处理函数，根据不同的碰撞类型设置弹道运动参数
 * 
 * @param InMyInstigator 发起攻击的Actor对象指针
 * 
 * @note 该函数会根据HitCollisionType枚举值配置ProjectileMovement组件的不同参数
 */
void AXFRPGHitBox_ApplyGameEffect::PreInitCollision(AActor* InMyInstigator)
{
	// 检查发起攻击的Actor是否有效
	if (!InMyInstigator)
	{
		return;
	}

	// 获取攻击者的朝向作为射击方向
	FVector ShootDirection = InMyInstigator->GetActorRotation().Vector();


	// 根据不同的碰撞类型设置相应的弹道参数
	switch (HitCollisionType)
	{
	case EXFRPGHitCollisionType::HITCOLLISIONTYPE_SHORT_RANGE_ATTACK:
		// 近战攻击：禁用弹道运动
		ProjectileMovement->MaxSpeed = 0.f;
		ProjectileMovement->InitialSpeed = 0.f;
		ProjectileMovement->ProjectileGravityScale = 0.f;

		break;
	case EXFRPGHitCollisionType::HITCOLLISIONTYPE_DIRECT_LINE:
		// 直线攻击：设置初始速度方向
		RootComponent->SetWorldRotation(FRotator::ZeroRotator);
		ProjectileMovement->Velocity = ShootDirection * ProjectileMovement->InitialSpeed;

		break;
	case EXFRPGHitCollisionType::HITCOLLISIONTYPE_LINE:
		break;
	case EXFRPGHitCollisionType::HITCOLLISIONTYPE_TRACK_LINE:
		break;
	case EXFRPGHitCollisionType::HITCOLLISIONTYPE_RANGE_LINE:
		break;
	case EXFRPGHitCollisionType::HITCOLLISIONTYPE_RANGE:
		break;
	case EXFRPGHitCollisionType::HITCOLLISIONTYPE_CHAIN:
		break;
	default:
		break;
	}


}

void AXFRPGHitBox_ApplyGameEffect::HandleDamage(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	//忽略自己
	if (OtherActor != GetInstigator())
	{
		//如果目标实现了简单战斗接口
		if (!GetWorld()->IsNetMode(ENetMode::NM_Client) && OtherActor && OtherActor->GetClass()->ImplementsInterface(UCombatTargetInterface::StaticClass()))
		{
			if (AttackedTargetActors.Contains(OtherActor))
			{
				return;
			}
			UXFRPGCombatBlueprintLibrary::ApplyDamageFromInstigatorAttributes(OtherActor, GetInstigator(), FGameplayTagContainer(), SweepResult.ImpactPoint);
			AttackedTargetActors.AddUnique(OtherActor);
			return;
		}

		//拿到击中目标
		if (AXFRPGCharacterBase* InTarget = Cast<AXFRPGCharacterBase>(OtherActor))
		{
			//必须在服务器
			if (!InTarget->IsNetMode(ENetMode::NM_Client))
			{

				//已经对该对象产生伤害
				if (IsExist(InTarget))
				{
					return;
				}

				//拿到一个GAS
				if (UAbilitySystemComponent* InAbilitySystemComponent = InTarget->GetAbilitySystemComponent())
				{

					//创造一个上下文
					FGameplayEffectContextHandle EffectContext = InAbilitySystemComponent->MakeEffectContext();

					//设置发起者
					EffectContext.AddInstigator(GetInstigator(), this);
					//添加一个源目标
					EffectContext.AddSourceObject(InTarget);
				
					//创建一个实例GE， 并得到它的handle
					//GE的类，等级（默认参数用来查询等级不同造成不同的效果）
					FGameplayEffectSpecHandle EffectSpecHandle =
						InAbilitySystemComponent->MakeOutgoingSpec(EffectClass, 1, EffectContext);

					if (EffectSpecHandle.IsValid())
					{
						//应用的实例到目标
						InAbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*EffectSpecHandle.Data.Get(), InAbilitySystemComponent);
					}

					//标记为已处理
					AttackedTarget.AddUnique(InTarget);

				}
			}


		}

	}

}

UPrimitiveComponent* AXFRPGHitBox_ApplyGameEffect::GetHitDamage()
{
	return HitDamage;
}

void AXFRPGHitBox_ApplyGameEffect::SetHitDamageRelativePosition(const FVector& InNewPostion)
{
	if (UPrimitiveComponent* InHitComponent = GetHitDamage())
	{
		InHitComponent->SetRelativeLocation(InNewPostion);
	}
}

void AXFRPGHitBox_ApplyGameEffect::SetBoxExtent(const FVector& InNewBoxExtent)
{
	HitDamage->SetBoxExtent(InNewBoxExtent);
}

bool AXFRPGHitBox_ApplyGameEffect::IsExist(AXFRPGCharacterBase* InNewTaget) const
{
	for (auto& Tmp : AttackedTarget)
	{
		if (Tmp.IsValid())
		{
			if (Tmp == InNewTaget)
			{
				return true;
			}
		}
	}

	return false;
}

void AXFRPGHitBox_ApplyGameEffect::BeginPlay()
{
	Super::BeginPlay();

	if (UPrimitiveComponent* InHitComponent = GetHitDamage())
	{
		InHitComponent->SetHiddenInGame(true);
		InHitComponent->OnComponentBeginOverlap.AddDynamic(this, &AXFRPGHitBox_ApplyGameEffect::HandleDamage);

	}

}

void AXFRPGHitBox_ApplyGameEffect::Tick(float DeltaTime)
{

	Super::Tick(DeltaTime);

}
