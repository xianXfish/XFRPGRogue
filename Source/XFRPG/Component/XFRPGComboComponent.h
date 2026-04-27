#pragma once

#include "CoreMinimal.h"
#include "XFRPGComponentBase.h"
#include "XFRPGComboComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class XFRPG_API UXFRPGComboComponent : public UXFRPGComponentBase
{
	GENERATED_BODY()


public:
	UXFRPGComboComponent(const FObjectInitializer& ObjectInitializer);


	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	int32 GetComboIndex();

	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	UAnimMontage* GetComboAnimMontage();

	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	UAnimMontage* GetLastPlayAnimMontage();

	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	void UpdateComboIndex();

	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	void ResetComboIndex();

	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	void SetPressed();

	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	void ResetPressed();

	UFUNCTION(BlueprintCallable, Category = "XF|Fight|Combo")
	bool IsStillPressed();

protected:

	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "XF|Fight|Combo")
	TArray<UAnimMontage*> ComboMontages;

	UPROPERTY();
	UAnimMontage* LastPlayMontage = nullptr;

	int32 ComboIndex = 0;

	int32 ComboMaxIndex = 0;

	bool bShortPress = false;


};