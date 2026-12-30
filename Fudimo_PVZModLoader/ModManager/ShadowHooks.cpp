#include "EventStages.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/IPlantEvent.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/IZombieEvent.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/ILawnMowerEvent.h"
#include "../ModInterface/INewGridItem.h"
#include "../ModInterface/IGridItemEvent.h"
#include "FudimoIExtraClass.h"
#include "HookInstaller.h"
#include "ModManager.h"
#include "NewPotManager.h"
#include "ShadowHooks.h"
#include <cmath>
#include <type_traits>

namespace ShadowHooks
{
	using R = HookAsm::Register;

	struct Shadow
	{
		float x, y, scale, stretch;

		template<class Provider, class Object>
		void Apply(Provider* provider, Object* object)
		{
			provider->OverrideShadowOffsetAndScaleAndStretch(object,
				gModManager->getIExtraClass(), x, y, scale, stretch);
		}

		bool Visible() const
		{
			return scale != 0 && stretch != 0 && std::isfinite(scale) && std::isfinite(scale * stretch)
				&& std::isfinite(x) && std::isfinite(y);
		}
	};

	// Resolve the actual object type once. Old DLLs have no four-parameter slot.
	template<int NewVersion, int EventVersion, class Object, class Provider, class Event>
	static void Dispatch(Shadow& s, Object* object, int type, int first,
		const std::vector<Provider*>& providers, const std::vector<Event*>& events,
		int (Event::*filter)())
	{
		const auto index = (unsigned)type - (unsigned)first;
		if (index < providers.size())
		{
			auto provider = providers[index];
			if (provider && provider->GetVTableVersion() >= NewVersion) s.Apply(provider, object);
		}
		for (auto event : events)
		{
			if (!event || event->GetVTableVersion() < EventVersion) continue;
			const int wanted = (event->*filter)();
			if (wanted == type || wanted == -1 ||
				(wanted < 0 && !std::is_same_v<Object, Plant>)) s.Apply(event, object);
		}
	}

	static void Adjust(Shadow& s, Plant* plant)
	{
		Dispatch<5, 3>(s, plant, plant->mSeedType, SEED_ZOMBIE_IMP + 1, gModManager->getINewPlants(),
			gModManager->getIPlantEvents(), &IPlantEvent::getPlantType);
	}

	static void Adjust(Shadow& s, Zombie* zombie)
	{
		Dispatch<5, 3>(s, zombie, zombie->mZombieType, NUM_ZOMBIE_TYPES, gModManager->getINewZombies(),
			gModManager->getIZombieEvents(), &IZombieEvent::getZombieType);
	}

	static void Adjust(Shadow& s, LawnMower* mower)
	{
		Dispatch<5, 2>(s, mower, mower->mMowerType, NUM_MOWER_TYPES, gModManager->getINewLawnMowers(),
			gModManager->getILawnMowerEvents(), &ILawnMowerEvent::getLawnMowerType);
	}

	static void Adjust(Shadow& s, GridItem* item)
	{
		if (item->mGridItemType == GRIDITEM_SCARY_POT)
			NewPotManager::OverrideShadow(item, gModManager->getIExtraClass(), s.x, s.y, s.scale, s.stretch);
		Dispatch<4, 2>(s, item, item->mGridItemType, GRIDITEM_IZOMBIE_BRAIN + 1, gModManager->getINewGridItems(),
			gModManager->getIGridItemEvents(), &IGridItemEvent::getGridItemType);
	}

	template<class Stage, class Object>
	static bool TakeShadow(Object* object, Sexy::Graphics* g, bool adjusted, const ShadowDrawParams& args)
	{
		return EventStages::Dispatch(object, {
			.mStage = adjusted ? Stage::DrawShadowBeforeImage : Stage::DrawShadowBeforeAdjust,
			.mGraphics = g, .mShadow = args });
	}

	// A newly registered grid item has no vanilla shadow. Opt in by setting scale.
	void DrawNewGridItem(GridItem* item, Sexy::Graphics* g)
	{
		if (item->mDead) return;
		Shadow s{ -5, 72, 0, 1 };
		auto take = [&](bool adjusted) {
			return TakeShadow<GridItemEventStage>(item, g, adjusted,
				{ item->mPosX + s.x, item->mPosY + s.y, s.scale * s.stretch, s.scale });
		};
		if (take(false)) return;
		Adjust(s, item);
		if (!s.Visible() || take(true)) return;
		auto image = Sexy::GetImageById(Sexy::IMAGE_PLANTSHADOW2_ID);
		if (image) TodDrawImageCelCenterScaledF(g, image, item->mPosX + s.x, item->mPosY + s.y,
			0, s.scale * s.stretch, s.scale);
	}

	// 1051 prepares these arguments immediately before calling the draw routine.
	// Water uses a whole image. Other shadows have a cel index between Y and scale X.
	struct CelArgs { float x, y; int column; float sx, sy; };
	struct ImageArgs { float x, y, sx, sy; };

	template<class Stage, class Args, class Object>
	static void BeforeDraw(R& r, int call, Object* object, Args& args, float x, float y)
	{
		if (!object) return;
		const float stretch = args.sy != 0 ? args.sx / args.sy : 1.0f;
		Shadow s{ x, y, args.sy, stretch };
		auto g = (Sexy::Graphics*)(std::is_same_v<Args, ImageArgs> ? r.ecx : r.eax);
		auto take = [&](bool adjusted) {
			return TakeShadow<Stage>(object, g, adjusted, { args.x, args.y, args.sx, args.sy });
		};
		const bool taken = take(false);
		if (!taken) Adjust(s, object);
		if (taken || !s.Visible())
		{
			r.eip = call + 5; // Leave argument cleanup, graphics state and body drawing to the caller.
			return;
		}
		// Only apply the delta. Preserve native subpixel placement and unequal
		// roof mower scales exactly when a callback leaves them alone.
		if (s.x != x) args.x += s.x - x;
		if (s.y != y) args.y += s.y - y;
		if (s.scale != args.sy || s.stretch != stretch)
		{
			args.sx = s.scale * s.stretch;
			args.sy = s.scale;
		}
		if (take(true)) r.eip = call + 5;
	}

	// Plant::DrawShadow keeps this in EDI until the second coffee-bean
	// occupancy check reuses EDI for Board*. Keep it in the saved EBP once
	// the last board read is past. This needs no global or thread-local state.
	static void __stdcall PlantBranch(R& r)
	{
		// The following test needs the original Board*, including null for a preview.
		if (r.esi != SEED_INSTANT_COFFEE) r.ebp = r.edi;
	}
	static void __stdcall CoffeeBranch(R& r) { r.ebp = r.edi; }

	static void __stdcall PlantShadow(R& r)
	{
		// Local offsets before the caller's DrawShadow(g, dx, dy) translation.
		// A boardless coffee bean skips CoffeeBranch. EDI is still the plant.
		BeforeDraw<PlantEventStage>(r, 0x465A79, (Plant*)(r.ebp ? r.ebp : r.edi), *(CelArgs*)r.esp,
			*(float*)(r.esp + 0x2C), *(float*)(r.esp + 0x24));
	}

	static void __stdcall ZombieShadow(R& r)
	{
		auto& args = *(CelArgs*)r.esp;
		BeforeDraw<ZombieEventStage>(r, 0x5345D0, (Zombie*)r.edi, args, args.x, args.y);
	}

	static void __stdcall WaterShadow(R& r)
	{
		auto& args = *(ImageArgs*)r.esp;
		BeforeDraw<ZombieEventStage>(r, 0x534576, (Zombie*)r.edi, args, args.x, args.y);
	}

	static void __stdcall MowerShadow(R& r)
	{
		auto mower = (LawnMower*)r.ebx;
		auto& args = *(CelArgs*)r.esp;
		BeforeDraw<LawnMowerEventStage>(r, 0x458BA0, mower, args, args.x - mower->mPosX, args.y - mower->mPosY);
	}

	static void __stdcall PotShadow(R& r)
	{
		auto& args = *(CelArgs*)r.esp;
		BeforeDraw<GridItemEventStage>(r, 0x44DBEC, (GridItem*)r.ebp, args,
			args.x - *(int*)(r.esp + 0x38), args.y - r.esi);
	}

	bool Init()
	{
		DataArrayHooks::Installer hooks;
		hooks.Add(0x465960, PlantBranch);
		hooks.Add(0x4659C5, CoffeeBranch);
		hooks.Add(0x465A79, PlantShadow);
		hooks.Add(0x5345D0, ZombieShadow);
		hooks.Add(0x534576, WaterShadow);
		hooks.Add(0x458BA0, MowerShadow);
		hooks.Add(0x44DBEC, PotShadow);
		return hooks.Finish();
	}
}
