#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewScaryPot.h"

namespace NewPotManager
{
	ScaryPotType Register(INewScaryPot* thePot, ModInformation* theMod);
	bool Init();
}
