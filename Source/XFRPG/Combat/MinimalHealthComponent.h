#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "MinimalHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMinimalHealthChanged, float, NewHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMinimalDeathEvent, AActor*, OwningActor);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class XFRPG_API UMinimalHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMinimalHealthComponent(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable)
	FMinimalHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable)
	FMinimalDeathEvent OnDeathStarted;

	UPROPERTY(BlueprintAssignable)
	FMinimalDeathEvent OnDeathFinished;

	UFUNCTION(BlueprintCallable)
	void InitializeHealth(float InMaxHealth);

	UFUNCTION(BlueprintCallable)
	bool ApplyDamage(float Damage, AActor* InstigatorActor);

	UFUNCTION(BlueprintCallable)
	bool IsAlive() const;

	UFUNCTION(BlueprintCallable)
	float GetHealth() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth = 50.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	float CurrentHealth = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	bool bDead = false;

private:
	void FinishDeath();
};

