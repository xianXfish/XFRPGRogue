#include "UI_Base.h"

#include "XFRPGCharacterBase.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Animation/WidgetAnimation.h"
#include "GameFramework/PlayerController.h"

UUI_Base::UUI_Base(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

/**
 * 播放指定名称的UI动画资源
 * 
 * 该函数尝试通过名称获取对应的动画资源，若存在则立即播放该动画。
 * 注意：若指定名称的动画资源不存在，则不会执行任何操作。
 * 
 * @param InAnimName 要播放的动画资源的名称（FString类型）
 * @return 无返回值
 */
void UUI_Base::PlayWidgetAnim(const FString& InAnimName)
{


    // 尝试获取指定名称的动画资源并执行播放
    if (UWidgetAnimation* TempAnimation = GetNameWidgetAnimation(InAnimName))
    {

        PlayAnimation(TempAnimation);

    }

}

/**
 * 根据传入的部件名称查找对应的动画对象。
 * @param InWigetName 部件名称，预期格式为原始动画名称加上"_INST"后缀
 * @return 返回匹配的UWidgetAnimation指针，若未找到或未初始化则返回nullptr
 */
UWidgetAnimation* UUI_Base::GetNameWidgetAnimation(const FString& InWigetName)
{
	// 尝试获取当前类的UWidgetBlueprintGeneratedClass类型指针，以访问其动画资源
	if (UWidgetBlueprintGeneratedClass* WidgetBlueprintGenerated = Cast<UWidgetBlueprintGeneratedClass>(GetClass()))
	{
		// 获取该类所有动画资源的只读[数组]Animations
		TArray<UWidgetAnimation*> TArrayAnimations = WidgetBlueprintGenerated->Animations;
		
		// 使用lambda表达式查找名称匹配的动画实例
		// 需要满足动画名称与输入参数拼接"_INST"后的字符串完全相等
		UWidgetAnimation** MyTempAnimation = TArrayAnimations.FindByPredicate(
            [&](UWidgetAnimation* OurAnimation)
            {
                return OurAnimation->GetFName().ToString() ==(InWigetName+FString("_INST"));
            }
		);
        
		// 返回找到的动画指针（若存在）或空指针
		return *MyTempAnimation;
	}
    // 当类类型不匹配时直接返回空指针
    return nullptr;
}

/**
 * 获取当前UI界面的XFRPGCharacterBase对象
 * @return 返回当前UI界面的XFRPGCharacterBase对象指针，若未找到则返回nullptr
 */
AXFRPGCharacterBase* UUI_Base::UI_GetXFRPGCharacterBase()
{
	if (GetWorld())
	{

		if (APlayerController* InPlayerController = GetWorld()->GetFirstPlayerController<APlayerController>())
		{
			if (AXFRPGCharacterBase* InCharacter = InPlayerController->GetPawn<AXFRPGCharacterBase>())
			{
				return	InCharacter;
			}

		}

	}

	return nullptr;
}
