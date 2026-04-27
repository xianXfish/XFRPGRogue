#pragma once

#include "CoreMinimal.h"

#include "XFRPGItem.h"
#include "XFRPGPotion.generated.h"


class UXFRPGGameplayAbility;

UCLASS()
class XFRPG_API UXFRPGPotion : public UXFRPGItem
{
	GENERATED_BODY()
public:
	/** Constructor */
	UXFRPGPotion();

public:
	
	/** Ability to grant if this item is slotted */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TSubclassOf<UXFRPGGameplayAbility> GrantedAbility;

	/** Ability level this item grants. <= 0 means the character level */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	int32 AbilityLevel;



};