#pragma once
#include "../../PVZ/SexyAppFramework/Image.h"
#include "../../PVZ/SexyAppFramework/SexyVector.h"

class NewSpecialSeedCardDefinition
{
public:
	int mRefreshTime = 0;
	int mSunMoney = 0;
	const char* mName = "";
	const char* mTooltip = "";
	Sexy::Image* mImage = nullptr;
	Sexy::SexyVector2 mImageOffset;
	Sexy::SexyVector2 mImageScale{ 1.0f, 1.0f };
};