#pragma once
#include "../PVZ/Lawn/ReanimationLawn.h"
#include <unordered_map>
#include <vector>

// 每个原版缓存各自持有扩展项。原版图鉴把 34 当作特殊撑杆姿态，不能让新增僵尸占用该项。
class ReanimatorCacheHook
{
public:
	using Images = std::vector<Sexy::MemoryImage*>;
	struct Frames
	{
		Images mPlants, mMowers, mZombies;
	};
	inline static std::unordered_map<ReanimatorCache*, Frames> mFrames;

	static Sexy::MemoryImage** GetImage(ReanimatorCache* theCache, PVZArray::Member theMember, int theType)
	{
		if (!theCache || theType < 0) return nullptr;
		using PVZArray::Member;
		auto it = mFrames.find(theCache);
		auto extra = it != mFrames.end() ? &it->second : nullptr;
		switch (theMember)
		{
		case Member::PlantImages:
			if (theType < NUM_SEED_TYPES) return &theCache->mPlantImages[theType];
			if (extra && (size_t)(theType - SEED_ZOMBIE_IMP - 1) < extra->mPlants.size())
				return &extra->mPlants[theType - SEED_ZOMBIE_IMP - 1];
			return nullptr;
		case Member::LawnMowerImages:
			if (theType < NUM_MOWER_TYPES) return &theCache->mLawnMowers[theType];
			if (extra && (size_t)(theType - NUM_MOWER_TYPES) < extra->mMowers.size())
				return &extra->mMowers[theType - NUM_MOWER_TYPES];
			return nullptr;
		case Member::ZombieImages:
			if (extra && (size_t)(theType - NUM_ZOMBIE_TYPES) < extra->mZombies.size())
				return &extra->mZombies[theType - NUM_ZOMBIE_TYPES];
			if (theType < NUM_ZOMBIE_TYPES || theType == ZOMBIE_CACHED_POLEVAULTER_WITH_POLE)
				return &theCache->mZombieImages[theType];
			return nullptr;
		default:
			return nullptr;
		}
	}

	static bool InitHooks();
};
