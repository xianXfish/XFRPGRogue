#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

#include "XFRPGPlayerController.generated.h"

class AXFRPGPlayerState;
class UXFRPGAbilitySystemComponent;
class AXFRPGHUD;
class UUserWidget;

class UXFRPGNumberPopComponent_UMG;
class UXFRPGNumberPopComponent;

UCLASS(Config = Game, Meta = (ShortTooltip = "The base player controller class used by this project."))
class XFRPG_API AXFRPGPlayerController : public APlayerController
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "XFRPG|DamgeNum", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UXFRPGNumberPopComponent_UMG> NumberPopComponent;


public:

	AXFRPGPlayerController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	UFUNCTION(BlueprintCallable, Category = "XFRPG|PlayerController")
	AXFRPGPlayerState* GetXFRPGPlayerState() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|PlayerController")
	UXFRPGAbilitySystemComponent* GetXFRPGAbilitySystemComponent() const;
	UFUNCTION(BlueprintCallable, Category = "XFRPG|PlayerController")
	UXFRPGNumberPopComponent* GetXFRPGNumberPopComponent() const;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|PlayerController")
	AXFRPGHUD* GetXFRPGHUD() const;



	//~APlayerController interface
	virtual void PostProcessInput(const float DeltaTime, const bool bGamePaused) override;

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnRep_Pawn() override;

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Death")
	void RequestRestart();

	UFUNCTION(BlueprintCallable, Category = "XFRPG|Rogue|Death")
	void RequestQuit();

	UPROPERTY(EditDefaultsOnly, Category = "XFRPG|Rogue|Death")
	TSubclassOf<UUserWidget> DeathScreenWidgetClass;

private:
	void BindToPawnDeath();

	void CleanupDeathScreenUI();

	UFUNCTION()
	void HandlePawnDeathFinished(AActor* OwningActor);

	UFUNCTION(Server, Reliable)
	void ServerRequestRestart();

	void RestartLevelInternal();

	UPROPERTY()
	TObjectPtr<UUserWidget> DeathScreenWidget;

};
