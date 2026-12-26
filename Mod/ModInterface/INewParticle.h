#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodParticle.h"

// 一个 ParticleEffect 对应一整组发射器。原版负责粒子生成、插值、附件和回收。
class INewParticle : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	int GetVTableVersion() override { return VTableVersion; }
	virtual const char* GetTypeId() = 0;
	// 提供相对路径，或将文件名置空并指定一个原版粒子作为独立模板。
	virtual ParticleParams GetParticleParams() = 0;
	// 在原版资源线程上调用。可修改独立定义的数值、贴图和轨道节点，保留原有内存所有权。
	virtual void InitializeDefinition(TodParticleDefinition* theDefinition) {}
	virtual void Initialize(TodParticleSystem* theSystem) {}
	virtual void Update(TodParticleSystem* theSystem) {}
	// 返回 true 代表已完成整组绘制。
	virtual bool Draw(TodParticleSystem* theSystem, Sexy::Graphics* g) { return false; }
	virtual void OnLoaded(TodParticleSystem* theSystem) {}
};
