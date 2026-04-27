#include "XFRPGSaveSettings.h"

const UXFRPGSaveSettings& UXFRPGSaveSettings::Get()
{
	return *GetDefault<UXFRPGSaveSettings>();
}

