#include "XFRPGArrtibuteSet.h"

class UWorld;

UXFRPGAttributeSet::UXFRPGAttributeSet()
{
}

UWorld* UXFRPGAttributeSet::GetWorld() const
{
	const UObject* Outer = GetOuter();
	check(Outer);

	return Outer->GetWorld();
}

UXFRPGAbilitySystemComponent* UXFRPGAttributeSet::GetXFRPGAbilitySystemComponent() const
{
	return Cast<UXFRPGAbilitySystemComponent>(GetOwningAbilitySystemComponent());
}
