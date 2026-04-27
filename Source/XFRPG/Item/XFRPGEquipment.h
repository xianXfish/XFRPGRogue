#pragma once

#include "CoreMinimal.h"
#include "XFRPGItem.h"

#include "XFRPGEquipment.generated.h"
class UGameplayEffect;
class AActor;
/**
 *
 */
UCLASS()
class XFRPG_API UXFRPGEquipment : public UXFRPGItem
{
	GENERATED_BODY()

public:
	/** Constructor */
	UXFRPGEquipment();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Drop)
	TSoftClassPtr<AActor> DroppedActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Drop)
	float DropImpulseStrength = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Drop)
	FName DropCollisionProfileName = NAME_None;


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Abilities)
	TSubclassOf<UGameplayEffect> GameplayEffectClass;

};
