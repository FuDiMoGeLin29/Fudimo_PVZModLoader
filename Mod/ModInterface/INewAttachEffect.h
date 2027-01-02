#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/Attachment.h"
#include "../PVZ/SexyAppFramework/Color.h"

/// <summary>
/// 通过 CreateEffectAttachment 把自定义效果加入原版附件槽。
/// </summary>
/// <remarks>mEffectID 保存 Mod 指定的 32 位数据并随存档写出，不可存放指针。删除元素可能移动后面的槽位，不要跨回调缓存效果指针或在遍历中释放整个宿主。</remarks>
class INewAttachEffect : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此附件效果类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 在效果加入附件槽时初始化其状态。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	virtual void Initialize(AttachEffect* theEffect) {}
	/// <summary>
	/// 续关后根据已恢复的效果数据重建临时状态。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	virtual void OnLoaded(AttachEffect* theEffect) {}
	/// <summary>
	/// 推进当前附件效果。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <returns>返回 true 保留效果，返回 false 仅移除此效果，其余挂件继续更新。</returns>
	virtual bool Update(AttachEffect* theEffect) { return true; }
	/// <summary>
	/// 接收宿主更新后的效果位置。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <param name="thePosition">已计入当前槽 mOffset 的位置。</param>
	virtual void SetPosition(AttachEffect* theEffect, const Sexy::SexyVector2& thePosition) {}
	/// <summary>
	/// 接收宿主更新后的效果变换。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <param name="theMatrix">已合成当前槽 mOffset 的变换矩阵。</param>
	virtual void SetMatrix(AttachEffect* theEffect, const Sexy::SexyTransform2D& theMatrix) {}
	/// <summary>
	/// 接收宿主指定的效果缩放。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <param name="theScale">传递给此效果的缩放倍数。</param>
	virtual void OverrideScale(AttachEffect* theEffect, float theScale) {}
	/// <summary>
	/// 接收宿主传来的基础颜色。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <param name="theColor">本次要使用的基础颜色。</param>
	virtual void OverrideColor(AttachEffect* theEffect, const Sexy::Color& theColor) {}
	/// <summary>
	/// 接收宿主的基础色、加色和覆盖色。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <param name="theColor">基础颜色。</param>
	/// <param name="theAdditive">是否启用加色绘制。</param>
	/// <param name="theAdditiveColor">加色绘制使用的颜色。</param>
	/// <param name="theOverlay">是否启用覆盖色绘制。</param>
	/// <param name="theOverlayColor">叠加绘制使用的覆盖色。</param>
	/// <remarks>默认只将基础色传给 OverrideColor。</remarks>
	virtual void PropogateColor(AttachEffect* theEffect, const Sexy::Color& theColor, bool theAdditive,
		const Sexy::Color& theAdditiveColor, bool theOverlay, const Sexy::Color& theOverlayColor)
	{
		OverrideColor(theEffect, theColor);
	}
	/// <summary>
	/// 绘制当前附件效果。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <param name="theParentHidden">宿主当前是否隐藏。</param>
	virtual void Draw(AttachEffect* theEffect, Sexy::Graphics* g, bool theParentHidden) = 0;
	/// <summary>
	/// 在效果离开附件槽时清理关联状态。
	/// </summary>
	/// <param name="theEffect">本次回调所在的附件效果槽。</param>
	/// <param name="theDetached">是否因从宿主分离而移除。</param>
	virtual void Removed(AttachEffect* theEffect, bool theDetached) {}
};
