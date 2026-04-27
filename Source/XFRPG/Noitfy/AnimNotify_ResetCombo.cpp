#include "AnimNotify_ResetCombo.h"

#include "XFRPGCharacterBase.h"
#include "XFRPGComboComponent.h"
UAnimNotify_ResetCombo::UAnimNotify_ResetCombo()
{
}

FString UAnimNotify_ResetCombo::GetNotifyName_Implementation() const
{
	return Super::GetNotifyName_Implementation();
}

void UAnimNotify_ResetCombo::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (AXFRPGCharacterBase* XFRPGCharacterBase = Cast<AXFRPGCharacterBase>(MeshComp->GetOuter()))
	{
		XFRPGCharacterBase->GetXFRPGComboComponent()->ResetComboIndex();

	}
}
