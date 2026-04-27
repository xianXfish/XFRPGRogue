
#include "UI_GameMain.h"


#include "Inventory/UI_InventorySlot.h"
#include "Blueprint/DragDropOperation.h"

#include "Inventory/UI_InventoryPanel.h"

#include "Equipment/UI_EquipmentSlot.h"
#include "Equipment/UI_EquipmentPanel.h"



//防止优化
#if PLATFORM_WINDOWS
#pragma optimize("",off) 
#endif

UUI_GameMain::UUI_GameMain(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{

}

void UUI_GameMain::NativeConstruct()
{

	Super::NativeConstruct();
}

void UUI_GameMain::NativeDestruct()
{
	Super::NativeDestruct();




}

void UUI_GameMain::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);


}



/**
 * @brief 处理UI元素的拖拽释放事件
 * 
 * 当用户在UI上完成拖拽操作并释放鼠标时调用此函数，主要用于处理物品或装备槽位的拖拽释放逻辑
 * 
 * @param InGeometry UI元素的几何信息
 * @param InDragDropEvent 拖拽事件信息
 * @param InOperation 拖拽操作对象，包含被拖拽的数据
 * @return bool 返回是否成功处理了拖拽释放操作
 */
bool UUI_GameMain::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	bool bDrop = false;
	
	// 检查拖拽操作是否有效
	if (InOperation)
	{
		// 获取角色对象引用
		if (AXFRPGCharacterBase* InCharacter = UI_GetXFRPGCharacterBase())
		{
			// 判断被拖拽的是物品槽位
			if (UUI_InventorySlot* MyInventorySlot = Cast<UUI_InventorySlot>(InOperation->Payload))
			{
				// 显示物品槽位图标和数量
				MyInventorySlot->ShowSlotIcon();
				MyInventorySlot->ShowInventoryNum();
				bDrop = true;
			}
			// 判断被拖拽的是装备槽位
			else if (UUI_EquipmentSlot* MyEquipmentSlot = Cast<UUI_EquipmentSlot>(InOperation->Payload))
			{
				// 显示装备槽位图标
				MyEquipmentSlot->ShowSlotIcon();
				bDrop = true;
			}
		}
	}

	return bDrop;
}

#if PLATFORM_WINDOWS
#pragma optimize("",on) 
#endif
