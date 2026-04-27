#include "XFRPGNumberPopComponent_UMG.h"
#include "XFRPGNumberPopActor.h"
UXFRPGNumberPopComponent_UMG::UXFRPGNumberPopComponent_UMG(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{




}

/**
 * @brief 添加一个数字弹出效果到UMG组件中
 * 
 * 该函数负责创建并显示一个数字弹出效果，通常用于显示伤害数值或其他游戏数值变化。
 * 它会检查控制器是否为本地控制器，如果不是则忽略请求，防止在监听服务器上出现重复显示。
 * 同时会对显示位置进行随机偏移处理，并创建相应的数字显示Actor。
 * 
 * @param NewRequest 包含数字弹出请求信息的结构体，包含要显示的数字、颜色和世界位置等信息
 */
void UXFRPGNumberPopComponent_UMG::AddNumberPop(const FXFRPGNumberPopRequest& NewRequest)
{
	// 过滤掉远程玩家的请求，防止在监听服务器主机上出现多个重复的弹出效果
	if (APlayerController* PC = GetOwner<APlayerController>())
	{
		if (!PC->IsLocalController())
		{
			return;
		}
	}

	// 计算数字显示的位置，基于摄像机位置进行偏移处理
	FTransform CameraTransform;
	FVector NumberLocation(NewRequest.WorldLocation);

	if (APlayerController* PC = GetOwner<APlayerController>())
	{
		if (APlayerCameraManager* PlayerCameraManager = PC->PlayerCameraManager)
		{
			CameraTransform = FTransform(PlayerCameraManager->GetCameraRotation(), PlayerCameraManager->GetCameraLocation());

			FVector LocationOffset(ForceInitToZero);

			const float RandomMagnitude = 5.0f; //@TODO: Make this style driven
			LocationOffset += FMath::RandPointInBox(FBox(FVector(-RandomMagnitude), FVector(RandomMagnitude)));

			NumberLocation += LocationOffset;
		}
	}

	// 在世界中生成数字弹出Actor并设置显示内容和颜色
	if (UWorld* LocalWorld = GetWorld())
	{
		AXFRPGDamageNumActor* PopActor = LocalWorld->SpawnActor<AXFRPGDamageNumActor>(NumPopActorClass, NewRequest.WorldLocation, FRotator::ZeroRotator);

		PopActor->UpdateNum(FText::FromString(FString::FromInt(NewRequest.NumberToDisplay)));
		PopActor->UpdateNumColor(NewRequest.ColorToDisplay);
	}
}
