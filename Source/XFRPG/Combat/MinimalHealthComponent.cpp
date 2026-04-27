#include "MinimalHealthComponent.h"

#include "Engine/World.h"
#include "TimerManager.h"

UMinimalHealthComponent::UMinimalHealthComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	CurrentHealth = MaxHealth;
}

void UMinimalHealthComponent::InitializeHealth(float InMaxHealth)
{
	MaxHealth = FMath::Max(0.0f, InMaxHealth);
	CurrentHealth = MaxHealth;
	bDead = (CurrentHealth <= 0.0f);
	OnHealthChanged.Broadcast(CurrentHealth, 0.0f);
}

bool UMinimalHealthComponent::ApplyDamage(float Damage, AActor* InstigatorActor)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}

	if (bDead)
	{
		return false;
	}

	const float AppliedDamage = FMath::Max(0.0f, Damage);
	if (AppliedDamage <= 0.0f)
	{
		return false;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - AppliedDamage, 0.0f, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, CurrentHealth - OldHealth);

	if (CurrentHealth <= 0.0f)
	{
		bDead = true;
		OnDeathStarted.Broadcast(GetOwner());
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::FinishDeath);
	}

	return true;
}

bool UMinimalHealthComponent::IsAlive() const
{
	return (!bDead && CurrentHealth > 0.0f);
}

float UMinimalHealthComponent::GetHealth() const
{
	return CurrentHealth;
}

void UMinimalHealthComponent::FinishDeath()
{
	if (GetOwner())
	{
		OnDeathFinished.Broadcast(GetOwner());
	}
}

