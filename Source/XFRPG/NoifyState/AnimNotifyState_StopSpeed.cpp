// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimNotifyState_StopSpeed.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UAnimNotifyState_StopSpeed::UAnimNotifyState_StopSpeed()
	:MaxWalkSpeed(0.f)
{
}

void UAnimNotifyState_StopSpeed::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	//获取角色
	if (ACharacter* InCharacter = Cast<ACharacter>(MeshComp->GetOuter()))
	{
		//存储一份
		//获取角色的最大速度和最小行进速度
		MaxWalkSpeed = InCharacter->GetCharacterMovement()->MaxWalkSpeed;
		MinAnalogWalkSpeed = InCharacter->GetCharacterMovement()->MinAnalogWalkSpeed;
		//速度调整为0
		InCharacter->GetCharacterMovement()->MaxWalkSpeed = 0.f;
		InCharacter->GetCharacterMovement()->MinAnalogWalkSpeed = 0.f;
	}

}

void UAnimNotifyState_StopSpeed::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
}

void UAnimNotifyState_StopSpeed::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	//结束时恢复
	if (ACharacter* InCharacter = Cast<ACharacter>(MeshComp->GetOuter()))
	{
		InCharacter->GetCharacterMovement()->MaxWalkSpeed = MaxWalkSpeed;
		InCharacter->GetCharacterMovement()->MinAnalogWalkSpeed = MinAnalogWalkSpeed;
	}

}
