#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewFilterEffect.h"
#include "../ModInterface/INewDrawVariation.h"

namespace NewVariationManager
{
	FilterEffect Register(INewFilterEffect* theFilter, ModInformation* theMod);
	DrawVariation Register(INewDrawVariation* theVariation, ModInformation* theMod);
	DrawVariation SavedType(DrawVariation theType);
	DrawVariation RestoreType(DrawVariation theType);
	bool Init();
}
