#include "UI_EquipmentSlot.h"
#include "XFRPGCharacterBase.h"

#include "UI_ICONDragDrog.h"

#include "Blueprint/DragDropOperation.h"

#include "XFRPGCharacterBase.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

#include "UI_InventorySlot.h"

#include "XFRPGItem.h"
#include "XFRPGEquipment.h"

#include "XFRPGInventoryComponent.h"

UUI_EquipmentSlot::UUI_EquipmentSlot(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{

	SlotType = ESlotType::SlotType_EquipmentSlot;

}

void UUI_EquipmentSlot::OnClickedWidget()
{

	if (AXFRPGCharacterBase* InCharacter = UI_GetXFRPGCharacterBase())
	{

		InCharacter->UndockEquipmentByID(EquipmentId);
	}

}

//检测右键按下，并创建拖拽检测
FReply UUI_EquipmentSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{

	// 调用父类的鼠标按下事件处理函数
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	// 检查是否是右键点击或触摸事件
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton || InMouseEvent.IsTouchEvent())
	{
		// 创建已处理的事件回复对象
		FReply Reply = FReply::Handled();

		// 获取缓存的Slate控件用于拖拽操作
		TSharedPtr<SWidget> SlateWidgetDrag = GetCachedWidget();

		// 验证控件有效性并设置拖拽检测
		if (SlateWidgetDrag.IsValid())
		{
			// 配置右键拖拽检测(有拖拽则调用NativeOnDragDetected)
			Reply.DetectDrag(SlateWidgetDrag.ToSharedRef(), EKeys::RightMouseButton);
			return Reply;
		}

	}
	// 返回默认的已处理状态
	return FReply::Handled();
}


void UUI_EquipmentSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	if (ICODragDrogClass && SlotIcon && SlotIcon->Brush.GetResourceObject())
	{
		// 创建拖拽视觉控件(这个控件会显示在鼠标下，作为拖拽时的“图标预览)
		if (UUI_ICONDragDrog* ICODragDrog = CreateWidget<UUI_ICONDragDrog>(GetWorld(), ICODragDrogClass))
		{
			//创建拖拽操作对象,它保存拖拽过程中的数据（负载、显示、锚点等）
			if (UDragDropOperation* DropOperation = NewObject<UDragDropOperation>(GetTransientPackage(), UDragDropOperation::StaticClass()))
			{
				// 设置拖拽视觉效果中的图标纹理
				ICODragDrog->DrawICON(Cast<UTexture2D>(SlotIcon->Brush.GetResourceObject()));

				// 调用 DrawICON，把当前槽位的图标纹理绘制到拖拽视觉控件上。
				//将该控件赋值给 DefaultDragVisual，这样拖拽时鼠标下会显示这个图标。
				DropOperation->DefaultDragVisual = ICODragDrog;

				// 设置负载信息，用于标识拖拽来源
				DropOperation->Payload = this;

				// 将创建的拖拽操作赋值给输出参数
				OutOperation = DropOperation;


				// 隐藏槽图标显示
				HideSlotIcon();

			}


		}

	}
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);
}

bool UUI_EquipmentSlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	//这个地方需要判定你的负载是什么类?>?
	//我们已经确定自己是一个装备栏了
	//那么负载里面的是什么栏 负载栏里面一定是有东西的
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	bool bDrop = false;

	if (InOperation)
	{

		if (AXFRPGCharacterBase* InCharacter = UI_GetXFRPGCharacterBase())
		{

			if (UUI_SlotBase* InSlot = Cast<UUI_SlotBase>(InOperation->Payload))
			{

				ESlotType InSlotType = InSlot->GetSlotType();
				switch (InSlotType)
				{
				case ESlotType::SlotType_None:
					check(false);
					break;
					
				case ESlotType::SlotType_SkillPanelSlot:
					check(false);
					break;
					
				case ESlotType::SlotType_InventorySlot:

					if (UUI_InventorySlot* InInventorySlot = Cast<UUI_InventorySlot>(InSlot))
					{
						if (UXFRPGItem* InItem = InCharacter->GetXFRPGInventoryComponent()->GetInventoryItemByID(InInventorySlot->InventoryId))
						{

							if (Cast<UXFRPGEquipment>(InItem))
							{
								//A2 服务器更新覆盖
																//向服务器发起更新逻辑
																//已经完成客户端判定是两个装备进行交换了

								InCharacter->SwapFromInvToEqu(InInventorySlot->InventoryId, EquipmentId);

								bDrop = true;
								//本来要做客户端的交互,这里不做了,等待服务器刷新数据过来

								//完整逻辑:客户端判定->客户端渲染->客户端发出申请->服务器响应->客户端逻辑更新覆盖

							}
							else
							{

								//判定不是装备,就不能拖进装备栏
								InInventorySlot->ShowSlotIcon();
								InInventorySlot->ShowInventoryNum();
								bDrop = true;

							}


						}
							
						


					}

					break;
				case ESlotType::SlotType_EquipmentSlot:
					if (UUI_EquipmentSlot* InEquipmentSlot = Cast<UUI_EquipmentSlot>(InSlot))
					{
						InCharacter->SwapEquipmentItem(InEquipmentSlot->EquipmentId, EquipmentId);
						bDrop = true;

					}

					break;
				default:
					break;
				}

			}

		}


	}

	return bDrop;
}
