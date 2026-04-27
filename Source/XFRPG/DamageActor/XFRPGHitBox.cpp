#include "XFRPGHitBox.h"

#include "Components/BoxComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "XFRPGCharacterBase.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Combat/CombatTargetInterface.h"
#include "Combat/XFRPGCombatBlueprintLibrary.h"




/**
 * @brief 构造函数，初始化碰撞组件、伤害区域以及生命周期等属性。
 *
 * 初始化内容包括：
 * - 设置该Actor不可每帧更新（bCanEverTick = false）
 * - 创建根组件 SceneComponent 和 BoxComponent 用于检测重叠
 * - 设置初始生命时间为4秒
 * - 关闭客户端加载和网络复制功能
 */
AXFRPGHitBox::AXFRPGHitBox(const FObjectInitializer& ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;

	HitCollisionRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("CollisionRootComponent"));
	RootComponent = HitCollisionRootComponent;

	HitDamage = CreateDefaultSubobject<UBoxComponent>((TEXT("HitDamage")));
	HitDamage->SetupAttachment(RootComponent);

	InitialLifeSpan = 4.f;
	bNetLoadOnClient = false;
	bReplicates = false;

}

/**
 * @brief 处理与其他物体的重叠事件，并触发伤害逻辑。
 *
 * 当发生重叠时，会判断是否是合法的目标角色并执行以下操作：
 * - 排除自身作为目标
 * - 检查调用者是否为有效的角色类型
 * - 验证当前运行环境是否在服务器端
 * - 发送 Gameplay Event 到 Ability System 进行伤害或状态施加
 * - 记录已攻击过的角色以避免重复处理
 *
 * @param OverlappedComponent 被重叠的组件（本体）
 * @param OtherActor 与之重叠的另一个 Actor
 * @param OtherComp 其他 Actor 上参与重叠的组件
 * @param OtherBodyIndex 其他物理体索引（未使用）
 * @param bFromSweep 是否由 sweep 引发的重叠
 * @param SweepResult 包含碰撞信息的结果结构体
 */
void AXFRPGHitBox::HandleDamage(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	//首先排除自己  在通知攻击函数里面传入， 是谁生成了它
	if (GetInstigator() != OtherActor)
	{
		if (AXFRPGCharacterBase* InPawn = Cast<AXFRPGCharacterBase>(GetInstigator()))
		{
			//如果该Actor继承了普通战斗接口（不走ASC）
			if (!InPawn->IsNetMode(ENetMode::NM_Client) && OtherActor && OtherActor->GetClass()->ImplementsInterface(UCombatTargetInterface::StaticClass()))
			{
				if (AttackedTargetActors.Contains(OtherActor))
				{
					return;
				}
				UXFRPGCombatBlueprintLibrary::ApplyDamageFromInstigatorAttributes(OtherActor, GetInstigator(), FGameplayTagContainer(), SweepResult.ImpactPoint);
				AttackedTargetActors.AddUnique(OtherActor);
				return;
			}

			if (AXFRPGCharacterBase* InTarget = Cast<AXFRPGCharacterBase>(OtherActor))
			{
				//必须在服务器
				if (!InPawn->IsNetMode(ENetMode::NM_Client))
				{
					//传给GAS的事件数据
					FGameplayEventData EventData;
					EventData.Instigator = GetInstigator();
					EventData.Target = InTarget;
					//已经对该对象产生伤害
					if (IsExist(InTarget))
					{
						return;
					}
					if (!BuffsTags.IsEmpty()) //BuffTags
					{
						for (auto& Tmp : BuffsTags)
						{
							//数据上的处理 受伤 //激活GA的命中事件
							UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(GetInstigator(), Tmp.Last(), EventData);
						}
					}
					//标记为已处理
					AttackedTarget.AddUnique(InTarget);
				}
			}
		}
	}
}

/**
 * @brief 获取负责造成伤害的碰撞组件指针。
 *
 * @return 返回指向 UPrimitiveComponent 类型的 HitDamage 成员变量的指针。
 */
UPrimitiveComponent* AXFRPGHitBox::GetHitDamage()
{
	return HitDamage;
}

/**
 * @brief 设置伤害碰撞盒相对于父组件的位置。
 *
 * @param InNewPostion 新的相对位置向量
 */
void AXFRPGHitBox::SetHitDamageRelativePosition(const FVector& InNewPostion)
{
	if (UPrimitiveComponent* InHitComponent = GetHitDamage())
	{
		InHitComponent->SetRelativeLocation(InNewPostion);
	}
}

/**
 * @brief 设置伤害碰撞盒的尺寸大小。
 *
 * @param InNewBoxExtent 新的盒子范围向量（X,Y,Z分别表示各轴半长）
 */
void AXFRPGHitBox::SetBoxExtent(const FVector& InNewBoxExtent)
{
	HitDamage->SetBoxExtent(InNewBoxExtent);
}

/**
 * @brief 检查指定角色是否已经被此攻击盒处理过。
 *
 * 遍历 AttackedTarget 数组检查是否存在有效且匹配的角色引用。
 *
 * @param InNewTaget 待查询的角色实例指针
 * @return 若存在则返回 true，否则返回 false
 */
bool AXFRPGHitBox::IsExist(AXFRPGCharacterBase* InNewTaget) const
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

/**
 * @brief 开始游戏时调用，设置碰撞组件隐藏并在游戏中启用重叠监听。
 *
 * 主要任务：
 * - 将 HitDamage 组件设为在游戏中不可见
 * - 注册 OnComponentBeginOverlap 动态委托到 HandleDamage 函数上
 */
void AXFRPGHitBox::BeginPlay()
{
	Super::BeginPlay();

	if (UPrimitiveComponent* InHitComponent = GetHitDamage())
	{
		InHitComponent->SetHiddenInGame(true);
		InHitComponent->OnComponentBeginOverlap.AddDynamic(this, &AXFRPGHitBox::HandleDamage);

	}


}

void AXFRPGHitBox::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}


