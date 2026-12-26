#include "../PVZ/PVZ.h"
#include "NewVariationManager.h"
#include "HookInstaller.h"
#include <mutex>

namespace NewVariationManager
{
	static NewTypeTable<INewFilterEffect, ModType::FilterEffect, NUM_FILTER_EFFECTS> gFilters;
	static NewTypeTable<INewDrawVariation, ModType::DrawVariation, VARIATION_AQUARIUM + 1> gVariations;
	// 1051 的 gFilterMap 只有三项。缓存所有权与游戏一致，按原图和滤镜区分。
	static std::map<Sexy::Image*, std::map<int, Sexy::Image*>> gImages;
	static std::recursive_mutex gLock;

	FilterEffect Register(INewFilterEffect* filter, ModInformation* mod)
	{
		return (FilterEffect)gFilters.Register(mod, filter);
	}

	DrawVariation Register(INewDrawVariation* variation, ModInformation* mod)
	{
		return (DrawVariation)gVariations.Register(mod, variation, true);
	}

	DrawVariation SavedType(DrawVariation type) { return gVariations.SavedType(type); }
	DrawVariation RestoreType(DrawVariation type) { return gVariations.RestoreType(type); }

	static Sexy::Image* Cached(Sexy::Image* image, FilterEffect type)
	{
		if (!image || !gFilters.Find(type)) return image;
		std::lock_guard lock(gLock);
		auto [it, added] = gImages[image].try_emplace(type, nullptr);
		// Apply 中再次请求同一原图和滤镜时返回原图，避免无限递归。
		if (added) it->second = FilterEffectCreateImage(image, type);
		return it->second ? it->second : image;
	}

	static void Release(Sexy::Image* image)
	{
		std::lock_guard lock(gLock);
		// 先摘除缓存再调用游戏的虚析构。副本本身也可能曾经被用作另一张图的输入。
		auto node = gImages.extract(image);
		if (!node.empty())
			for (auto& [key, result] : node.mapped()) delete result;
	}

	bool Init()
	{
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		if (!gVariations.Empty())
			hooks.Add(0x46EF00, [](R& r) {
				if (auto e = gVariations.Find(r.edi))
				{
					ModResourceFiles::Scope scope(*e->mMod);
					e->mObject->UpdateReanimationForVariation((Reanimation*)r.eax);
					r.eip = Asm_Ret(0);
				}
			});
		if (gFilters.Empty()) return hooks.Finish();
		hooks.Add(0x447340, [](R& r) {
			if ((unsigned)r.eax < NUM_FILTER_EFFECTS) return;
			r.eax = (int)Cached(*(Sexy::Image**)(r.esp + 4), (FilterEffect)r.eax);
			r.eip = Asm_Ret(0);
		});
		// FilterEffectCreateImage 完成复制和边缘处理之后，继续沿用原版的贴图帧数和脏标记。
		hooks.Add(0x4472B7, [](R& r) {
			if (auto e = gFilters.Find(*(int*)(r.esp + 0x94)))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				auto result = (Sexy::MemoryImage*)r.esi;
				if (result && result->mBits) e->mObject->Apply(result);
				r.eip = 0x447308;
			}
		});
		hooks.Add(0x588980, [](R& r) { Release((Sexy::Image*)r.ecx); });
		hooks.Add(0x446F00, [](R&) {
			std::lock_guard lock(gLock);
			while (!gImages.empty()) Release(gImages.begin()->first);
		});
		return hooks.Finish();
	}
}
