#include "ReanimatorCacheHook.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "NewZombieManager.h"
#include "HookInstaller.h"
#include "../ModInterface/Internal/LawnMowerDefinition.h"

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

	void __stdcall MakeMower(R& r)
	{
		auto type = *(LawnMowerType*)(r.esp + 4);
		if ((unsigned)type < NUM_MOWER_TYPES) return;
		const auto& def = GetLawnMowerDefinition(type);
		r.eax = 0;
		if (type >= NUM_MOWER_TYPES && def.mMowerType == type)
		{
			auto anim = def.mReanimationType == REANIM_NONE ? REANIM_LAWNMOWER : def.mReanimationType;
			auto track = def.mIdleTrack ? def.mIdleTrack : (anim == REANIM_LAWNMOWER ? "anim_normal" : nullptr);
			r.eax = (int)MakeFrame(90, 100, 10, anim == REANIM_POOL_CLEANER ? 25.f : 0.f, def.mScale, anim, track);
		}
		r.eip = Asm_Ret(4);
	}

	void __stdcall MakeZombie(R& r)
	{
		auto type = (ZombieType)r.ecx;
		if ((unsigned)type < NUM_ZOMBIE_TYPES) return;
		// 1051 图鉴内联了 DrawCachedZombie，调用点 403171 专用的 34 仍走带杆姿态。
		if (type == ZOMBIE_CACHED_POLEVAULTER_WITH_POLE &&
			(*(int*)r.esp == 0x403176 || type >= PVZArray::GetZombieTypeCount())) return;
		auto base = NewZombieManager::GetBaseType(type);
		r.eax = 0;
		if ((unsigned)base < NUM_ZOMBIE_TYPES)
		{
			auto anim = GetZombieDefinition(type).mReanimationType;
			if (anim == REANIM_NONE || anim == GetZombieDefinition(base).mReanimationType)
			{
				// 模板僵尸由原版设置路障、铁桶、旗帜等图层。
				r.ecx = base;
				return;
			}
			r.eax = (int)MakeFrame(200, 210, 40, 40, 1, anim, "anim_idle");
		}
		r.eip = Asm_Ret(0);
	}

	void Draw(R& r, Member member)
	{
		auto slot = Cache::GetImage((ReanimatorCache*)r.ebx, member, r.esi);
		auto g = (Sexy::Graphics*)r.edi;
		if (slot && g)
		{
			bool mower = member == Member::LawnMowerImages;
			if (!*slot)
				*slot = mower ? ReanimatorCache::MakeCachedMowerFrame((LawnMowerType)r.esi)
					: ReanimatorCache::MakeCachedZombieFrame((ZombieType)r.esi);
			float x = *(float*)(r.esp + 4) - (mower ? 20.f : 0.f);
			float y = *(float*)(r.esp + 8);
			if (*slot) TodDrawImageScaledF(g, *slot, x, y, g->mScaleX, g->mScaleY);
		}
		r.eip = Asm_Ret(8);
	}
}

bool ReanimatorCacheHook::InitHooks()
{
	DataArrayHooks::Installer hooks;
	hooks.Add(0x46FDC0, [](R& r) {
		auto cache = (ReanimatorCache*)r.edx;
		Dispose(cache);
		auto& images = mFrames[cache];
		images.mPlants.resize(gModManager->getINewPlants().size());
		images.mMowers.resize(gModManager->getINewLawnMowers().size());
		images.mZombies.resize(PVZArray::GetZombieTypeCount() - NUM_ZOMBIE_TYPES);
	});
	hooks.Add(0x46FED0, [](R& r) { Dispose((ReanimatorCache*)r.eax); });
	hooks.Add(0x470010, [](R& r) {
		if ((unsigned)r.esi < NUM_SEED_TYPES) return;
		auto image = GetImage((ReanimatorCache*)r.ebp, Member::PlantImages, r.esi);
		if (image && !*image) *image = ReanimatorCache::MakeCachedPlantFrame((SeedType)r.esi, VARIATION_NORMAL);
		r.edi = image ? (int)*image : 0;
		r.eip = r.edi ? 0x470028 : 0x4700A6;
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
