#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Coin.h"

// 可直接传给 Board::AddCoin 及 Coin::CoinInitialize，保留拾取和结算流程。
class INewCoinMotion : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 注册时选取原版初速度、落点与落地规则。
	virtual CoinMotion GetBaseMotion() { return COIN_MOTION_COIN; }
	virtual void Initialize(Coin* theCoin) {}
	// 返回 true 接管本帧下落，false 在修改速度后继续原版移动、触地和消失计时。
	virtual bool UpdateFall(Coin* theCoin) = 0;
};
