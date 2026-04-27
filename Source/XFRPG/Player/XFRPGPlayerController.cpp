#include "XFRPGPlayerController.h"

#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGCharacterBase.h"
#include "XFRPGPlayerState.h"
#include "XFRPGHUD.h"
#include "XFRPGNumberPopComponent_UMG.h"
#include "XFRPGHealthComponent.h"

#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
AXFRPGPlayerController::AXFRPGPlayerController(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{


	//伤害数字弹出组件组件
	NumberPopComponent = CreateDefaultSubobject<UXFRPGNumberPopComponent_UMG>(TEXT("NumberPopComponent"));
	NumberPopComponent->SetIsReplicated(false);

}

void AXFRPGPlayerController::BeginPlay()
{
	Super::BeginPlay();
	CleanupDeathScreenUI();
	BindToPawnDeath();
}

void AXFRPGPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	CleanupDeathScreenUI();
	BindToPawnDeath();
}

void AXFRPGPlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();
	CleanupDeathScreenUI();
	BindToPawnDeath();
}

AXFRPGPlayerState* AXFRPGPlayerController::GetXFRPGPlayerState() const
{
	return CastChecked<AXFRPGPlayerState>(PlayerState, ECastCheckedType::NullAllowed);
}

UXFRPGAbilitySystemComponent* AXFRPGPlayerController::GetXFRPGAbilitySystemComponent() const
{
	if (const AXFRPGPlayerState* PS = GetXFRPGPlayerState())
	{
		return PS->GetXFRPGAbilitySystemComponent();
	}

	AXFRPGCharacterBase* XFRPGCharacter = Cast<AXFRPGCharacterBase>(GetPawn());
	if (XFRPGCharacter)
	{
		return XFRPGCharacter->GetXFRPGAbilitySystemComponent();
	}

	return nullptr;
}

UXFRPGNumberPopComponent* AXFRPGPlayerController::GetXFRPGNumberPopComponent() const
{
	return NumberPopComponent;
}

AXFRPGHUD* AXFRPGPlayerController::GetXFRPGHUD() const
{
	return CastChecked<AXFRPGHUD>(GetHUD(), ECastCheckedType::NullAllowed);
}


void AXFRPGPlayerController::PostProcessInput(const float DeltaTime, const bool bGamePaused)
{
	if (UXFRPGAbilitySystemComponent* XFRPGASC = GetXFRPGAbilitySystemComponent())
	{
		XFRPGASC->ProcessAbilityInput(DeltaTime, bGamePaused);
	}

	Super::PostProcessInput(DeltaTime, bGamePaused);

}

void AXFRPGPlayerController::BindToPawnDeath()
{
	if (!IsLocalController())
	{
		return;
	}

	if (AXFRPGCharacterBase* InPawn = Cast<AXFRPGCharacterBase>(GetPawn()))
	{
		if (UXFRPGHealthComponent* HealthComp = InPawn->GetXFRPGHealthComponent())
		{
			//移除之前绑定的
			HealthComp->OnDeathFinished.RemoveDynamic(this, &ThisClass::HandlePawnDeathFinished);
			HealthComp->OnDeathFinished.AddDynamic(this, &ThisClass::HandlePawnDeathFinished);
		}
	}
}

void AXFRPGPlayerController::CleanupDeathScreenUI()
{
	if (!IsLocalController())
	{
		return;
	}

	if (DeathScreenWidget)
	{
		DeathScreenWidget->RemoveFromParent();
		DeathScreenWidget = nullptr;
	}

	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}

void AXFRPGPlayerController::HandlePawnDeathFinished(AActor* OwningActor)
{
	if (!IsLocalController() || DeathScreenWidget)
	{
		return;
	}

	if (!DeathScreenWidgetClass)
	{
		return;
	}

	DeathScreenWidget = CreateWidget<UUserWidget>(this, DeathScreenWidgetClass);
	if (!DeathScreenWidget)
	{
		return;
	}

	
	DeathScreenWidget->AddToViewport(1000);

	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(DeathScreenWidget->TakeWidget());
	SetInputMode(Mode);
}

void AXFRPGPlayerController::RequestRestart()
{
	CleanupDeathScreenUI();

	if (HasAuthority())
	{
		RestartLevelInternal();
		return;
	}

	ServerRequestRestart();
}

void AXFRPGPlayerController::ServerRequestRestart_Implementation()
{
	RestartLevelInternal();
}

void AXFRPGPlayerController::RestartLevelInternal()
{
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	if (LevelName.IsEmpty())
	{
		return;
	}

	UGameplayStatics::OpenLevel(this, FName(*LevelName), true);
}

void AXFRPGPlayerController::RequestQuit()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
