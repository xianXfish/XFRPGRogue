#include "XFRPGCombatBlueprintLibrary.h"

#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"

#include "CombatTargetInterface.h"
#include "XFRPGCharacterArrtibuteSet.h"

bool UXFRPGCombatBlueprintLibrary::ApplyDamageFromInstigatorAttributes(AActor* TargetActor, AActor* InstigatorActor, const FGameplayTagContainer& DamageTags, FVector HitLocation)
{
	if (!TargetActor || !InstigatorActor)
	{
		return false;
	}

	if (!TargetActor->HasAuthority())
	{
		return false;
	}

	if (!TargetActor->GetClass()->ImplementsInterface(UCombatTargetInterface::StaticClass()))
	{
		return false;
	}

	UAbilitySystemComponent* InstigatorASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(InstigatorActor);
	if (!InstigatorASC)
	{
		return false;
	}

	const UXFRPGCharacterArrtibuteSet* AttrSet = InstigatorASC->GetSet<UXFRPGCharacterArrtibuteSet>();
	if (!AttrSet)
	{
		return false;
	}

	FDamageData DamageData;
	DamageData.Damage = AttrSet->GetAttack();
	DamageData.InstigatorActor = InstigatorActor;
	DamageData.DamageTags = DamageTags;
	DamageData.HitLocation = HitLocation;

	return ICombatTargetInterface::Execute_ApplyDamage(TargetActor, DamageData);
}

