#pragma once
#include "../../PVZ/Image.h"
#include "../../PVZ/SexyVector.h"

class NewSpecialSeedCardDefinition
{
public:
	int mRefreshTime;
	int mSunMoney;
	const char* mName;
	const char* mTooltip;
	Sexy::Image* mImage;
	Sexy::SexyVector2 mImageOffset;
	Sexy::SexyVector2 mImageScale;
};