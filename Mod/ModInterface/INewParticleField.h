#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodParticle.h"

// 填入发射器的 mParticleFields 或 mSystemFields。每组最多 MAX_PARTICLE_FIELDS 个。
// theX、theY 已按当前时间和该实例保存的随机插值求值，theIndex 为定义中的场下标。
class INewParticleField : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void UpdateParticle(TodParticleEmitter* theEmitter, TodParticle* theParticle, int theIndex, float theTime, float theX, float theY) {}
	virtual void UpdateSystem(TodParticleEmitter* theEmitter, int theIndex, float theTime, float theX, float theY) {}
};
