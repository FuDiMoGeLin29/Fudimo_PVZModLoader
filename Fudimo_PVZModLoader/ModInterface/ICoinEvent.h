#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/Coin.h"

namespace Sexy
{
	class Graphics;
}

class ICoinEvent : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回指定事件的掉落物类型，-1 表示所有类型
	virtual int getCoinType() { return -1; }
	virtual void Update(Coin* theCoin, IExtraClass* theIExtraClass) {}
	virtual void Draw(Coin* theCoin, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(Coin* theCoin, IExtraClass* theIExtraClass) {}
	virtual void Initialize(Coin* theCoin, IExtraClass* theIExtraClass) {}
	virtual void Collect(Coin* theCoin, IExtraClass* theIExtraClass) {}

	// v2。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 2;
	virtual bool OnCoinStage(Coin* theCoin, IExtraClass* theIExtraClass, const CoinEventContext& theEvent) { return false; }
};
