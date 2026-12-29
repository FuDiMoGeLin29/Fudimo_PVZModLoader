#pragma once
#include "Internal/ModInterface.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/LawnMower.h"

namespace Sexy
{
	class Graphics;
}

class ILawnMowerEvent : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回指定事件的小推车类型，-1 表示所有类型
	virtual int getLawnMowerType() { return -1; }
	virtual void Update(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	virtual void Die(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	virtual void Initialize(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	virtual void Draw(LawnMower* theLawnMower, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void StartMower(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}

	// v2。阴影偏移相对小推车的 mPosX、mPosY。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(LawnMower* theLawnMower, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}
};
