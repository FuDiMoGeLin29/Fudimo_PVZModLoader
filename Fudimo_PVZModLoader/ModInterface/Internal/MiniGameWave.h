#pragma once
#include "../../PVZ/Lawn/Board.h"
#include "../../PVZ/Lawn/Zombie.h"

/// <summary>
/// 编辑一波僵尸的出场列表。
/// </summary>
/// <remarks>框架先填入原版选出的僵尸。可直接添加，也可调用 Clear 后从头编排。</remarks>
struct MiniGameWave
{
	/// <summary>按出场顺序排列的僵尸类型，只有前 mCount 项有效。</summary>
	ZombieType mZombies[MAX_ZOMBIES_IN_WAVE];
	/// <summary>当前波的有效僵尸数量，不超过 MAX_ZOMBIES_IN_WAVE。</summary>
	int mCount = 0;

	/// <summary>
	/// 将有效数量重置为 0，以便重新编排本波。
	/// </summary>
	void Clear() { mCount = 0; }
	/// <summary>
	/// 在本波末尾连续添加指定数量的同类僵尸。
	/// </summary>
	/// <param name="theType">要添加的僵尸类型。</param>
	/// <param name="theCount">要添加的数量，必须大于 0，默认为 1。</param>
	/// <returns>成功返回 true。类型为负数、数量无效或容量不足时返回 false，列表保持不变。</returns>
	bool Add(ZombieType theType, int theCount = 1)
	{
		if (theType < 0 || theCount <= 0 || mCount < 0 || mCount > MAX_ZOMBIES_IN_WAVE - theCount)
		{
			return false;
		}
		for (int i = 0; i < theCount; i++)
		{
			mZombies[mCount++] = theType;
		}
		return true;
	}
};
