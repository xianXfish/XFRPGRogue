
#include "UI_EquipmentPanel.h"

#include "XFRPGCharacterBase.h"
#include "XFRPGEquipmentComponent.h"
#include "UI_EquipmentSlot.h"

#include "Components/Image.h"
#include "XFRPGEquipment.h"


void UUI_EquipmentPanel::NativeConstruct()
{
	Super::NativeConstruct();

	//第一次更新创建元素
	if (EquipmentArray->GetChildrenCount() == 0)
	{
		//初始化6个
		for (size_t i = 0; i < 6; i++)
		{

			if (UUI_EquipmentSlot* SlotWidget = CreateWidget<UUI_EquipmentSlot>(GetWorld(), SlotClass))
			{
				SlotWidget->EquipmentId = i;
				if (UWrapBoxSlot* InWrapSlot = EquipmentArray->AddChildToWrapBox(SlotWidget))
				{



				}
			}

		}
	}



	//绑定
	//去角色里面绑定好信息
	if (AXFRPGCharacterBase* InCharacter = UI_GetXFRPGCharacterBase())
	{
		InCharacter->GetXFRPGEquipmentComponent()->OnEquipmentItemChanged.BindUObject(this, &UUI_EquipmentPanel::OnEquipmentItemChanged);

		InCharacter->CallServerDownLoadInfo();
	}




}

void UUI_EquipmentPanel::NativeDestruct()
{
	Super::NativeDestruct();
	//移除绑定
	if (AXFRPGCharacterBase* InCharacter = UI_GetXFRPGCharacterBase())
	{
		InCharacter->GetXFRPGEquipmentComponent()->OnEquipmentItemChanged.Unbind();

	}
}

void UUI_EquipmentPanel::OnEquipmentItemChanged(const TArray<FXFRPGEquipmentItem>& InEquipmentItems)
{
	if (InEquipmentItems.Num() > 0)
	{
		for (size_t i = 0; i < 6; i++)
		{

			if (UUI_EquipmentSlot* InSlot = Cast<UUI_EquipmentSlot>(EquipmentArray->GetChildAt(i)))
			{
				//如果数组里面有数据就去更新它
				if (InEquipmentItems[i].IsValid())
				{
					UXFRPGEquipment* EquipmentItem = InEquipmentItems[i].GetEquipmentDefaultObject();
					InSlot->SlotIcon->SetBrushFromTexture(EquipmentItem->ItemIcon);
					InSlot->SlotIcon->SetVisibility(ESlateVisibility::Visible);
				}
				else
				{
					//没有数据就隐藏
					//清空图片的对象
					InSlot->SlotIcon->SetVisibility(ESlateVisibility::Hidden);
					InSlot->SlotIcon->SetBrushResourceObject(NULL);

				}

			}


		}
	}

}

