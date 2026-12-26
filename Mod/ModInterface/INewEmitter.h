#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodParticle.h"

// 注册后将返回值填入 TodEmitterDefinition::mEmitterType。底层仍使用原版数量、间隔和生命周期。
class INewEmitter : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual EmitterType GetBaseType() { return EMITTER_BOX; }
	virtual void Initialize(TodParticleEmitter* theEmitter) {}
	virtual void Update(TodParticleEmitter* theEmitter) {}
	// 原版已生成初始速度及坐标，此时可以按同批次的下标、数量重排粒子。之后执行第一次粒子更新。
	virtual void ParticleSpawned(TodParticleEmitter* theEmitter, TodParticle* theParticle, int theIndex, int theSpawnCount) {}
	virtual void OnLoaded(TodParticleEmitter* theEmitter) {}
};
