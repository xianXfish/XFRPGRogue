#include "UI_SlotBase.h"

#include "UI_InformationDescribe.h"
#include "Components/Image.h"
#include "Components/Button.h"

UUI_SlotBase::UUI_SlotBase(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer),SlotType(ESlotType::SlotType_None)
{


}

void UUI_SlotBase::NativeConstruct()
{
	Super::NativeConstruct();
	//为按钮绑定点击事件
	ClickButton->OnClicked.AddDynamic(this, &UUI_SlotBase::OnClickedWidget);
}

void UUI_SlotBase::HideSlotIcon()
{
	SlotIcon->SetVisibility(ESlateVisibility::Hidden);
}

void UUI_SlotBase::ShowSlotIcon()
{

	SlotIcon->SetVisibility(ESlateVisibility::Visible);
}

/**
 * 获取槽位提示信息控件
 * 
 * 该函数用于创建并返回一个槽位提示信息的UI控件实例。
 * 首先检查提示信息控件类是否有效，如果有效则创建对应的控件实例。
 *
 * @return UWidget* 返回创建的提示信息控件指针，如果创建失败或控件类无效则返回nullptr
 */
UWidget* UUI_SlotBase::GetSlotTip()
{
	// 检查提示信息控件类是否已设置
	if (UI_TipClass)
	{
		// 尝试创建提示信息控件实例
		if (UUI_InformationDescribe* UI_SlotTip = CreateWidget<UUI_InformationDescribe>(GetWorld(), UI_TipClass)) 
		{
			return UI_SlotTip;

		}

	}

	return nullptr;
}