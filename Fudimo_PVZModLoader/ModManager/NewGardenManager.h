#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewZenGarden.h"

namespace NewGardenManager
{
	constexpr int FIRST = GARDEN_AQUARIUM + 1;
	GardenType Register(INewZenGarden* theGarden, ModInformation* theMod);
	GardenType SavedType(GardenType theType);
	GardenType RestoreType(GardenType theType);
	bool DrawBackdrop(Board* theBoard, Sexy::Graphics* g);
	bool Init();
}
