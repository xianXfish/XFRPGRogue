#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_Base.generated.h"

class AXFRPGCharacterBase;
class UWidgetAnimation;

/**
 *
 */
UCLASS()
class XFRPG_API UUI_Base : public UUserWidget
{
	GENERATED_BODY()

public:

	UUI_Base(const FObjectInitializer& ObjectInitializer);


protected:

	void PlayWidgetAnim(const FString& InAnimName);

	UWidgetAnimation* GetNameWidgetAnimation(const  FString& InWigetName);

	AXFRPGCharacterBase* UI_GetXFRPGCharacterBase();

};


/**
 * @brief 定义游戏中的槽位类型枚举
 * 
 * 该枚举用于区分游戏中不同类型的槽位，包括技能面板槽位、背包槽位和装备槽位等。
 * 主要用于UI系统和物品管理系统中槽位的类型识别和分类处理。
 */
UENUM(BlueprintType)
enum class ESlotType : uint8
{
	//修改
	SlotType_None UMETA(DisplayName = "None_Type"),           // 无类型槽位
	SlotType_SkillPanelSlot UMETA(DisplayName = "SkillPanel_Slot"), // 技能面板槽位
	SlotType_InventorySlot UMETA(DisplayName = "Inventory_Slot"),   // 背包槽位
	SlotType_EquipmentSlot UMETA(DisplayName = "Equipment_Slot")      ,   // 装备槽位
};