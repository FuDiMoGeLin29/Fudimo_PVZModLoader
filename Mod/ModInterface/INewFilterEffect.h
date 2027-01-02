#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/FilterEffect.h"
#include "../PVZ/SexyAppFramework/MemoryImage.h"

/// <summary>
/// 为图片副本应用自定义滤镜。
/// </summary>
/// <remarks>可用于 FilterEffectGetImage、FilterEffectCreateImage 或 Reanimation::mFilterEffect。</remarks>
class INewFilterEffect : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此图像滤镜类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 修改原版准备好的独立图片副本。
	/// </summary>
	/// <param name="theImage">已复制像素并处理透明边缘的可写副本，不能释放或长期持有。</param>
	virtual void Apply(Sexy::MemoryImage* theImage) = 0;
};
