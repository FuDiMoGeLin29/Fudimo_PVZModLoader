#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/Attachment.h"
#include "../PVZ/SexyAppFramework/Color.h"

// 使用 CreateEffectAttachment 追加到任意原版 AttachmentID。
// mEffectID 是 Mod 提供的 32 位数据，随原版存档保存，不能放进程指针。
// 原版移除元素会移动后续元素，回调结束后不要保存 AttachEffect* 或在遍历中释放整个宿主。
class INewAttachEffect : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void Initialize(AttachEffect* theEffect) {}
	virtual void OnLoaded(AttachEffect* theEffect) {}
	// 返回 false 移除此效果，其余挂件继续更新。
	virtual bool Update(AttachEffect* theEffect) { return true; }
	// 位置与矩阵已经合成了当前槽的 mOffset。
	virtual void SetPosition(AttachEffect* theEffect, const Sexy::SexyVector2& thePosition) {}
	virtual void SetMatrix(AttachEffect* theEffect, const Sexy::SexyTransform2D& theMatrix) {}
	virtual void OverrideScale(AttachEffect* theEffect, float theScale) {}
	virtual void OverrideColor(AttachEffect* theEffect, const Sexy::Color& theColor) {}
	virtual void PropogateColor(AttachEffect* theEffect, const Sexy::Color& theColor, bool theAdditive,
		const Sexy::Color& theAdditiveColor, bool theOverlay, const Sexy::Color& theOverlayColor)
	{
		OverrideColor(theEffect, theColor);
	}
	virtual void Draw(AttachEffect* theEffect, Sexy::Graphics* g, bool theParentHidden) = 0;
	virtual void Removed(AttachEffect* theEffect, bool theDetached) {}
};
