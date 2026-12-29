#pragma once
#include "../../PVZ/Lawn/Coin.h"

// 在原版确认能掉落后追加。mSkipOriginal 只跳过后续随机掉落，不会跳过关卡奖励和击败记录。
struct ZombieLoot
{
	static constexpr int MAX_COINS = 50;
	CoinType mCoins[MAX_COINS] = {};
	int mCount = 0;
	bool mSkipOriginal = false;

	void Clear() { mCount = 0; }
	bool Add(CoinType theType, int theCount = 1)
	{
		if ((int)theType <= 0 || theCount <= 0 || mCount < 0 || mCount > MAX_COINS - theCount) return false;
		for (int i = 0; i < theCount; ++i) mCoins[mCount++] = theType;
		return true;
	}
};
