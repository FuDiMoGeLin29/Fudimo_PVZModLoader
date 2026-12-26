#include "../PVZ/PVZ.h"
#include "NewGardenManager.h"
#include "HookInstaller.h"

namespace NewGardenManager
{
	static NewTypeTable<INewZenGarden, ModType::Garden, FIRST> gGardens;
	struct Layout
	{
		GardenType mBase;
		std::vector<SpecialGridPlacement> mSpots;
	};
	static std::vector<Layout> gLayouts;

	GardenType SavedType(GardenType type) { return gGardens.SavedType(type); }
	GardenType RestoreType(GardenType type) { return gGardens.RestoreType(type); }

	GardenType Register(INewZenGarden* garden, ModInformation* mod)
	{
		if (!mod || !garden || garden->GetVTableVersion() != 1) return (GardenType)-1;
		ModResourceFiles::Scope scope(*mod);
		auto base = garden->GetBaseType();
		if (base != GARDEN_MAIN && base != GARDEN_MUSHROOM && base != GARDEN_AQUARIUM) return (GardenType)-1;
		int count = 0;
		auto spots = garden->GetPlacements(count);
		if ((unsigned)count > MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y || (count && !spots)) return (GardenType)-1;
		bool used[MAX_GRID_SIZE_X][MAX_GRID_SIZE_Y] = {};
		for (int i = 0; i < count; ++i)
		{
			auto& spot = spots[i];
			if ((unsigned)spot.mGridX >= MAX_GRID_SIZE_X || (unsigned)spot.mGridY >= MAX_GRID_SIZE_Y ||
				used[spot.mGridX][spot.mGridY] || spot.mPixelX < -80 || spot.mPixelX >= 800 ||
				spot.mPixelY < -85 || spot.mPixelY >= 600) return (GardenType)-1;
			used[spot.mGridX][spot.mGridY] = true;
		}
		int type = gGardens.Register(mod, garden, true);
		if (type < 0) return (GardenType)-1;
		auto& layout = gLayouts.emplace_back();
		layout.mBase = base;
		if (count) layout.mSpots.assign(spots, spots + count);
		return (GardenType)type;
	}

	static GardenType Base(GardenType type)
	{
		return gGardens.Find(type) ? gLayouts[type - FIRST].mBase : type;
	}

	static int Next(PlayerInfo* player, int start)
	{
		for (int i = start; player && i < gGardens.Size(); ++i)
		{
			auto entry = gGardens.Find(i);
			if (!entry) continue;
			ModResourceFiles::Scope scope(*entry->mMod);
			if (entry->mObject->CanEnter(player)) return i;
		}
		return -1;
	}

	// 沿用原版切换时清空对象、特效、加载资源和重新摆放的步骤。顺序为原版花园、新增花园、智慧树。
	static void __stdcall ChangeGarden(HookAsm::Register& r)
	{
		auto garden = (ZenGarden*)r.ebp;
		auto player = garden->mApp->mPlayerInfo;
		auto current = garden->mGardenType;
		if (current == GARDEN_MAIN && player->mPurchases[STORE_ITEM_MUSHROOM_GARDEN]) return;
		if ((current == GARDEN_MAIN || current == GARDEN_MUSHROOM) && player->mPurchases[STORE_ITEM_AQUARIUM_GARDEN]) return;
		int next = Next(player, current >= FIRST ? current + 1 : FIRST);
		if (next < FIRST && current < FIRST) return;
		if (next < FIRST && player->mPurchases[STORE_ITEM_TREE_OF_WISDOM])
		{
			r.edi = (int)garden->mApp;
			r.eip = 0x520E9C;
			return;
		}
		auto type = garden->mGardenType = next >= FIRST ? (GardenType)next : GARDEN_MAIN;
		auto base = Base(type);
		garden->mBoard->mBackground = base == GARDEN_MUSHROOM ? BACKGROUND_MUSHROOM_GARDEN :
			base == GARDEN_AQUARIUM ? BACKGROUND_ZOMBIQUARIUM : BACKGROUND_GREENHOUSE;
		r.ecx = BACKGROUND_GREENHOUSE;
		r.eip = 0x520DFB;
	}

	static const SpecialGridPlacement* Spots(GardenType type, int& count)
	{
		if (gGardens.Find(type))
		{
			auto& layout = gLayouts[type - FIRST];
			if (!layout.mSpots.empty())
			{
				count = (int)layout.mSpots.size();
				return layout.mSpots.data();
			}
			type = layout.mBase;
		}
		count = type == GARDEN_MAIN ? 32 : 8;
		return (const SpecialGridPlacement*)(type == GARDEN_MAIN ? 0x69DE50 : type == GARDEN_MUSHROOM ? 0x69E050 : 0x69E0D0);
	}

	static const SpecialGridPlacement* Find(GardenType type, int x, int y, bool pixels)
	{
		int count;
		auto spots = Spots(type, count);
		for (int i = 0; i < count; ++i)
		{
			const auto& s = spots[i];
			if (pixels ? ((unsigned)x - (unsigned)s.mPixelX <= 80 && (unsigned)y - (unsigned)s.mPixelY <= 85) :
				(x == s.mGridX && y == s.mGridY)) return &s;
		}
		return nullptr;
	}

	template<bool PixelToGrid, bool X>
	static void __stdcall Convert(HookAsm::Register& r)
	{
		auto garden = (ZenGarden*)r.eax;
		if (!gGardens.Find(garden->mGardenType)) return;
		auto s = Find(garden->mGardenType, PixelToGrid ? r.ebx : r.edi, PixelToGrid ? r.edi : r.esi, PixelToGrid);
		r.eax = !s ? -1 : PixelToGrid ? (X ? s->mGridX : s->mGridY) : (X ? s->mPixelX : s->mPixelY);
		r.eip = Asm_Ret(0);
	}

	static bool CanPlace(ZenGarden* garden, GardenType type, int x, int y, SeedType seed)
	{
		auto e = gGardens.Find(type);
		if (!e || !Find(type, x, y, false)) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		return e->mObject->CanPlantAt(garden, x, y, seed);
	}

	static bool Add(ZenGarden* garden, const PottedPlant& plant)
	{
		auto player = garden->mApp->mPlayerInfo;
		auto type = plant.mWhichZenGarden;
		if (!player || (unsigned)player->mNumPottedPlants >= MAX_POTTED_PLANTS || !gGardens.Find(type) ||
			(Base(type) == GARDEN_AQUARIUM && !Plant::IsAquatic(plant.mSeedType))) return false;
		bool occupied[MAX_GRID_SIZE_X][MAX_GRID_SIZE_Y] = {};
		for (int i = 0; i < player->mNumPottedPlants; ++i)
		{
			auto& p = player->mPottedPlant[i];
			if (p.mWhichZenGarden == type && (unsigned)p.mX < MAX_GRID_SIZE_X && (unsigned)p.mY < MAX_GRID_SIZE_Y)
				occupied[p.mX][p.mY] = true;
		}
		int count;
		auto spots = Spots(type, count);
		for (int i = 0; i < count; ++i)
		{
			int x = spots[i].mGridX, y = spots[i].mGridY;
			if (occupied[x][y] || ((plant.mX != -1 || plant.mY != -1) && (plant.mX != x || plant.mY != y))) continue;
			if (!CanPlace(garden, type, x, y, plant.mSeedType)) continue;
			int index = player->mNumPottedPlants++;
			auto& target = player->mPottedPlant[index];
			target = plant;
			target.mX = x;
			target.mY = y;
			target.mLastWateredTime = 0;
			if (garden->mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN && garden->mBoard &&
				garden->mApp->mBoard == garden->mBoard && garden->mGardenType == type) garden->PlacePottedPlant(index);
			return true;
		}
		return false;
	}

	bool DrawBackdrop(Board* b, Sexy::Graphics* g)
	{
		if (gGardens.Empty() || !b || !b->mApp || b->mApp->mGameMode != GAMEMODE_CHALLENGE_ZEN_GARDEN) return false;
		auto garden = b->mApp->mZenGarden;
		if (!garden || garden->mBoard != b) return false;
		auto e = gGardens.Find(garden->mGardenType);
		if (!e) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		g->PushState();
		bool drawn = e->mObject->DrawBackdrop(garden, g);
		g->PopState();
		return drawn;
	}

	template<void (INewZenGarden::*Method)(ZenGarden*), int32_t HookAsm::Register::*Source>
	static void __stdcall Event(HookAsm::Register& r)
	{
		auto garden = (ZenGarden*)(r.*Source);
		if (auto e = gGardens.Find(garden->mGardenType))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			(e->mObject->*Method)(garden);
		}
	}

	// 只替换原版的规则判断。真实花园编号仍用于筛选盆栽和写回搬运目标。
	template<int32_t HookAsm::Register::*Source, int Equal, int Other>
	static void __stdcall Aquarium(HookAsm::Register& r)
	{
		r.eip = Base(((ZenGarden*)(r.*Source))->mGardenType) == GARDEN_AQUARIUM ? Equal : Other;
	}

	bool Init()
	{
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		// 原版只统计温室的 32 个位置，其他花园仍共用同一玩家的 200 盆存储。
		hooks.Add(0x51D774, [](R& r) {
			auto n = ((PlayerInfo*)r.eax)->mNumPottedPlants;
			if ((unsigned)n < MAX_POTTED_PLANTS && r.edi < MAX_POTTED_PLANTS - n) return;
			r.eax = true;
			r.eip = 0x51D79D;
		});
		hooks.Add(0x51D8C0, [](R& r) {
			auto garden = *(ZenGarden**)(r.esp + 4);
			auto plant = (PottedPlant*)r.edx;
			if (garden && garden->mApp && garden->mApp->mPlayerInfo && plant &&
				(unsigned)garden->mApp->mPlayerInfo->mNumPottedPlants < MAX_POTTED_PLANTS)
			{
				if ((unsigned)plant->mWhichZenGarden < FIRST) return;
				Add(garden, *plant);
			}
			r.eip = Asm_Ret(4);
		});
		if (gGardens.Empty()) return hooks.Finish();
		hooks.Add(0x41DB75, [](R& r) {
			auto app = (LawnApp*)r.eax;
			if (app->mZenGarden->mGardenType >= FIRST || Next(app->mPlayerInfo, FIRST) >= FIRST)
				r.eip = 0x41DB9A;
		});
		hooks.Add(0x520DC2, ChangeGarden);
		hooks.Add(0x51D697, Event<&INewZenGarden::Initialize, &R::esi>);
		hooks.Add(0x520B30, Event<&INewZenGarden::Update, &R::ecx>);
		hooks.Add(0x5223F0, Event<&INewZenGarden::Leave, &R::ebx>);
		hooks.Add(0x521350, Convert<true, true>);
		hooks.Add(0x5213D0, Convert<true, false>);
		hooks.Add(0x521450, Convert<false, true>);
		hooks.Add(0x5214C0, Convert<false, false>);
		// 自定义布局版本变化时，旧位置没有对应格子就暂不摆放，不删除盆栽。
		hooks.Add(0x51D658, [](R& r) {
			auto garden = (ZenGarden*)r.esi;
			if (garden->mGardenType < FIRST) return;
			auto& pot = ((PlayerInfo*)r.ecx)->mPottedPlant[r.edi];
			if (pot.mWhichZenGarden == garden->mGardenType && !Find(garden->mGardenType, pot.mX, pot.mY, false))
				r.eip = 0x51D66B;
		});
		hooks.Add(0x40E0BE, [](R& r) {
			auto garden = (ZenGarden*)r.ecx;
			if (garden->mGardenType >= FIRST && !CanPlace(garden, garden->mGardenType, r.ebp, r.edi, (SeedType)r.esi))
				r.eip = 0x40E511;
			else r.eip = Base(garden->mGardenType) == GARDEN_AQUARIUM ? 0x40E0C8 : 0x40E4BF;
		}, OriginalCodeLocation_Without);
		hooks.Add(0x51D3DE, [](R& r) {
			r.eax = Base(((ZenGarden*)r.ebp)->mGardenType);
			r.eip = r.eax == GARDEN_MUSHROOM ? 0x51D3E6 : 0x51D3FE;
		}, OriginalCodeLocation_Without);
		hooks.Add(0x51D53F, Aquarium<&R::ebp, 0x51D545, 0x51D553>, OriginalCodeLocation_Without);
		hooks.Add(0x521149, Aquarium<&R::eax, 0x521153, 0x5211DF>, OriginalCodeLocation_Without);
		hooks.Add(0x410580, Aquarium<&R::ecx, 0x410586, 0x4105CC>, OriginalCodeLocation_Without);
		hooks.Add(0x521A6E, Aquarium<&R::ebp, 0x521A74, 0x521A8E>, OriginalCodeLocation_Without);
		hooks.Add(0x46570B, [](R& r) {
			r.eip = Base(((ZenGarden*)r.ecx)->mGardenType) == GARDEN_MAIN ? 0x465A81 : 0x465715;
		}, OriginalCodeLocation_Without);
		hooks.Add(0x521537, [](R& r) {
			if (Base(((ZenGarden*)r.edx)->mGardenType) == GARDEN_AQUARIUM) r.eflags |= 0x40;
		}, OriginalCodeLocation_Front);
		hooks.Add(0x521564, [](R& r) {
			auto garden = (ZenGarden*)r.edx;
			if (garden->mGardenType < FIRST) return;
			int count;
			r.ecx = (int)Spots(garden->mGardenType, count);
			r.eax = count;
			r.eip = 0x52159E;
		});
		hooks.Add(0x51FEFD, [](R& r) {
			auto garden = (ZenGarden*)r.edi;
			if (garden->mGardenType < FIRST) return;
			int count;
			r.esi = (int)Spots(garden->mGardenType, count);
			r.ecx = 0;
			r.eax = count;
			r.eip = 0x51FF3C;
		});
		return hooks.Finish();
	}
}
