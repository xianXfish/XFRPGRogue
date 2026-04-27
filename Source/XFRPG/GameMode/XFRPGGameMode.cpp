// Copyright Epic Games, Inc. All Rights Reserved.
#include "XFRPGGameMode.h"



#include "XFRPGGameState.h"

#include "XFRPGPlayerController.h"
#include "XFRPGPlayerState.h"
#include "XFRPGCharacter.h"

#include "XFRPGHUD.h"

#include "UObject/ConstructorHelpers.h"
/**
 * @brief AXFRPGGameMode构造函数
 * @details 初始化游戏模式的各种类配置，包括游戏状态、玩家控制器、玩家状态、默认Pawn和HUD类
 * @param 无
 * @return 无
 */
AXFRPGGameMode::AXFRPGGameMode()
{
	// 设置游戏状态类
	GameStateClass = AXFRPGGameState::StaticClass();

	// 设置玩家控制器类
	PlayerControllerClass = AXFRPGPlayerController::StaticClass();
	
	// 设置玩家状态类
	PlayerStateClass = AXFRPGPlayerState::StaticClass();
	
	// 设置默认Pawn类（玩家角色）
	DefaultPawnClass = AXFRPGCharacter::StaticClass();

	// 设置HUD类
	HUDClass = AXFRPGHUD::StaticClass();

}