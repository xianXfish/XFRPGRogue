#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/GameFrameworkComponent.h"

#include "XFRPGComponentBase.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class XFRPG_API UXFRPGComponentBase : public UGameFrameworkComponent
{
	GENERATED_BODY()

public:

	// Sets default values for this component's properties
	UXFRPGComponentBase(const FObjectInitializer& ObjectInitializer);

};