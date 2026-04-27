#pragma once

#include "AbilitySystemComponent.h"

#include "XFRPGAbilitySystemComponent.generated.h"

UCLASS()
class XFRPG_API UXFRPGAbilitySystemComponent : public UAbilitySystemComponent
{

	GENERATED_BODY()

public:

	UXFRPGAbilitySystemComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//
	void AbilityInputTagPressed(const FGameplayTag& InputTag);
	//
	void AbilityInputTagReleased(const FGameplayTag& InputTag);

	//处理GA输入
	void ProcessAbilityInput(float DeltaTime, bool bGamePaused);

	//清理GA输入
	void ClearAbilityInput();

protected:
	//重写
	virtual void AbilitySpecInputPressed(FGameplayAbilitySpec& Spec) override;
	virtual void AbilitySpecInputReleased(FGameplayAbilitySpec& Spec) override;

protected:

	// Handles to abilities that had their input pressed this frame.
	TArray<FGameplayAbilitySpecHandle> InputPressedSpecHandles;

	// Handles to abilities that had their input released this frame.
	TArray<FGameplayAbilitySpecHandle> InputReleasedSpecHandles;

	// Handles to abilities that have their input held.
	TArray<FGameplayAbilitySpecHandle> InputHeldSpecHandles;

};