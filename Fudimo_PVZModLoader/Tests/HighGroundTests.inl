// The loader and the SDK example are compiled together here with stand-ins for game calls.
#include "ModManager/ModResourceFiles.h"
#include "../../Mod/HighGround.inl"
#include <filesystem>
#include <fstream>
#include "DirectResourceTests.inl"

static void TestModResourceFiles()
{
	namespace fs = std::filesystem;
	using namespace ModResourceFiles;
	auto root = fs::temp_directory_path() / ("FudimoPaths-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64()));
	CHECK(fs::create_directory(root));
	std::vector<ModInformation> mods(2);
	for (int i = 0; i < 2; ++i)
	{
		auto folder = root / "mods" / (i ? "Second" : "First");
		mods[i].mGameDirectory = root.string();
		mods[i].mDllDirectory = folder.string();
		fs::create_directories(folder / "aaa/bbb");
		fs::create_directories(folder / "images");
		std::ofstream(folder / "aaa/bbb/c.png") << i;
		std::ofstream(folder / "images/111.png") << i;
	}
	std::ofstream(root / "mods/Second/images/other.png") << 3;
	fs::create_directories(root / "images");
	fs::create_directories(root / "aaa/bbb");
	std::ofstream(root / "images/111.png") << 4;
	std::ofstream(root / "images/other.png") << 5;
	std::ofstream(root / "aaa/bbb/only_in_game.png") << 6;
	auto readOne = [](const char* name) { return std::ifstream(name).get(); };
	auto first = Qualify(mods[0], "aaa/bbb/c.png");
	auto second = Qualify(mods[1], "aaa\\bbb\\c.png");
	CHECK(first != second && !strcmp(PakName(first.c_str(), mods), "aaa\\bbb\\c.png"));
	CHECK(readOne(Resolve(first.c_str(), mods)) == '0');
	CHECK(readOne(Resolve(second.c_str(), mods)) == '1');
	CHECK(Qualify(mods[0], first.c_str()) == first);
	CHECK(Qualify(mods[0], "./mods/First/aaa/bbb/c.png") == first);
	CHECK(Qualify(mods[0], "mods/FirstExtra/c.png") == "mods\\First\\mods\\FirstExtra\\c.png");
	CHECK(Qualify(mods[0], "!special") == "!special");
	auto dbcs = mods;
	dbcs[0].mDllDirectory = dbcs[0].mGameDirectory + "\\mods\\A\x81\x5cZ";
	auto dbcsName = Qualify(dbcs[0], "images/111.png");
	CHECK(!strcmp(PakName(dbcsName.c_str(), dbcs), "images\\111.png"));
	CHECK(!strcmp(PakName("compiled\\mods\\First\\reanim\\test.reanim.compiled", mods),
		"compiled\\reanim\\test.reanim.compiled"));
	CHECK(!strcmp(Resolve("images\\111.png", mods), "images\\111.png"));
	{
		Scope a(mods[0]);
		CHECK(readOne(Resolve("images\\111.png", mods)) == '0');
		CHECK(readOne(Resolve("images\\other.png", mods)) == '5');
		CHECK(readOne(Resolve("mods\\First\\images\\other.png", mods)) == '5');
		CHECK(readOne(Resolve("aaa\\bbb\\only_in_game.png", mods)) == '6');
		CHECK(!strcmp(Resolve("C:\\game\\images\\111.png", mods), "C:\\game\\images\\111.png"));
		{
			Scope b(mods[1]);
			CHECK(readOne(Resolve("images/111.png", mods)) == '1');
			CHECK(readOne(Resolve(first.c_str(), mods)) == '0');
		}
		CHECK(readOne(Resolve("aaa\\bbb\\c.png", mods)) == '0');
	}
	CHECK(!gOwner);
	TestDirectResources(mods);
	fs::remove_all(root);
	puts("PASS: owner-scoped folder lookup, nested paths, delayed XML cache keys and original PAK names");
}

static int highGroundPlants, highGroundZombies;
Plant* Board::AddPlant(int col, int row, SeedType type, SeedType)
{
	CHECK(type == SEED_PEASHOOTER);
	CHECK((row == 1 && col == 1) || (row == 2 && col == 5) || (row == 4 && col == 1));
	highGroundPlants |= 1 << row;
	return nullptr;
}
Zombie* Board::AddZombieInRow(ZombieType type, int row, int wave)
{
	CHECK(type == ZOMBIE_NORMAL && wave == Zombie::ZOMBIE_WAVE_DEBUG);
	highGroundZombies |= 1 << row;
	return nullptr;
}

static void TestHighGround(ModManager& mgr)
{
	ExampleHooks::HighGroundBackground terrain;
	ModInformation mod;
	mod.mModId = "ExampleMod";
	mod.mNewBackgroundStartType = NUM_BACKGROUND_TYPES;
	int type = ModResourceManager::RegisterBackground(&terrain, &mod);
	CHECK(type == NUM_BACKGROUND_TYPES);
	ExampleHooks::HighGroundGame game(type);
	int mode = ModResourceManager::RegisterNewMiniGame(&game, &mod);
	CHECK(mode == NUM_GAME_MODES);
	registered.clear();
	ModResourceManager::Init();
	CHECK(MiniGameManager::InitHooks());
	auto b = (Board*)calloc(1, sizeof(Board));
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	app->mBoard = b;
	app->mGameMode = (GameMode)mode;
	b->mApp = app;
	Register r = {};
	int stack[] = { 0, (int)b };
	r.esp = (int)stack;
	registered.at(0x40AF90)(r);
	r.esi = (int)b;
	registered.at(0x40A635)(r);
	r.ebp = (int)b;
	registered.at(0x40B00D)(r);
	r.edi = (int)b;
	registered.at(0x40BE2E)(r);
	CHECK(highGroundPlants == 22 && highGroundZombies == 22);
	auto& map = gGame.mMap;
	LawnMapDefinition layout = {};
	CHECK(terrain.GetMapDefinition(layout) && layout.mRows >= 5 && layout.mRows <= MAX_GRID_SIZE_Y);
	CHECK(map.GetRows() == layout.mRows && map.GetColumns() == 9 && !map.MaxX() && !map.MaxY());
	for (int row = 0; row < layout.mRows; ++row)
	{
		for (int col = 0; col < 9; ++col)
		{
			bool raised = col >= 4 && row < 4;
			CHECK((b->mGridSquareType[col][row] == GRIDSQUARE_HIGH_GROUND) == raised);
			r.ebx = (int)b;
			r.ecx = col;
			r.eax = row;
			registered.at(0x41C740)(r);
			CHECK(r.eax == map.mViewY + map.GetRowY((float)map.Left(col), row) - (raised ? 30 : 0));
			r.edi = col;
			r.esi = row;
			registered.at(0x46C7BC)(r);
			CHECK(r.eip == 0x46C7C3 && (*(int*)((uintptr_t)b + (unsigned)r.eax * 4) == GRIDSQUARE_HIGH_GROUND) == raised);
		}
		// 1051 CheckForHighGround samples the front of a pea at x + 30.
		for (int x : { 329, 330, 331 })
		{
			r.ecx = (int)b;
			r.eax = x + 30;
			registered.at(0x41C4C0)(r);
			r.ebp = (int)b;
			r.ecx = row;
			registered.at(0x46D1C3)(r);
			CHECK(r.eip == 0x46D1CA);
			CHECK((*(int*)((uintptr_t)b + (unsigned)r.edx * 4) == GRIDSQUARE_HIGH_GROUND) == (row < 4 && x >= 330));
		}
	}
	r.edi = (int)app;
	registered.at(0x44F380)(r);
	free(app);
	free(b);
	gMiniGames.clear();
	gRegistrationClosed = false;
	gBackgroundSettings.clear();
	mgr.getINewBackgrounds().clear();
	registered.clear();
	printf("PASS: ModTemplete high ground, %d tiles, 30 px lift, three starting lanes and pea front edge\n", layout.mRows * layout.mColumns);
}
