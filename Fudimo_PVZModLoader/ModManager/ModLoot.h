#pragma once
#include "ModEventManager.h"
#include "ModManager.h"
#include "../PVZ/PVZ.h"

namespace ModLoot
{
	inline bool Drop(Zombie* theZombie, int theX, int theY)
	{
		if (!theZombie || !theZombie->mBoard) return false;
		ZombieLoot aLoot;
		ModEventManager::ForEach(ModEventManager::gLootModifiers, [&](ILootModifier* m) {
			m->ModifyLoot(theZombie, aLoot);
			aLoot.mCount = std::clamp(aLoot.mCount, 0, ZombieLoot::MAX_COINS);
			});

		int aTypeCount = COIN_PRESENT_SURVIVAL_MODE + 1 + (int)gModManager->getINewCoins().size();
		for (int i = 0; i < aLoot.mCount; ++i)
		{
			CoinType aType = aLoot.mCoins[i];
			if (aType <= COIN_NONE || aType >= aTypeCount) continue;
			// 1051 的 AddCoin 直接使用分配结果。保留原版随机掉落时为它再留一个槽位。
			auto& aCoins = theZombie->mBoard->mCoins;
			if (!aCoins.CanAlloc() || !aCoins.Reserve(aCoins.mSize + (aLoot.mSkipOriginal ? 1 : 2))) break;
			theZombie->mBoard->AddCoin(theX, theY, aType, COIN_MOTION_COIN);
		}
		return aLoot.mSkipOriginal;
	}
}
