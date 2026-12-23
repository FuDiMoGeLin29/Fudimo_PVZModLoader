#pragma once
#include "Internal/ModInterface.h"
#include "IExtraClass.h"
#include "../PVZ/LawnMower.h"

namespace Sexy
{
	class Graphics;
}

class ILawnMowerEvent : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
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
};
