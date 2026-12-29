#pragma once
#include "../PVZ/Lawn/ReanimationLawn.h"
#include <unordered_map>
#include <vector>
#include <set>
#include <memory>

// 每个原版缓存各自持有扩展项。原版图鉴把 34 当作特殊撑杆姿态，不能让新增僵尸占用该项。
class ReanimatorCacheHook
{
public:
	using Images = std::vector<Sexy::MemoryImage*>;
	struct Storage
	{
		virtual ~Storage() = default;
		virtual void Touch(Sexy::MemoryImage** slot, bool exposed) = 0;
		virtual void Update() = 0;
	};

	struct Frames
	{
		Images mPlants, mMowers, mZombies;
		std::unique_ptr<Storage> mStorage;
		Sexy::MemoryImage** Access(Sexy::MemoryImage** slot, bool exposed)
		{
			if (mStorage) mStorage->Touch(slot, exposed);
			return slot;
		}
		// A static plant can decline a custom frame and keep its sprite sheet.
		std::set<std::pair<int, int>> mStaticPlants;
		void Resize(size_t plants, size_t mowers, size_t zombies)
		{
			mPlants.resize(plants);
			mMowers.resize(mowers);
			mZombies.resize(zombies);
		}
	};
	inline static std::unordered_map<ReanimatorCache*, Frames> mFrames;

private:
	// A callback may draw another type or another variation. A cycle must not
	// build a second copy of the frame that the outer call is about to install.
	template<class Type>
	struct Request
	{
		inline static thread_local Request* current = nullptr;
		Type type;
		int variation;
		Request* previous;
		Request(Type t, int v = 0) : type(t), variation(v), previous(current) { current = this; }
		~Request() { current = previous; }
	};

public:
	template<class Type>
	static bool IsRequested(Type type, int variation = 0)
	{
		for (auto r = Request<Type>::current; r; r = r->previous)
			if (r->type == type && r->variation == variation) return true;
		return false;
	}

	template<class Provider, class Type, class... Args>
	static Sexy::Image* CustomImage(const std::vector<Provider*>& providers, int first, Type type, Args... args)
	{
		if (type < first || size_t(type - first) >= providers.size()) return nullptr;
		auto provider = providers[type - first];
		if (!provider || provider->GetVTableVersion() < 4 || IsRequested(type, args...)) return nullptr;
		Request<Type> request(type, args...);
		return provider->GetCachedImage(type, args...);
	}

	template<class Make>
	static Sexy::MemoryImage* Resolve(Sexy::MemoryImage** slot, Make make)
	{
		if (!slot) return nullptr;
		if (!*slot) *slot = make();
		return *slot;
	}

	// The original page requests a pole pose using the same number as a registered ID.
	static bool IsPolePose(int type, int typeCount, int returnAddress)
	{
		return type == ZOMBIE_CACHED_POLEVAULTER_WITH_POLE &&
			(returnAddress == 0x403176 || type >= typeCount);
	}

	static Sexy::MemoryImage** GetImage(ReanimatorCache* theCache, PVZArray::Member theMember, int theType,
		bool allowPoleFallback = true, bool exposed = false)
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
				return extra->Access(&extra->mPlants[theType - SEED_ZOMBIE_IMP - 1], exposed);
			return nullptr;
		case Member::LawnMowerImages:
			if (theType < NUM_MOWER_TYPES) return &theCache->mLawnMowers[theType];
			if (extra && (size_t)(theType - NUM_MOWER_TYPES) < extra->mMowers.size())
				return extra->Access(&extra->mMowers[theType - NUM_MOWER_TYPES], exposed);
			return nullptr;
		case Member::ZombieImages:
			if (extra && (size_t)(theType - NUM_ZOMBIE_TYPES) < extra->mZombies.size())
				return extra->Access(&extra->mZombies[theType - NUM_ZOMBIE_TYPES], exposed);
			if (theType < NUM_ZOMBIE_TYPES || (allowPoleFallback && theType == ZOMBIE_CACHED_POLEVAULTER_WITH_POLE))
				return &theCache->mZombieImages[theType];
			return nullptr;
		default:
			return nullptr;
		}
	}

	static Sexy::MemoryImage** GetModImage(ReanimatorCache* cache, PVZArray::Member member, int type)
	{
		return GetImage(cache, member, type, true, true);
	}

	static void Update();
	static bool InitHooks();
};
