#include "AnimNotify_Attack.h"
#include "XFRPGHitBox.h"


UAnimNotify_Attack::UAnimNotify_Attack()
{

	HitObjectClass = AXFRPGHitBox::StaticClass();
	BoxExtent = FVector(32.f);
	LifeTime = 4.0f;
	//去骨骼里面添加这个插槽
	InSocketName = TEXT("OpenFire");

}

FString UAnimNotify_Attack::GetNotifyName_Implementation() const
{
	return Super::GetNotifyName_Implementation();
}

/**
 * @brief 动画通知回调函数，在动画播放到特定时间点时触发，用于生成攻击判定区域（HitBox）。
 *
 * 该函数会在指定骨骼位置生成一个攻击判定区域 Actor，并根据配置设置其属性，
 * 如碰撞体大小、生命周期、附加关系等。仅在服务器上生成以避免客户端预测问题。
 *
 * @param MeshComp 触发动画通知的骨骼网格组件，通常为角色的 SkeletalMeshComponent。
 * @param Animation 当前播放的动画序列或混合空间。
 * @param EventReference 动画通知事件的引用信息，用于调试和追踪。
 */
void UAnimNotify_Attack::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{

	Super::Notify(MeshComp, Animation, EventReference);

	// 获取拥有该网格组件的角色 Actor
	if (AActor* InCharacter = Cast<AActor>(MeshComp->GetOuter()))
	{

		// 获取指定骨骼的坐标和旋转
		FVector ComponentLocation = MeshComp->GetSocketLocation(InSocketName);
		FRotator ComponentRotation = MeshComp->GetSocketRotation(InSocketName);

		// 只在服务器上生成攻击判定区域，防止客户端重复创建
		if (!InCharacter->GetWorld()->IsNetMode(ENetMode::NM_Client))
		{

			// 使用四元数构建变换，注意旋转偏移的叠加方式
			FTransform Transform((ComponentRotation + RotationOffset).Quaternion(), ComponentLocation);

			// 延迟生成攻击判定区域 Actor，允许在生成前设置属性
			if (AXFRPGHitBox* HitCollision = InCharacter->GetWorld()->SpawnActorDeferred<AXFRPGHitBox>(
				HitObjectClass,                          // 要生成的类（HitBox 类）
				Transform,                               // 初始位置和旋转
				NULL,                                    // 拥有者（Owner），这里传空
				Cast<APawn>(InCharacter),                // Instigator（攻击发起者）
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn // 碰撞生成策略
			))
			{

				// 设置 Buff 标签
				HitCollision->SetBuffs(BuffTags);

				// 设置碰撞盒大小
				HitCollision->SetBoxExtent(BoxExtent);

				// 设置伤害区域相对位置偏移
				FVector RelativeLocation = HitCollision->GetHitDamage()->GetRelativeLocation();
				HitCollision->SetHitDamageRelativePosition(RelativeLocation + RelativeOffsetLocation);

				// 设置生命周期
				HitCollision->SetLifeSpan(LifeTime);

				// 完成 Actor 的生成过程
				HitCollision->FinishSpawning(Transform);

				// 若启用绑定，则将攻击判定区域附加到骨骼上
				if (bBind)
				{
					HitCollision->AttachToComponent(MeshComp, FAttachmentTransformRules::SnapToTargetNotIncludingScale, InSocketName);
				}

			}
		}
	}

}