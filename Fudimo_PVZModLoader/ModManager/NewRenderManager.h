#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewRenderItem.h"

namespace NewRenderManager
{
	RenderObjectType Register(INewRenderItem* theItem, ModInformation* theMod);
	bool ScreenSpace(int theType);
	void Collect(Board* theBoard, std::vector<RenderItem>& theItems);
	void Draw(Board* theBoard, Sexy::Graphics* g, const RenderItem& theItem);
}
