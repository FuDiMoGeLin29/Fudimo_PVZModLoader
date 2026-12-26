#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/ReanimationLawn.h"

// 可传给 Plant::DrawSeedType、ReanimatorCache::DrawCachedPlant，也可赋给盆栽的 mDrawVariation。
class INewDrawVariation : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 由原版创建和缓存动画。可以改颜色、替换轨道贴图或设置 mFilterEffect。
	virtual void UpdateReanimationForVariation(Reanimation* theReanim) = 0;
};
