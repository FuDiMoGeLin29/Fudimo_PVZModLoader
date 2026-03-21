#pragma once
#include "../PVZ/Color.h"
#include "../PVZ/FilterEffect.h"

class ColorOverrider
{
public:
	Sexy::Color& mColorOverride;
	Sexy::Color& mExtraAdditiveColor;
	bool& mEnableExtraAdditiveDraw;
	Sexy::Color& mExtraOverlayColor;
	bool& mEnableExtraOverlayDraw;
	FilterEffect mFilterEffect;
};