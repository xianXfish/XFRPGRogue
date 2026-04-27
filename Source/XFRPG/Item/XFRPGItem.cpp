#include "XFRPGItem.h"

bool UXFRPGItem::IsConsumable() const
{
	if (MaxCount <= 0)
	{
		return false;
	}
	return true;
       
}

FString UXFRPGItem::GetIdentifierString() const
{
	return GetPrimaryAssetId().ToString();
}

FPrimaryAssetId UXFRPGItem::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(ItemType,GetFName());
}
