#pragma once

#include "GameplayEffectExecutionCalculation.h"
#include "XFRPGDamageExecution_Air.generated.h"

class UObject;


/**
 * UXFRPGDamageExecution_Air
 *
 *	Execution used by gameplay effects to apply damage to the health attributes.
 */
UCLASS()
class UXFRPGDamageExecution_Air : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:

	UXFRPGDamageExecution_Air();

protected:

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
