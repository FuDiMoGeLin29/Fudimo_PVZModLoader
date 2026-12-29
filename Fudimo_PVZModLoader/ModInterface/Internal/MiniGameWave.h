#pragma once
#include "../../PVZ/Lawn/Board.h"
#include "../../PVZ/Lawn/Zombie.h"

//每波先填入原版选出的僵尸。调用 Clear 后可以完全自己编排。
struct MiniGameWave
{
	ZombieType mZombies[MAX_ZOMBIES_IN_WAVE];
	int mCount = 0;

	void Clear() { mCount = 0; }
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
