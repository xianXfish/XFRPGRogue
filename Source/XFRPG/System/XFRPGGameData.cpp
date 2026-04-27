#include "XFRPGGameData.h"

#include "XFRPGAssetManager.h"

UXFRPGGameData::UXFRPGGameData()
{
}

const UXFRPGGameData& UXFRPGGameData::Get()
{
	return UXFRPGAssetManager::Get().GetGameData();
}
