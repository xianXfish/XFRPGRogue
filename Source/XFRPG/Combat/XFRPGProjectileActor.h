#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"

#include "XFRPGProjectileActor.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UGameplayEffect;

UCLASS()
class XFRPG_API AXFRPGProjectileActor : public AActor
{
	GENERATED_BODY()

public:
	AXFRPGProjectileActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	void InitProjectile(const FVector& InShootDirection, float InFinalDamage, int32 InPierceCount, TSubclassOf<UGameplayEffect> InDamageGEClass, FGameplayTag InSetByCallerDamageTag);

	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	float InitialSpeed = 1600.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	float LifeSeconds = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile")
	float CollisionRadius = 12.0f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool ApplyDamageToActor(AActor* OtherActor, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY()
	TSubclassOf<UGameplayEffect> DamageGEClass;

	UPROPERTY()
	FGameplayTag SetByCallerDamageTag;

	UPROPERTY()
	float FinalDamage = 0.0f;

	UPROPERTY()
	int32 PierceRemaining = 0;

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> HitActors;

	FVector ShootDirection = FVector::ForwardVector;
};

