#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodCommon.h"

/// <summary>
/// 定义供动画、轨道和插值函数使用的曲线。
/// </summary>
/// <remarks>可传给 TodCurveEvaluate、TodAnimateCurve 或轨道节点。资源加载线程也可能求值，请勿依赖正在运行的场地或主线程状态。</remarks>
class INewCurve : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此插值曲线类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 计算给定时间的插值比例。
	/// </summary>
	/// <param name="theTime">待计算的归一化时间。</param>
	/// <returns>原版用于在起点和终点之间换算数值的比例。</returns>
	/// <remarks>带 Clamped 的求值函数会在区间外直接取端点。</remarks>
	virtual float Evaluate(float theTime) = 0;
};
