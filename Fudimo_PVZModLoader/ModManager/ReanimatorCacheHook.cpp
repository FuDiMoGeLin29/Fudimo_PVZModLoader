#include "ReanimatorCacheHook.h"
#include <cstring>
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "ModDataManager.h"
#include "HookInstaller.h"
#include "SharedFrames.inl"
#include "LoadImageHook.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/INewLawnMower.h"

namespace
{
	using Cache = ReanimatorCacheHook;
	using PVZArray::Member;
	using R = HookAsm::Register;
	static_assert(offsetof(ReanimatorCache, mLawnMowers) == 0xE4 && offsetof(ReanimatorCache, mZombieImages) == 0xF4);
	static_assert(sizeof(ReanimatorCache) == 0x184);

	void Dispose(ReanimatorCache* cache)
	{
		auto frames = Cache::mFrames.extract(cache);
		if (frames.empty()) return;
		for (auto image : frames.mapped().mPlants) delete image;
		for (auto image : frames.mapped().mMowers) delete image;
		for (auto image : frames.mapped().mZombies) delete image;
	}

	Sexy::MemoryImage* MakeFrame(int width, int height, float x, float y, float scale, ReanimationType type, const char* track)
	{
		if ((unsigned)type >= (unsigned)gReanimatorDefCount) return nullptr;
		auto image = ReanimatorCache::MakeBlankMemoryImage(width, height);
		if (!image) return nullptr;
		Sexy::Graphics g(image);
		g.SetLinearBlend(true);
		g.mScaleX = g.mScaleY = scale;
		ReanimatorCache::DrawReanimatorFrame(&g, x, y, type, track, VARIATION_NORMAL);
		return image;
	}

	// The cache destroys its frames. Resource images may be shared by many types
	// (and even by different caches), so never hand the game a borrowed pointer.
	Sexy::MemoryImage* CopyFrame(Sexy::Image* source)
	{
		if (!source || source->mWidth <= 0 || source->mHeight <= 0 ||
			source->mWidth > INT_MAX / 4 / source->mHeight) return nullptr;
		auto frame = ReanimatorCache::MakeBlankMemoryImage(source->mWidth, source->mHeight);
		if (!frame) return nullptr;
		// 1051's software blit blends the source against transparent black. It
		// rounds RGB down even for opaque pixels, and can discard hidden RGB.
		// Only the two native MemoryImage layouts guarantee a GetBits slot.
		constexpr uintptr_t MemoryImageTable = 0x6724A4, DDImageTable = 0x67238C;
		uintptr_t table;
		std::memcpy(&table, source, sizeof(table));
		if (table == MemoryImageTable || table == DDImageTable)
		{
			if (auto bits = static_cast<Sexy::MemoryImage*>(source)->GetBits())
			{
				std::memcpy(frame->mBits, bits, size_t(source->mWidth) * source->mHeight * sizeof(*bits));
				frame->BitsChanged();
				return frame;
			}
		}
		Sexy::Graphics g(frame);
		g.DrawImage(source, 0, 0);
		return frame;
	}

	bool HasPlant(int type)
	{
		return type > SEED_ZOMBIE_IMP && size_t(type - SEED_ZOMBIE_IMP - 1) < gModManager->getINewPlants().size();
	}

	void __stdcall MakePlant(R& r)
	{
		auto type = (SeedType)r.ecx;
		if ((unsigned)type < NUM_SEED_TYPES) return;
		r.eax = 0;
		if (HasPlant(type))
		{
			auto variation = *(DrawVariation*)(r.esp + 4);
			auto source = Cache::CustomImage(gModManager->getINewPlants(), SEED_ZOMBIE_IMP + 1, type, variation);
			if (auto frame = CopyFrame(source)) r.eax = (int)frame;
			else if ((unsigned)gPlantDefs[type].mReanimationType < (unsigned)gReanimatorDefCount)
				return; // use the game's animation renderer
		}
		r.eip = Asm_Ret(4);
	}

	Sexy::MemoryImage* PlantFrame(ReanimatorCache* cache, SeedType type, DrawVariation variation)
	{
		auto slot = Cache::GetImage(cache, Member::PlantImages, type);
		if (!slot || !HasPlant(type)) return nullptr;
		if (variation == VARIATION_NORMAL && *slot) return *slot;
		if (variation != VARIATION_NORMAL)
			for (auto node = cache->mImageVariationList.mHead; node; node = node->mNext)
				if (node->mValue.mSeedType == type && node->mValue.mDrawVariation == variation)
					return node->mValue.mImage;

		if (Cache::IsRequested(type, variation)) return nullptr;
		auto& fallback = Cache::mFrames.at(cache).mStaticPlants;
		if (fallback.count({ type, variation })) return nullptr;
		auto frame = ReanimatorCache::MakeCachedPlantFrame(type, variation);
		if (!frame)
		{
			if (gPlantDefs[type].mReanimationType == REANIM_NONE) fallback.emplace(type, variation);
			return nullptr;
		}
		if (variation == VARIATION_NORMAL) *slot = frame;
		else cache->mImageVariationList.AddHead({ type, variation, frame }); // released by the game
		return frame;
	}

	void __stdcall DrawPlant(R& r)
	{
		if ((unsigned)r.esi < NUM_SEED_TYPES) return;
		r.edi = (int)PlantFrame((ReanimatorCache*)r.ebp, (SeedType)r.esi, (DrawVariation)r.edx);
		r.eip = r.edi ? 0x470028 : 0x4700A6;
	}

	void __stdcall MakeMower(R& r)
	{
		auto type = *(LawnMowerType*)(r.esp + 4);
		if ((unsigned)type < NUM_MOWER_TYPES) return;
		const auto& def = GetLawnMowerDefinition(type);
		r.eax = 0;
		auto source = Cache::CustomImage(gModManager->getINewLawnMowers(), NUM_MOWER_TYPES, type);
		if (auto frame = CopyFrame(source)) r.eax = (int)frame;
		else if (type >= NUM_MOWER_TYPES && def.mMowerType == type)
		{
			auto anim = def.mReanimationType == REANIM_NONE ? REANIM_LAWNMOWER : def.mReanimationType;
			auto track = def.mIdleTrack ? def.mIdleTrack : (anim == REANIM_LAWNMOWER ? "anim_normal" : nullptr);
			r.eax = (int)MakeFrame(90, 100, 10, anim == REANIM_POOL_CLEANER ? 25.f : 0.f, def.mScale, anim, track);
		}
		r.eip = Asm_Ret(4);
	}

	Sexy::MemoryImage* MakeZombiePortrait(ZombieType type)
	{
		auto source = Cache::CustomImage(gModManager->getINewZombies(), NUM_ZOMBIE_TYPES, type);
		if (auto frame = CopyFrame(source)) return frame;
		const auto anim = GetZombieDefinition(type).mReanimationType;
		if ((unsigned)anim >= (unsigned)gReanimatorDefCount) return nullptr;
		if (anim != REANIM_ZOMBIE)
			return MakeFrame(200, 210, 40, 40, 1, anim, "anim_idle");

		// The shared animation contains all the equipment layers. Match the
		// game's idle frame, without creating a live zombie or running callbacks.
		Reanimation body;
		body.ReanimationInitializeType(40.f, 40.f, anim);
		if (!body.mDefinition || !body.mTrackInstances) return nullptr;
		body.SetFramesForLayer("anim_idle");
		auto layers = type;
		switch (ModDataManager::GetZombieHelm(type))
		{
		case HELMTYPE_TRAFFIC_CONE: layers = ZOMBIE_TRAFFIC_CONE; break;
		case HELMTYPE_PAIL: layers = ZOMBIE_PAIL; break;
		}
		Zombie::SetupReanimLayers(&body, layers);
		auto image = ReanimatorCache::MakeBlankMemoryImage(200, 210);
		if (!image) return nullptr;
		Sexy::Graphics g(image);
		g.SetLinearBlend(true);
		body.Draw(&g);
		return image;
	}

	void __stdcall MakeZombie(R& r)
	{
		auto type = (ZombieType)r.ecx;
		if ((unsigned)type < NUM_ZOMBIE_TYPES) return;
		int count = PVZArray::GetZombieTypeCount();
		if (Cache::IsPolePose(type, count, *(int*)r.esp)) return;
		r.eax = type >= NUM_ZOMBIE_TYPES && type < count ? (int)MakeZombiePortrait(type) : 0;
		r.eip = Asm_Ret(0);
	}

	void Draw(R& r, Member member)
	{
		auto slot = Cache::GetImage((ReanimatorCache*)r.ebx, member, r.esi, false);
		auto g = (Sexy::Graphics*)r.edi;
		bool mower = member == Member::LawnMowerImages;
		if (slot && g && (*slot || !(mower ? Cache::IsRequested((LawnMowerType)r.esi)
			: Cache::IsRequested((ZombieType)r.esi))))
		{
			auto frame = Cache::Resolve(slot, [&] {
				return mower ? ReanimatorCache::MakeCachedMowerFrame((LawnMowerType)r.esi)
					: ReanimatorCache::MakeCachedZombieFrame((ZombieType)r.esi);
			});
			float x = *(float*)(r.esp + 4) - (mower ? 20.f : 0.f);
			float y = *(float*)(r.esp + 8);
			if (frame) TodDrawImageScaledF(g, frame, x, y, g->mScaleX, g->mScaleY);
		}
		r.eip = Asm_Ret(8);
	}
}

void ReanimatorCacheHook::Update()
{
	if (!Memory64::gHost.load()) return;
	auto app = *(LawnApp**)0x6A9EC0;
	if (!app || !app->mLoadingThreadCompleted) return;
	LoadImageHook::Update();
	for (auto& [cache, frames] : mFrames)
		if (frames.mStorage) frames.mStorage->Update();
}

bool ReanimatorCacheHook::InitHooks()
{
	DataArrayHooks::Installer hooks;
	hooks.Add(0x46FDC0, [](R& r) {
		auto cache = (ReanimatorCache*)r.edx;
		Dispose(cache);
		auto& frames = mFrames[cache];
		if (Memory64::gHost.load()) frames.mStorage = std::make_unique<SharedFrames>();
		frames.Resize(gModManager->getINewPlants().size(), gModManager->getINewLawnMowers().size(),
			gModManager->getINewZombies().size());
	});
	hooks.Add(0x46FED0, [](R& r) { Dispose((ReanimatorCache*)r.eax); });
	hooks.Add(0x46F550, MakePlant);
	hooks.Add(0x470010, DrawPlant); // normal
	hooks.Add(0x46FFC1, DrawPlant); // variation
	// DrawSeedType bypasses DrawCachedPlant for sprite-only definitions. Keep
	// its original sheet selection unless the mod supplied a frame.
	hooks.Add(0x466287, [](R& r) {
		auto type = (SeedType)r.ecx;
		if (!HasPlant(type)) return;
		const auto& def = gPlantDefs[type];
		if (def.mReanimationType != REANIM_NONE) return;
		auto app = *(LawnApp**)0x6A9EC0;
		if (app && PlantFrame(app->mReanimatorCache, type, (DrawVariation)r.edx)) r.eip = 0x466297;
		else if (!def.mPlantImage || !*def.mPlantImage) r.eip = 0x466367;
	});
	hooks.Add(0x46F330, MakeMower);
	hooks.Add(0x46F8A0, MakeZombie);
	hooks.Add(0x470110, [](R& r) {
		if ((unsigned)r.esi >= NUM_MOWER_TYPES) Draw(r, Member::LawnMowerImages);
	});
	hooks.Add(0x470170, [](R& r) {
		if ((unsigned)r.esi >= NUM_ZOMBIE_TYPES) Draw(r, Member::ZombieImages);
	});
	return hooks.Finish();
}
