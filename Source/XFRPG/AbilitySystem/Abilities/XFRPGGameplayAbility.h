#pragma once

#include "Abilities/GameplayAbility.h"

#include "XFRPGGameplayAbility.generated.h"

//前向声明 
class UXFRPGAbilitySystemComponent;
class AXFRPGCharacterBase;
class AXFRPGPlayerController;

//(这是一个抽象的基类，在编辑器中不会显示 Input 分类的属性，并且在悬停时会提示“这是本项目的基础 Gameplay Ability 类”。)
UCLASS(Abstract, HideCategories = Input, Meta = (ShortTooltip = "The base gameplay ability class used by this project."))
class XFRPG_API UXFRPGGameplayAbility : public UGameplayAbility
{

	GENERATED_BODY()

public:

	UXFRPGGameplayAbility(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Ability")
	bool bActivateOnGranted = false;


	UFUNCTION(BlueprintCallable, Category = "Lyra|Ability")
	UXFRPGAbilitySystemComponent* GetXFRPGAbilitySystemComponentFromActorInfo() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Ability")
	AXFRPGPlayerController* GetXFRPGPlayerControllerFromActorInfo() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Ability")
	AController* GetControllerFromActorInfo() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Ability")
	AXFRPGCharacterBase* GetXFRPGCharacterFromActorInfo() const;


};
