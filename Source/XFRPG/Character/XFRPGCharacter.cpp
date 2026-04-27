// 版权所有 Epic Games, Inc. 保留所有权利。


#include "XFRPGCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

#include "XFRPGGameplayTag.h"
#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGComboComponent.h"


#include "XFRPGPlayerController.h"


DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// AXFRPG角色


AXFRPGCharacter::AXFRPGCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 碰撞
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// 俯视角一般不需要控制器旋转驱动角色
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// 移动：保持“面向移动方向”最省事
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 720.f, 0.f);

	MoveComp->JumpZVelocity = 700.f;
	MoveComp->AirControl = 0.35f;
	MoveComp->MaxWalkSpeed = 500.f;
	MoveComp->MinAnalogWalkSpeed = 20.f;
	MoveComp->BrakingDecelerationWalking = 2000.f;
	MoveComp->BrakingDecelerationFalling = 1500.f;

	// ---------- 俯视第三人称相机 ----------
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);

	// 俯视参数（你可以按手感调）
	CameraBoom->TargetArmLength = 1000.f;                 // 抬高距离
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f)); // 向下俯视
	CameraBoom->bUsePawnControlRotation = false;          // 固定相机，不跟随控制器
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;                 // 避免镜头被场景顶来顶去抖动

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// ---------- 射击预留：枪口组件 ----------
	//Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	//Muzzle->SetupAttachment(RootComponent);
	//Muzzle->SetRelativeLocation(FVector(50.f, 0.f, 60.f)); // 先给个大概位置，后续可改/挂Socket
}

void AXFRPGCharacter::BeginPlay()
{
	// 调用基类  

	Super::BeginPlay();
}

//////////////////////////////////////////////////////////////////////////
// Input


void AXFRPGCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Add Input Mapping Context
	//获取PlayerController

	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		//从player controller中获取subsystem

		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
	
	// 设置动作绑定

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// 跳跃

		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AXFRPGCharacter::ActiveJump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AXFRPGCharacter::UnActiveJump);

		// 移动

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AXFRPGCharacter::Move);

		// 寻找

		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AXFRPGCharacter::Look);
		// 近战

		EnhancedInputComponent->BindAction(MeleeAction, ETriggerEvent::Started, this, &AXFRPGCharacter::ActiveMelee);

		EnhancedInputComponent->BindAction(AirAttackAction, ETriggerEvent::Started, this, &AXFRPGCharacter::AirAttack);

		// 1

		EnhancedInputComponent->BindAction(KeyAction_1, ETriggerEvent::Started, this, &AXFRPGCharacter::Key_1);

		// 2

		EnhancedInputComponent->BindAction(KeyAction_2, ETriggerEvent::Started, this, &AXFRPGCharacter::Key_2);

		// 3

		EnhancedInputComponent->BindAction(KeyAction_3, ETriggerEvent::Started, this, &AXFRPGCharacter::Key_3);

		// 4

		EnhancedInputComponent->BindAction(KeyAction_4, ETriggerEvent::Started, this, &AXFRPGCharacter::Key_4);

		// 选项卡

		EnhancedInputComponent->BindAction(KeyAction_Tab, ETriggerEvent::Started, this, &AXFRPGCharacter::Key_Tab);

	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AXFRPGCharacter::Move(const FInputActionValue& Value)
{
	// 输入是一个 Vector2D

	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// 找出前进的方向

		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// 向前向量

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	
		// 得到正确的向量 

		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// 添加动作 

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AXFRPGCharacter::Look(const FInputActionValue& Value)
{
	// 输入是一个 Vector2D

	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// 将偏航和俯仰输入添加到控制器

		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AXFRPGCharacter::ActiveJump()
{
	
	//找到jump的tag

	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.Jump"), true);

	//Call the "press" function of the asc component and pass in the corresponding 'tag'

	GetXFRPGAbilitySystemComponent()->AbilityInputTagPressed(InputTag);


}

void AXFRPGCharacter::UnActiveJump()
{

	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.Jump"), true);

	GetXFRPGAbilitySystemComponent()->AbilityInputTagReleased(InputTag);

}

void AXFRPGCharacter::ActiveMelee()
{
	//Set 'pressed'

	GetXFRPGComboComponent()->SetPressed();
	//找到melee的tag

	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.Melee"), true);
	// Call the "press" function of the ASC component and pass in the corresponding 'tag'

	GetXFRPGAbilitySystemComponent()->AbilityInputTagPressed(InputTag);
}

void AXFRPGCharacter::AirAttack()
{
	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.AirAttack"), true);

	GetXFRPGAbilitySystemComponent()->AbilityInputTagPressed(InputTag);
}

void AXFRPGCharacter::Key_1()
{
	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.Key.1"), true);

	GetXFRPGAbilitySystemComponent()->AbilityInputTagPressed(InputTag);
}

void AXFRPGCharacter::Key_2()
{
	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.Key.2"), true);

	GetXFRPGAbilitySystemComponent()->AbilityInputTagPressed(InputTag);
}

void AXFRPGCharacter::Key_3()
{
	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.Key.3"), true);

	GetXFRPGAbilitySystemComponent()->AbilityInputTagPressed(InputTag);
}

void AXFRPGCharacter::Key_4()
{
	FGameplayTag InputTag = XFRPGGameplayTags::FindTagByString(TEXT("InputTag.Key.4"), true);

	GetXFRPGAbilitySystemComponent()->AbilityInputTagPressed(InputTag);
}

void AXFRPGCharacter::Key_Tab()
{
	//Get whether the mouse is displayed

	bool bShowMouse = GetXFRPGPlayerController()->bShowMouseCursor;
	//Change mouse display

	GetXFRPGPlayerController()->SetShowMouseCursor(!bShowMouse);

}

void AXFRPGCharacter::ComboMelee()
{
	//in your own client

	if (GetLocalRole() == ENetRole::ROLE_AutonomousProxy)
	{
		//Stop the last combo to facilitate the next one

		GetAbilitySystemComponent()->StopMontageIfCurrent(*GetXFRPGComboComponent()->GetLastPlayAnimMontage());

		ActiveMelee();

	}
}
