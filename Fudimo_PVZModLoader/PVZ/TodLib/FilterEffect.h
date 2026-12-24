#pragma once
#include "../PVZForward.h"
#ifndef __FILTEREFFECT_H__
#define __FILTEREFFECT_H__

#include <map>

namespace Sexy
{
	class Image;
	class MemoryImage;
}

enum FilterEffect
{
	FILTER_EFFECT_NONE = -1,
	FILTER_EFFECT_WASHED_OUT,
	FILTER_EFFECT_LESS_WASHED_OUT,
	FILTER_EFFECT_WHITE,
	NUM_FILTER_EFFECTS
};

//typedef std::map<Sexy::Image*, Sexy::Image*> ImageFilterMap;
//extern ImageFilterMap gFilterMap[FilterEffect::NUM_FILTER_EFFECTS];

//void						FilterEffectInitForApp();
//void						FilterEffectDisposeForApp();
//void						FilterEffectDoLumSat(Sexy::MemoryImage* theImage, float theLum, float theSat);
//void						FilterEffectDoWashedOut(Sexy::MemoryImage* theImage);
//void						FilterEffectDoLessWashedOut(Sexy::MemoryImage* theImage);
//void						FilterEffectDoWhite(Sexy::MemoryImage* theImage);
//Sexy::MemoryImage*			FilterEffectCreateImage(Sexy::Image* theImage, FilterEffect theFilterEffect);
Sexy::Image*				FilterEffectGetImage(Sexy::Image* theImage, FilterEffect theFilterEffect);

#endif

void RGB_to_HSL(float r, float g, float b, float& h, float& s, float& l);  // 0x446B80

void HSL_to_RGB(float h, float s, float l, float& r, float& g, float& b);  // 0x446D80

void FilterEffectDisposeForApp();  // 0x446F00

void FilterEffectDoLumSat(Sexy::MemoryImage* theImage, float theLum, float theSat);  // 0x446FD0

void FilterEffectDoWhite(Sexy::MemoryImage* theImage);  // 0x447190

Sexy::Image* FilterEffectCreateImage(Sexy::Image* theImage, FilterEffect theFilterEffect);  // 0x4471D0
