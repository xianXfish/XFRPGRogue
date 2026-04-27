#include "AnimNotifyState_NextCombo.h"
#include "XFRPGCharacterBase.h"
#include "XFRPGCharacter.h"
#include "XFRPGComboComponent.h"

UAnimNotifyState_NextCombo::UAnimNotifyState_NextCombo()
{
}

void UAnimNotifyState_NextCombo::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	//在非服务器情况下
	if (MeshComp->GetOuter() && MeshComp->GetOuter()->GetWorld() && !MeshComp->GetOuter()->GetWorld()->IsNetMode(ENetMode::NM_DedicatedServer))
	{
		if (AXFRPGCharacterBase* InCharacter = Cast<AXFRPGCharacterBase>(MeshComp->GetOuter()))
		{
			//消耗连击变量
			InCharacter->GetXFRPGComboComponent()->ResetPressed();

		}

	}
}

void UAnimNotifyState_NextCombo::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
}

void UAnimNotifyState_NextCombo::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	//非服务器端情况下
	if (MeshComp->GetOuter() && MeshComp->GetOuter()->GetWorld() && !MeshComp->GetOuter()->GetWorld()->IsNetMode(ENetMode::NM_DedicatedServer))
	{

		if (AXFRPGCharacter* InCharacter = Cast<AXFRPGCharacter>(MeshComp->GetOuter()))
		{
			//已经按下(才可进行后续动作)
			if (InCharacter->GetXFRPGComboComponent()->IsStillPressed())
			{
				InCharacter->ComboMelee();
			}

		}

	}
}
