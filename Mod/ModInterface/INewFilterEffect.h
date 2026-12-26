#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/FilterEffect.h"
#include "../PVZ/SexyAppFramework/MemoryImage.h"

// 可直接用于原版 FilterEffectGetImage、FilterEffectCreateImage 和 Reanimation::mFilterEffect。
class INewFilterEffect : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 原版创建的独立副本，已复制像素并处理透明边缘。仅修改副本，不要释放或保留它。
	virtual void Apply(Sexy::MemoryImage* theImage) = 0;
};
