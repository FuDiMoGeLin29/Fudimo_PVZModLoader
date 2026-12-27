// Exercise the production draw callbacks with 1051 call frames. No game memory required.
#include "ModManager/ShadowHooks.cpp"

namespace ShadowTests
{
	using ShadowHooks::CelArgs;
	using ShadowHooks::ImageArgs;
	static CelArgs gridDraw;
	static int draws;

	template<class Base, class Object>
	struct Probe : Base
	{
		Object* expected = nullptr;
		bool old = false;
		int calls = 0;
		int version = Base::GetVTableVersion();
		int GetVTableVersion() override { return version - int(old); }
		float x = 0, y = 0, scale = 0, stretch = 0;
		void OverrideShadowOffsetAndScaleAndStretch(Object* object, IExtraClass* extra,
			float& dx, float& dy, float& size, float& width) override
		{
			CHECK(!old && object == expected && extra == gModManager->getIExtraClass());
			++calls;
			x = dx; y = dy; scale = size; stretch = width;
			dx += 3; dy -= 2; size += 0.5f; width *= 2;
		}
	};

	struct PlantType : Probe<INewPlant, Plant>
	{
		PlantDefinition GetPlantDef() override { return {}; }
	};
	struct ZombieTypeHandler : Probe<INewZombie, Zombie>
	{
		ZombieDefinition GetZombieDefinition() override { return {}; }
	};
	struct Pot : Probe<INewScaryPot, GridItem>
	{
		const char* GetTypeId() override { return old ? "OldPot" : "Pot"; }
		void Open(GridItem*, int, int) override {}
	};
	struct Hide : IZombieEvent
	{
		int getZombieType() override { return ZOMBIE_NORMAL; }
		void OverrideShadowOffsetAndScaleAndStretch(Zombie*, IExtraClass*, float&, float&, float& scale, float&) override
		{
			scale = 0;
		}
	};

	static void Run()
	{
		ModManager mgr;
		auto previous = gModManager;
		gModManager = &mgr;
		auto saved = registered;
		CHECK(ShadowHooks::Init());
		Register r{};
		auto fire = [&](int address) { r.eip = 0; registered.at(address)(r); };

		// Use different local and translated positions. EBX is not a Plant*.
		struct PlantFrame { CelArgs args; float gap[4]; float localY, pad, localX; };
		static_assert(offsetof(PlantFrame, localX) == 0x2C && offsetof(PlantFrame, localY) == 0x24);
		PlantFrame plantFrame{ { 37, 81, 0, 1, 1 }, {}, 51, 0, -3 };
		auto plant = (Plant*)calloc(1, sizeof(Plant));
		PlantType plantType;
		Probe<IPlantEvent, Plant> plantEvent;
		struct WrongPlant : Probe<IPlantEvent, Plant>
		{
			int getPlantType() override { return SEED_SUNFLOWER; }
		} wrong;
		plantType.expected = plantEvent.expected = plant;
		mgr.getINewPlants() = { &plantType };
		mgr.getIPlantEvents() = { &wrong, &plantEvent };
		plant->mSeedType = (SeedType)(SEED_ZOMBIE_IMP + 1);
		r.esp = (int)&plantFrame;
		r.edi = (int)plant;
		r.esi = plant->mSeedType;
		r.ebp = 777;
		fire(0x465960);
		fire(0x465A79);
		CHECK(plantType.calls == 1 && plantEvent.calls == 1 && !wrong.calls);
		CHECK(plantType.x == -3 && plantType.y == 51 && plantEvent.x == 0 && plantEvent.y == 49);
		CHECK(plantFrame.args.x == 43 && plantFrame.args.y == 77 && plantFrame.args.column == 0);
		CHECK(plantFrame.args.sx == 8 && plantFrame.args.sy == 2);
		plantType.old = plantEvent.old = true;
		fire(0x465A79);
		CHECK(plantType.calls == 1 && plantEvent.calls == 1 && plantFrame.args.sx == 8);
		plantEvent.old = false;
		r.esi = plant->mSeedType = SEED_INSTANT_COFFEE;
		r.ebp = 777;
		fire(0x465960);
		CHECK(r.ebp == 777);
		fire(0x4659C5);
		r.edi = 777;
		fire(0x465A79);
		CHECK(plantEvent.calls == 2 && plantType.calls == 1);
		r.edi = (int)plant;
		r.ebp = 0;
		fire(0x465960);
		CHECK(r.ebp == 0 && r.edi == (int)plant); // test ebp,ebp must skip both occupancy checks.
		fire(0x465A79);
		CHECK(plantEvent.calls == 3);
		free(plant);

		ZombieTypeHandler zombieType;
		Probe<IZombieEvent, Zombie> zombieEvent;
		Hide hide;
		auto zombie = (Zombie*)calloc(1, sizeof(Zombie));
		zombie->mZombieType = (ZombieType)NUM_ZOMBIE_TYPES;
		zombieType.expected = zombieEvent.expected = zombie;
		mgr.getINewZombies() = { &zombieType };
		mgr.getIZombieEvents() = { &zombieEvent, &hide };
		CelArgs land{ 11, 92, 0, 1, 1 };
		ImageArgs water{ 11, 67, 1, 1 };
		r.edi = (int)zombie;
		r.esp = (int)&land;
		fire(0x5345D0);
		CHECK(land.x == 17 && land.y == 88 && land.sx == 8 && land.sy == 2 && land.column == 0);
		r.esp = (int)&water;
		fire(0x534576);
		CHECK(water.x == 17 && water.y == 63 && water.sx == 8 && water.sy == 2);
		CHECK(zombieType.calls == 2 && zombieEvent.calls == 2 && zombieEvent.scale == 1.5f);
		zombieType.old = zombieEvent.old = true;
		fire(0x534576);
		CHECK(zombieType.calls == 2 && zombieEvent.calls == 2 && !r.eip);
		zombie->mZombieType = ZOMBIE_NORMAL;
		fire(0x534576);
		CHECK(r.eip == 0x53457B);
		r.esp = (int)&land;
		fire(0x5345D0);
		CHECK(r.eip == 0x5345D5);
		free(zombie);

		LawnMower mower{};
		Probe<INewLawnMower, LawnMower> mowerType;
		Probe<ILawnMowerEvent, LawnMower> mowerEvent;
		mowerType.expected = mowerEvent.expected = &mower;
		mgr.getINewLawnMowers() = { &mowerType };
		mgr.getILawnMowerEvents() = { &mowerEvent };
		mower.mPosX = 123.25f;
		mower.mPosY = 345.5f;
		mower.mMowerType = LAWNMOWER_ROOF;
		CelArgs roof{ 107.25f, 356.5f, 0, 1, 1.2f };
		r.ebx = (int)&mower;
		r.esp = (int)&roof;
		mowerEvent.old = true;
		fire(0x458BA0);
		CHECK(roof.sx == 1 && roof.sy == 1.2f && !mowerType.calls);
		mowerEvent.old = false;
		fire(0x458BA0);
		CHECK(mowerEvent.x == -16 && mowerEvent.y == 11 && mowerEvent.scale == 1.2f);
		CHECK(fabs(mowerEvent.stretch - 1 / 1.2f) < 1e-6 && roof.x == 110.25f && roof.y == 354.5f);
		mower.mMowerType = (LawnMowerType)NUM_MOWER_TYPES;
		fire(0x458BA0);
		CHECK(mowerType.calls == 1 && mowerEvent.calls == 2);

		auto grid = (GridItem*)calloc(1, sizeof(GridItem));
		Probe<INewGridItem, GridItem> gridType;
		Probe<IGridItemEvent, GridItem> gridEvent;
		gridType.expected = gridEvent.expected = grid;
		mgr.getINewGridItems() = { &gridType };
		mgr.getIGridItemEvents() = { &gridEvent };
		grid->mGridItemType = (GridItemType)(GRIDITEM_IZOMBIE_BRAIN + 1);
		grid->mPosX = 200; grid->mPosY = 100;
		gridType.old = gridEvent.old = true;
		ShadowHooks::DrawNewGridItem(grid, nullptr);
		CHECK(!draws);
		gridType.old = gridEvent.old = false;
		ShadowHooks::DrawNewGridItem(grid, nullptr);
		CHECK(gridType.calls == 1 && gridType.scale == 0 && gridEvent.scale == 0.5f && draws == 1);
		CHECK(gridDraw.x == 201 && gridDraw.y == 168 && gridDraw.sx == 4 && gridDraw.sy == 1);
		grid->mDead = true;
		ShadowHooks::DrawNewGridItem(grid, nullptr);
		CHECK(draws == 1);
		grid->mDead = false;
		grid->mGridItemType = GRIDITEM_SCARY_POT;
		struct PotFrame { CelArgs args; int gap[9]; int left; };
		static_assert(offsetof(PotFrame, left) == 0x38);
		PotFrame potFrame{ { 30, 157, 0, 1.3f, 1.3f }, {}, 35 };
		r.esp = (int)&potFrame;
		r.ebp = (int)grid;
		r.esi = 85;
		ModInformation owner;
		owner.mModId = "ShadowTest";
		Pot pot, oldPot;
		oldPot.old = true;
		pot.expected = grid;
		grid->mScaryPotType = NewPotManager::Register(&pot, &owner);
		CHECK(grid->mScaryPotType > SCARYPOT_SUN);
		fire(0x44DBEC);
		CHECK(pot.calls == 1 && pot.x == -5 && pot.y == 72 && gridType.calls == 1);
		CHECK(gridEvent.calls == 2 && gridEvent.x == -2 && gridEvent.y == 70);
		CHECK(potFrame.args.x == 36 && potFrame.args.y == 153);
		grid->mScaryPotType = NewPotManager::Register(&oldPot, &owner);
		CHECK(grid->mScaryPotType > SCARYPOT_SUN);
		fire(0x44DBEC);
		CHECK(!oldPot.calls && gridEvent.calls == 3);
		NewPotManager::gPots.mEntries.resize(NewPotManager::gPots.mEntries.size() - 2);
		ModTypeManager::gRegisteredTypes.erase({ ModType::ScaryPot, "ShadowTest:Pot" });
		ModTypeManager::gRegisteredTypes.erase({ ModType::ScaryPot, "ShadowTest:OldPot" });
		free(grid);
		registered = saved;
		gModManager = previous;
		puts("PASS: shadow offsets, scale, stretch, type filtering, old slots, coffee, pool, roof, pots and custom grid items");
	}
}

Sexy::Image* Sexy::GetImageById(ResourceId id)
{
	CHECK(id == IMAGE_PLANTSHADOW2_ID);
	return (Sexy::Image*)1;
}
void TodDrawImageCelCenterScaledF(Sexy::Graphics*, Sexy::Image*, float x, float y, int column, float sx, float sy)
{
	ShadowTests::gridDraw = { x, y, column, sx, sy };
	++ShadowTests::draws;
}
