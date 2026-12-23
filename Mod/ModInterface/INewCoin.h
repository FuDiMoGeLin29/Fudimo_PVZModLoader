#pragma once
#include "Internal/ModInterface.h"
#include "IExtraClass.h"
#include "../PVZ/Coin.h"

namespace Sexy
{
	class Graphics;
}

class INewCoin : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual void Update(Coin* theCoin, IExtraClass* theIExtraClass) {}
	virtual void Draw(Coin* theCoin, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(Coin* theCoin, IExtraClass* theIExtraClass) {}
	virtual void Initialize(Coin* theCoin, IExtraClass* theIExtraClass) {}
	//处理拾取奖励，回调返回后由加载器移除掉落物
	virtual void Collect(Coin* theCoin, IExtraClass* theIExtraClass) {}
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }
};
