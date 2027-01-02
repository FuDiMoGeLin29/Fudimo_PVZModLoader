#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodParticle.h"

/// <summary>
/// 为单个粒子或整个发射器定义粒子场。
/// </summary>
/// <remarks>插入 mParticleFields 或 mSystemFields，每组最多 MAX_PARTICLE_FIELDS 项。</remarks>
class INewParticleField : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此粒子场类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 将粒子场作用于当前粒子。
	/// </summary>
	/// <param name="theEmitter">当前粒子发射器。</param>
	/// <param name="theParticle">当前粒子。</param>
	/// <param name="theIndex">场在 mParticleFields 中的下标。</param>
	/// <param name="theTime">求值时使用的当前时间。</param>
	/// <param name="theX">横向轨道在当前时间的采样值。</param>
	/// <param name="theY">纵向轨道在当前时间的采样值。</param>
	/// <remarks>两个轨道值都已计入当前实例保存的随机插值。</remarks>
	virtual void UpdateParticle(TodParticleEmitter* theEmitter, TodParticle* theParticle, int theIndex, float theTime, float theX, float theY) {}
	/// <summary>
	/// 将系统场作用于整个发射器。
	/// </summary>
	/// <param name="theEmitter">当前粒子发射器。</param>
	/// <param name="theIndex">场在 mSystemFields 中的下标。</param>
	/// <param name="theTime">求值时使用的当前时间。</param>
	/// <param name="theX">横向轨道在当前时间的采样值。</param>
	/// <param name="theY">纵向轨道在当前时间的采样值。</param>
	/// <remarks>两个轨道值都已计入当前实例保存的随机插值。</remarks>
	virtual void UpdateSystem(TodParticleEmitter* theEmitter, int theIndex, float theTime, float theX, float theY) {}
};
