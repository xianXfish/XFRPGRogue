#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "DamageData.h"

#include "XFRPGCombatBlueprintLibrary.generated.h"

UCLASS()
class XFRPG_API UXFRPGCombatBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "XFRPG|Combat")
	static bool ApplyDamageFromInstigatorAttributes(AActor* TargetActor, AActor* InstigatorActor, const FGameplayTagContainer& DamageTags, FVector HitLocation);
};

