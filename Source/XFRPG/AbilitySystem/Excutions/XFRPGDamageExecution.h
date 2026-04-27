#pragma once

#include "GameplayEffectExecutionCalculation.h"
#include "XFRPGDamageExecution.generated.h"


class UObject;

/**
 * UXFRPGDamageExecution
 *
 *	Execution used by gameplay effects to apply damage to the health attributes.
 */

UCLASS()
class UXFRPGDamageExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:

	UXFRPGDamageExecution();

protected:

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;

};