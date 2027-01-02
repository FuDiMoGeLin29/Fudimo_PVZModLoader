#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/Trail.h"

/// <summary>
/// 定义可独立绘制或作为附件使用的拖尾效果。
/// </summary>
/// <remarks>可作为绘制项加入场地，也可用 AttachTrail 交给原版附件系统。</remarks>
class INewTrail : public ModInterface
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
	/// 提供此拖尾类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 指定拖尾的资源来源。
	/// </summary>
	/// <returns>包含相对路径或原版模板类型的参数，例如 { TRAIL_ICE, nullptr } 可复制原版冰迹。</returns>
	virtual TrailParams GetTrailParams() = 0;
	/// <summary>
	/// 在加载资源时调整拖尾的独立定义。
	/// </summary>
	/// <param name="theDefinition">框架管理的可写拖尾定义。</param>
	virtual void InitializeDefinition(TrailDefinition* theDefinition) {}
	/// <summary>
	/// 更新仍存活的拖尾实例。
	/// </summary>
	/// <param name="theTrail">当前拖尾实例。</param>
	virtual void Update(Trail* theTrail) {}
	/// <summary>
	/// 绘制当前拖尾。
	/// </summary>
	/// <param name="theTrail">当前拖尾实例。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 跳过原版绘制，返回 false 继续原版绘制。</returns>
	virtual bool Draw(Trail* theTrail, Sexy::Graphics* g) { return false; }
	/// <summary>
	/// 在读档恢复拖尾后重建未保存的状态。
	/// </summary>
	/// <param name="theTrail">当前拖尾实例。</param>
	virtual void OnLoaded(Trail* theTrail) {}
};
