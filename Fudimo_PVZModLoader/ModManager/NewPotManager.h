#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewScaryPot.h"

namespace NewPotManager
{
	ScaryPotType Register(INewScaryPot* thePot, ModInformation* theMod);
	void OverrideShadow(GridItem* pot, IExtraClass* extra, float& x, float& y, float& scale, float& stretch);
	bool Init();
}
