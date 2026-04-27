#pragma once


#include "Components/ControllerComponent.h"
#include "GameplayTagContainer.h"
#include "XFRPGNumberPopComponent.h"

#include "XFRPGNumberPopComponent_UMG.generated.h"

class AXFRPGDamageNumActor;

UCLASS(Blueprintable, Meta = (BlueprintSpawnableComponent))
class UXFRPGNumberPopComponent_UMG : public UXFRPGNumberPopComponent
{
	GENERATED_BODY()

public:

	UXFRPGNumberPopComponent_UMG(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Adds a damage number to the damage number list for visualization */
	virtual void AddNumberPop(const FXFRPGNumberPopRequest& NewRequest);

protected:

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "XFRPG|DamgeNum", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<AXFRPGDamageNumActor> NumPopActorClass;



};