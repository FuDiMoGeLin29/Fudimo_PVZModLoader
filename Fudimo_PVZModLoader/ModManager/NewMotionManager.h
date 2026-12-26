#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewProjectileMotion.h"
#include "../ModInterface/INewCoinMotion.h"

namespace NewMotionManager
{
	ProjectileMotion Register(INewProjectileMotion* theMotion, ModInformation* theMod);
	CoinMotion Register(INewCoinMotion* theMotion, ModInformation* theMod);
	void Initialize(Coin* theCoin);
	bool Init();
}
