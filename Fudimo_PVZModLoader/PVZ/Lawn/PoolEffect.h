#pragma once
#include "../PVZForward.h"

class PoolEffect
{
public:
	unsigned char* mCausticGrayscaleImage;	// +0x0
	Sexy::MemoryImage* mCausticImage;	// +0x4
	LawnApp* mApp;	// +0x8
	int mPoolCounter;	// +0xC

	void PoolEffectInitialize();  // 0x469A60
	unsigned char BilinearLookupFixedPoint(unsigned int u, unsigned int v);  // 0x469BC0
	void UpdateWaterEffect();  // 0x469CA0
	void PoolEffectDraw(Sexy::Graphics* g, bool theIsNight);  // 0x469DE0
};
