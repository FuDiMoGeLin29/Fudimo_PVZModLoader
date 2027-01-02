#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/ReanimationLawn.h"

/// <summary>
/// 在原版生成缓存帧时定制植物外观。
/// </summary>
/// <remarks>可用于 Plant::DrawSeedType、ReanimatorCache::DrawCachedPlant 和盆栽的 mDrawVariation。</remarks>
class INewDrawVariation : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此植物外观类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 在生成外观缓存前修改动画的颜色、轨道贴图或滤镜。
	/// </summary>
	/// <param name="theReanim">由原版创建并用于生成缓存的动画。</param>
	virtual void UpdateReanimationForVariation(Reanimation* theReanim) = 0;
};
