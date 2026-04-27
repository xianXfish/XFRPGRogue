#include "XFRPGComboComponent.h"

UXFRPGComboComponent::UXFRPGComboComponent(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UXFRPGComboComponent::GetComboIndex()
{
	return ComboIndex;
}

UAnimMontage* UXFRPGComboComponent::GetComboAnimMontage()
{
	//更新"上次使用Montage“变量
	LastPlayMontage = ComboMontages[ComboIndex];

	//返回montage
	return ComboMontages[ComboIndex];
}

UAnimMontage* UXFRPGComboComponent::GetLastPlayAnimMontage()
{
	return LastPlayMontage;
}

void UXFRPGComboComponent::UpdateComboIndex()
{
	ComboIndex++;

	if (ComboIndex > ComboMaxIndex)
	{
		ComboIndex = 0;
	}

}

void UXFRPGComboComponent::ResetComboIndex()
{
	ComboIndex = 0;
}

void UXFRPGComboComponent::SetPressed()
{
	bShortPress = true;
}

void UXFRPGComboComponent::ResetPressed()
{
	bShortPress = false;
}

bool UXFRPGComboComponent::IsStillPressed()
{
	return bShortPress;
}

void UXFRPGComboComponent::BeginPlay()
{
	Super::BeginPlay();

	check(ComboMontages.Num() > 0);

	ComboMaxIndex = ComboMontages.Num() - 1;
}
