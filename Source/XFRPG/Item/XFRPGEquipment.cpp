#include "XFRPGEquipment.h"

#include "XFRPGAssetManager.h"

UXFRPGEquipment::UXFRPGEquipment()
{
	ItemType = UXFRPGAssetManager::EquipmentItemType;
	MaxCount = 1;
}