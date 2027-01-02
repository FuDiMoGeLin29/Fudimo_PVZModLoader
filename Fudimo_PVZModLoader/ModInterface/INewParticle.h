#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodParticle.h"

/// <summary>
/// 定义包含一组发射器的新增粒子效果。
/// </summary>
/// <remarks>粒子生成、更新和回收沿用游戏的粒子系统。</remarks>
class INewParticle : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return VTableVersion; }
	/// <summary>
	/// 提供此粒子效果类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 指定新增粒子系统的资源来源。
	/// </summary>
	/// <returns>包含相对文件路径的参数。文件名为空时，指定用于复制的原版粒子类型。</returns>
	virtual ParticleParams GetParticleParams() = 0;
	/// <summary>
	/// 在游戏资源线程上修改独立的粒子定义。
	/// </summary>
	/// <param name="theDefinition">由框架管理的定义，可调整数值、贴图及轨道节点，不要释放其内存。</param>
	virtual void InitializeDefinition(TodParticleDefinition* theDefinition) {}
	/// <summary>
	/// 在粒子系统创建时设置实例的初始状态。
	/// </summary>
	/// <param name="theSystem">当前粒子系统实例。</param>
	virtual void Initialize(TodParticleSystem* theSystem) {}
	/// <summary>
	/// 在原版更新前调整粒子系统。
	/// </summary>
	/// <param name="theSystem">当前粒子系统实例。</param>
	/// <remarks>已死亡或设置了 mDontUpdate 的实例不会收到此回调。</remarks>
	virtual void Update(TodParticleSystem* theSystem) {}
	/// <summary>
	/// 绘制整个粒子系统。
	/// </summary>
	/// <param name="theSystem">当前粒子系统实例。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 跳过原版绘制，返回 false 继续绘制原版粒子。</returns>
	virtual bool Draw(TodParticleSystem* theSystem, Sexy::Graphics* g) { return false; }
	/// <summary>
	/// 在读档恢复粒子系统后重建未保存的状态。
	/// </summary>
	/// <param name="theSystem">当前粒子系统实例。</param>
	virtual void OnLoaded(TodParticleSystem* theSystem) {}
};
