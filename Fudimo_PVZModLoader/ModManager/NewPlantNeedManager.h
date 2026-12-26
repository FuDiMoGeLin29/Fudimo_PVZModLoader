#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewPottedPlantNeed.h"
#include "../ModInterface/INewZenTool.h"

namespace NewPlantNeedManager
{
	PottedPlantNeed Register(INewPottedPlantNeed* theNeed, ModInformation* theMod);
	PottedPlantNeed SavedType(PottedPlantNeed theType);
	PottedPlantNeed RestoreType(PottedPlantNeed theType);
	bool Init();
	GridItemState Register(INewZenTool* theTool, ModInformation* theMod);
	bool CanUse(ZenGarden* theGarden, Plant* thePlant, GridItemState theTool);
	void InitializeTool(GridItem* theTool, Plant* thePlant);
	void DrawTool(GridItem* theTool, Sexy::Graphics* g);
}
