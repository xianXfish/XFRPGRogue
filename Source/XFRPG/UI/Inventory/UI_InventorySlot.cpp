#include "UI_InventorySlot.h"

#include "UI_ICONDragDrog.h"

#include "Blueprint/DragDropOperation.h"

#include "XFRPGCharacterBase.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

#include "UI_EquipmentSlot.h"
#include "XFRPGEquipment.h"

#include "XFRPGInventoryComponent.h"
#include "XFRPGEquipmentComponent.h"

UUI_InventorySlot::UUI_InventorySlot(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{

	SlotType = ESlotType::SlotType_InventorySlot;
}

FReply UUI_InventorySlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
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


void UUI_InventorySlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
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

				// 隐藏物品数量显示
				HideInventoryNum();

				// 隐藏槽图标显示
				HideSlotIcon();

			}


		}

	}


}
//被放置的槽位调用
bool UUI_InventorySlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	// 调用父类的NativeOnDrop方法以确保基础功能正常运行
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
	bool bDrop = false;

	// 判断是否存在有效的拖拽操作
	if (InOperation)
	{
		// 获取当前角色实例
		if (AXFRPGCharacterBase* InCharacter = UI_GetXFRPGCharacterBase())
		{
			// 尝试将负载转换为槽基类指针，以便访问其通用属性
			if (UUI_SlotBase* InSlotBase = Cast<UUI_SlotBase>(InOperation->Payload))
			{
				// 获取来源槽的类型
				ESlotType InSlotType = InSlotBase->GetSlotType();

				// 根据不同类型的槽进行相应的处理
				switch (InSlotType)
				{
				case ESlotType::SlotType_None:
					// 显示槽图标并标记为已处理
					InSlotBase->ShowSlotIcon();
					bDrop = true;
					break;

				case ESlotType::SlotType_InventorySlot:
					// 来源是另一个库存槽的情况：尝试与当前槽交换物品
					if (UUI_InventorySlot* MyInventorySlot = Cast<UUI_InventorySlot>(InOperation->Payload))
					{
						// 通过客户端调用，在服务器上调用角色的方法来交换两个库存槽中的物品
						InCharacter->SwapInventoryItem(MyInventorySlot->InventoryId, InventoryId);
						bDrop = true;
					}
					break;

				case ESlotType::SlotType_EquipmentSlot:

					//已经确定对象是装备栏了 
					//装备栏肯定是有东西的,没有东西是拖不动的
					if (UUI_EquipmentSlot* InEquipmentSlot = Cast<UUI_EquipmentSlot>(InSlotBase))
					{
						//A1 先客户端处理本地逻辑
						//注意这里是判定自己的物品类型 而不是负载的物品类型

						//A2 如果我们自己是一个装备,我们就呼叫服务器执行装备交换								
						//如果是空的呢?我们也要呼叫交换	 	

						//判断当前slot是否为空或者是否是装备物品（方便把装备栏物品放入Inventory或者替换Inventory的Equipment）
						if (Cast<UXFRPGEquipment>(InCharacter->GetXFRPGInventoryComponent()->GetInventoryItemByID(InventoryId))
							|| !InCharacter->GetXFRPGInventoryComponent()->GetInventoryItemInfoByID(InventoryId).IsValid())
						{

							InCharacter->SwapFromEquToInv(InEquipmentSlot->EquipmentId, InventoryId);
							bDrop = true;

						}
						else
						{
							//A3 已经确定 我们不是装备,不能进行交换,所以需要完成拖拽操作
							InSlotBase->ShowSlotIcon();
							bDrop = true;
						}





					}
					
					break;

				default:
					// 对于未定义的槽类型不做特殊处理
					break;
				}
			}
		}
	}

	// 返回是否成功处理了此次放置操作
	return bDrop;
}

void UUI_InventorySlot::HideInventoryNum()
{

	Num->SetVisibility(ESlateVisibility::Hidden);
}

void UUI_InventorySlot::ShowInventoryNum()
{
	Num->SetVisibility(ESlateVisibility::HitTestInvisible);

}

void UUI_InventorySlot::OnClickedWidget()
{
	if (AXFRPGCharacterBase* InCharacter =UI_GetXFRPGCharacterBase())
	{
		InCharacter->ActiveSkillByInventoryId(InventoryId);

	}

}
