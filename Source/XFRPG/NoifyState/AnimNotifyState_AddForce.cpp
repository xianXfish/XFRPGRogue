#include "AnimNotifyState_AddForce.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"


UAnimNotifyState_AddForce::UAnimNotifyState_AddForce()
	:Super()
	, DirectionForce(1.0f, 0.f, 0.f)
	, ForceSize(180000.f)
	, TotalDurationConsuming(0.f)
	, ForceSizeConsuming(0.f)
{



}

/**
 * @brief 动画通知状态开始时的回调函数，用于给角色添加冲量力
 * 
 * @param MeshComp 骨骼网格组件指针，触发此通知的网格组件
 * @param Animation 动画序列基类指针，当前播放的动画
 * @param TotalDuration 动画通知的总持续时间
 * @param EventReference 动画通知事件引用，包含事件相关信息
 */
void UAnimNotifyState_AddForce::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	
	// 检查并获取角色对象，然后为其添加冲量力
	if (ACharacter* InCharacter = Cast<ACharacter>(MeshComp->GetOuter()))
	{

		FVector  NewFirection = GetCurrentCharacterDirection(InCharacter);


		InCharacter->GetCharacterMovement()->AddImpulse(ForceSize * NewFirection, true);

	}

}

void UAnimNotifyState_AddForce::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
}

void UAnimNotifyState_AddForce::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (ACharacter* InCharacter = Cast<ACharacter>(MeshComp->GetOuter()))
	{
		
		InCharacter->GetCharacterMovement()->StopMovementImmediately();
	}


}

/**
 * 获取当前角色的方向向量
 * 
 * 根据角色的朝向信息和方向力设置，计算出当前应该施加的力的方向向量。
 * 该向量基于角色的前、右、上三个基础方向向量，结合DirectionForce的XYZ分量进行线性组合。
 * 
 * @param InCharacter 输入的角色对象指针，用于获取角色的朝向信息
 * @return 返回计算得到的方向向量，如果输入角色为空则返回零向量
 */
FVector UAnimNotifyState_AddForce::GetCurrentCharacterDirection(ACharacter* InCharacter)
{

	FVector V = FVector::ZeroVector;
	if (InCharacter)
	{
		// 根据DirectionForce的X分量计算前向力的贡献
		if (DirectionForce.X != 0.f)
		{
			V += InCharacter->GetActorForwardVector() * DirectionForce.X;

		}
		// 根据DirectionForce的Y分量计算右向力的贡献
		if (DirectionForce.Y != 0.f)
		{
			V += InCharacter->GetActorRightVector() * DirectionForce.Y;

		}

		// 根据DirectionForce的Z分量计算上向力的贡献
		if (DirectionForce.Z != 0.f)
		{

			V += InCharacter->GetActorUpVector() * DirectionForce.Z;
		}
	}

	return V;
}
