#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodParticle.h"

/// <summary>
/// 定义一组粒子的初始分布和发射器行为。
/// </summary>
/// <remarks>将注册值写入 TodEmitterDefinition::mEmitterType。粒子数量、间隔和生命周期沿用原版配置。</remarks>
class INewEmitter : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此粒子发射器类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 选择原版用来计算粒子初始位置和方向的发射方式。
	/// </summary>
	/// <returns>原版发射器类型，默认使用 EMITTER_BOX。</returns>
	virtual EmitterType GetBaseType() { return EMITTER_BOX; }
	/// <summary>
	/// 在创建发射器时设置实例的初始状态。
	/// </summary>
	/// <param name="theEmitter">当前粒子发射器。</param>
	virtual void Initialize(TodParticleEmitter* theEmitter) {}
	/// <summary>
	/// 在发射器更新时调整本帧的发射行为。
	/// </summary>
	/// <param name="theEmitter">当前粒子发射器。</param>
	virtual void Update(TodParticleEmitter* theEmitter) {}
	/// <summary>
	/// 在原版算出粒子的位置和初速度后、第一次更新粒子前调整其分布。
	/// </summary>
	/// <param name="theEmitter">当前粒子发射器。</param>
	/// <param name="theParticle">当前粒子。</param>
	/// <param name="theIndex">该粒子在本批次中的下标。</param>
	/// <param name="theSpawnCount">本批次要生成的粒子数。</param>
	virtual void ParticleSpawned(TodParticleEmitter* theEmitter, TodParticle* theParticle, int theIndex, int theSpawnCount) {}
	/// <summary>
	/// 在读档恢复发射器后重建未写入存档的状态。
	/// </summary>
	/// <param name="theEmitter">当前粒子发射器。</param>
	virtual void OnLoaded(TodParticleEmitter* theEmitter) {}
};
