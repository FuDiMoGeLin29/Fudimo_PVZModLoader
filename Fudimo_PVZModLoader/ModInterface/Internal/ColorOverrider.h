#pragma once
#include "../PVZ/Color.h"
#include "../PVZ/FilterEffect.h"

class ColorOverrider
{
public:
	Sexy::Color mColorOverride;
	Sexy::Color mExtraAdditiveColor;
	bool mEnableExtraAdditiveDraw;
	Sexy::Color mExtraOverlayColor;
	bool mEnableExtraOverlayDraw;
	FilterEffect mFilterEffect;
	ColorOverrider()
	{
		mColorOverride = Sexy::Color::White;
		mExtraAdditiveColor = Sexy::Color::White;
        mEnableExtraAdditiveDraw = false;
        mExtraOverlayColor = Sexy::Color::White;
        mEnableExtraOverlayDraw = false;
        mFilterEffect = FilterEffect::FILTER_EFFECT_NONE;
	}
};