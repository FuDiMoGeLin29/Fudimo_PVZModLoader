#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/LawnMowerDefinition.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/LawnMower.h"

namespace Sexy
{
	class Graphics;
	class Image;
}

class INewLawnMower : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 6;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual void Update(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	virtual void Die(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	virtual void Initialize(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	virtual void Draw(LawnMower* theLawnMower, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void StartMower(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }
	// 类型参数，返回的轨道名应在 Mod 运行期间保持有效。
	virtual LawnMowerDefinition GetLawnMowerDefinition() { return {}; }

	// v4：首次生成缓存帧时调用。小推车，默认画布 90x100。
	// 返回的图片由 Mod 或资源管理器持有，加载器复制一帧放入游戏缓存。nullptr 使用默认绘制。
	virtual Sexy::Image* GetCachedImage(LawnMowerType theType) { return nullptr; }

	// v5。阴影偏移相对小推车的 mPosX、mPosY。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(LawnMower* theLawnMower, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	// v6。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 6;
	virtual bool OnLawnMowerStage(LawnMower* theLawnMower, IExtraClass* theIExtraClass, const LawnMowerEventContext& theEvent) { return false; }
};
