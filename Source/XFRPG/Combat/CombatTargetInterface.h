#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "DamageData.h"

#include "CombatTargetInterface.generated.h"

UINTERFACE(BlueprintType)
class XFRPG_API UCombatTargetInterface : public UInterface
{
	GENERATED_BODY()
};

class XFRPG_API ICombatTargetInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool ApplyDamage(const FDamageData& DamageData);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool IsAlive() const;
};

