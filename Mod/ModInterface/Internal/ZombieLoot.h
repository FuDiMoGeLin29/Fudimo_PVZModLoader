#pragma once
#include "../../PVZ/Lawn/Coin.h"

/// <summary>
/// 在原版确认僵尸满足掉落条件后追加物品。
/// </summary>
/// <remarks>跳过原版随机掉落不会影响关卡奖励和击败记录。</remarks>
struct ZombieLoot
{
	/// <summary>本次最多可追加的物品数量。</summary>
	static constexpr int MAX_COINS = 50;
	/// <summary>待追加的掉落物类型，只有前 mCount 项有效。</summary>
	CoinType mCoins[MAX_COINS] = {};
	/// <summary>已经追加的物品总数。</summary>
	int mCount = 0;
	/// <summary>是否跳过后续原版随机掉落。</summary>
	bool mSkipOriginal = false;

	/// <summary>
	/// 清空追加的掉落物列表，保留 mSkipOriginal 的设置。
	/// </summary>
	void Clear() { mCount = 0; }
	/// <summary>
	/// 在掉落列表末尾追加指定数量的同类物品。
	/// </summary>
	/// <param name="theType">要追加的掉落物类型。</param>
	/// <param name="theCount">一次追加的数量，默认为 1。</param>
	/// <returns>成功返回 true。类型或数量非正、剩余容量不足时返回 false，列表保持不变。</returns>
	bool Add(CoinType theType, int theCount = 1)
	{
		if ((int)theType <= 0 || theCount <= 0 || mCount < 0 || mCount > MAX_COINS - theCount) return false;
		for (int i = 0; i < theCount; ++i) mCoins[mCount++] = theType;
		return true;
	}
};
