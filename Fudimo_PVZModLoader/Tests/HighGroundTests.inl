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
static int layoutSeed = -1, placedSeeds = 0;
Plant* Board::AddPlant(int col, int row, SeedType type, SeedType)
{
	if (layoutSeed >= 0)
	{
		CHECK(col == 1 && row == 2 && type == layoutSeed);
		++placedSeeds;
		return nullptr;
	}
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
	struct Day : INewBackground
	{
		Sexy::Image* image = nullptr;
		Sexy::Image* GetImage() override { return image; }
	} day;
	ExampleHooks::HighGroundBackground terrain(day);
	ModInformation mod;
	mod.mModId = "ExampleMod";
	mod.mNewBackgroundStartType = NUM_BACKGROUND_TYPES;
	int type = ModResourceManager::RegisterNewBackground(&terrain, &mod);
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
	CHECK(terrain.GetMapDefinition(layout) && layout.mRows == 6 && layout.mVersion == 2);
	CHECK(map.GetRows() == layout.mRows && map.GetColumns() == 9 && !map.MaxX() && !map.MaxY());
	CHECK(map.HasRelief() && map.mViewY == 50 && map.GetHeight() == 540);
	auto graphics = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	std::vector<std::pair<Sexy::Rect, Sexy::Rect>> rects;
	std::vector<std::pair<Sexy::Rect, Sexy::Color>> fills;
	terrainRects = &rects;
	terrainFills = &fills;
	auto drawBase = [&]() {
		Register render{};
		render.esi = (int)b;
		render.ebp = (int)graphics;
		render.eax = type;
		registered.at(0x4162D2)(render);
		CHECK(graphicsStack.empty() && graphics->mTransX == 0 && graphics->mTransY == 0);
		return render.eip;
	};
	CHECK(drawBase() == 0x4162DB && rects.empty() && fills.empty());
	day.image = (Sexy::Image*)calloc(1, sizeof(Sexy::Image));
	day.image->mWidth = 1400;
	day.image->mHeight = 600;
	terrain.mImage = (Sexy::Image*)calloc(1, sizeof(Sexy::Image));
	terrain.mImage->mWidth = 1400;
	terrain.mImage->mHeight = 600;
	backgroundDrawCount = 0;
	CHECK(drawBase() == 0x416527 && drawnBackground == terrain.mImage);
	CHECK(backgroundX + map.mViewX == -220 && backgroundY + map.mViewY == 0);
	CHECK(backgroundDrawCount == 1 && rects.empty() && fills.empty());
	int frame[] = { 0, 0, (int)b, (int)graphics };
	Register after{};
	after.ebp = (int)frame;
	registered.at(0x4172CC)(after);
	CHECK(backgroundDrawCount == 1 && rects.empty() && fills.empty() && graphicsStack.empty());
	// An old image cannot be used with the new six-row layout.
	terrain.mImage->mWidth = 1915;
	terrain.mImage->mHeight = 821;
	CHECK(drawBase() == 0x416527 && backgroundDrawCount == 1);
	CHECK(!rects.empty() && !fills.empty());
	free(terrain.mImage);
	terrain.mImage = drawnBackground = nullptr;
	terrainRects = nullptr;
	terrainFills = nullptr;
	free(day.image);
	free(graphics);
	// The stock image covers each pixel once except for the exposed cliff face.
	std::vector<unsigned char> coverage(1400 * 600);
	for (auto& pair : rects)
	{
		auto& src = pair.first;
		auto& dst = pair.second;
		int x = dst.mX + 260, y = dst.mY + map.mViewY;
		CHECK(src.mX == x && src.mWidth == dst.mWidth);
		CHECK(src.mY >= 0 && src.mHeight > 0 && src.mY + src.mHeight <= 600);
		CHECK(x >= 0 && y >= 0 && dst.mWidth > 0 && dst.mHeight > 0);
		CHECK(x + dst.mWidth <= 1400 && y + dst.mHeight <= 600);
		for (int line = y; line < y + dst.mHeight; ++line)
			for (int col = x; col < x + dst.mWidth; ++col)
				CHECK(!coverage[line * 1400 + col]++);
	}
	for (int y = 0; y < 600; ++y)
		for (int x = 0; x < 1400; ++x)
			CHECK(coverage[y * 1400 + x] == !(x >= 580 && x < 980 && y >= 390 && y < 420));
	for (auto& pair : fills)
	{
		auto& dst = pair.first;
		if (pair.second.mAlpha != 255) continue;
		int x = dst.mX + 260, y = dst.mY + map.mViewY;
		CHECK(x >= 0 && y >= 0 && x + dst.mWidth <= 1400 && y + dst.mHeight <= 600);
		for (int line = y; line < y + dst.mHeight; ++line)
			for (int col = x; col < x + dst.mWidth; ++col)
				coverage[line * 1400 + col] = 1;
	}
	CHECK(std::find(coverage.begin(), coverage.end(), 0) == coverage.end());
	MiniGameCell cell;
	CHECK(!map.ScreenToCell(400, 400, cell)); // exposed step
	CHECK(!map.ScreenToCell(300, 590, cell));
	ExampleHooks::HighGroundMowerEvent event(type);
	mgr.getILawnMowerEvents().push_back(&event);
	LawnMowerHook::InitHooks();
	auto& mower = MakeItem(b->mLawnMowers);
	mower.mMowerType = LAWNMOWER_LAWN;
	mower.mMowerState = MOWER_READY;
	mower.mPosX = -21;
	mower.mBoard = b;
	for (int row = 0; row < layout.mRows; ++row)
	{
		mower.mRow = row;
		// Replay LawnMowerInitialize's GetPosYBasedOnRow and the event dispatch.
		struct { int savedRow, caller; float x; } args{ row, 0x458053, -120 };
		Register init{};
		init.esp = (int)&args;
		init.eax = (int)b;
		init.ecx = row;
		registered.at(0x41C6C1)(init);
		CHECK(init.eip == 0x41C71B && args.x == 80 + 85 * row);
		mower.mPosY = args.x + 23;
		mower.mAltitude = 0;
		init.ebp = (int)&mower;
		registered.at(0x4581CF)(init);
		// Match the stock 100px day lane relative to its bottom. The cached sprite
		// and shadow both use mPosY - mAltitude, so their own offsets cancel.
		CHECK(map.GetCell(0, row, cell));
		const int bottom = map.mViewY + cell.mY + cell.mHeight;
		CHECK(bottom == 165 + row * 85);
		auto checkMower = [&]() {
			const float drawY = mower.mPosY - mower.mAltitude;
			CHECK(drawY - bottom == 23.0f - 100.0f);
			CHECK(mower.mPosX == -21 && mower.mPosY == args.x + 23);
			CHECK(drawY + 19 + (49.6f + 26 * 0.8f) * 0.85f < 600);
		};
		checkMower();
		for (auto state : { MOWER_READY, MOWER_ROLLING_IN })
		{
			mower.mMowerState = state;
			mower.mPosY = args.x + 50;
			mower.mAltitude = 37.5f;
			BindMap(b, true);
			CHECK(mower.mMowerState == state);
			checkMower();
		}
		mower.mMowerState = MOWER_READY;
		for (int col = 0; col < 9; ++col)
		{
			bool raised = col >= 4 && row < 4;
			CHECK((b->mGridSquareType[col][row] == GRIDSQUARE_HIGH_GROUND) == raised);
			r.ebx = (int)b;
			r.ecx = col;
			r.eax = row;
			registered.at(0x41C740)(r);
			CHECK(r.eax == 80 + 85 * row - (raised ? 30 : 0));
			CHECK(map.ScreenToCell(80 + col * 80, r.eax + 42, cell));
			CHECK(cell.mCol == col && cell.mRow == row && cell.mHeight == 85);
			CHECK(map.mViewY + cell.mY == r.eax);
			CHECK(map.ScreenToCell(map.mViewX + cell.mX, r.eax, cell) && cell.mCol == col && cell.mRow == row);
			CHECK(map.ScreenToCell(map.mViewX + cell.mX + 79, r.eax + 84, cell) && cell.mCol == col && cell.mRow == row);
			r.edi = col;
			r.esi = row;
			registered.at(0x46C7BC)(r);
			CHECK(r.eip == 0x46C7C3 && (*(int*)((uintptr_t)b + (unsigned)r.eax * 4) == GRIDSQUARE_HIGH_GROUND) == raised);
		}
		// 1051 CheckForHighGround samples the front of a pea at x + 30.
		for (int x : { 329, 330, 331 })
		{
			Projectile shot{};
			shot.mBoard = b;
			shot.mRow = row;
			shot.mX = x;
			shot.mPosX = (float)x;
			shot.mMotionType = MOTION_STRAIGHT;
			shot.mProjectileType = PROJECTILE_PEA;
			r.esi = (int)&shot;
			registered.at(0x46D186)(r);
			CHECK(r.eip == (row < 4 && x >= 330 ? 0x46D1D1 : 0x46D1E0));
			shot.mOnHighGround = true;
			registered.at(0x46D186)(r);
			CHECK(r.eip == 0x46D1E0);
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
	mower.mMowerState = MOWER_TRIGGERED;
	mower.mPosX = 401;
	mower.mPosY = 123;
	BindMap(b, true);
	CHECK(mower.mPosX == 401 && mower.mPosY == 123);
	mgr.getILawnMowerEvents().pop_back();
	free(b->mLawnMowers.mBlock);
	b->mLawnMowers.mBlock = nullptr;
	r.edi = (int)app;
	registered.at(0x44F380)(r);
	free(app);
	free(b);
	gMiniGames.clear();
	gRegistrationClosed = false;
	gBackgroundSettings.clear();
	mgr.getINewBackgrounds().clear();
	registered.clear();
	printf("PASS: ModTemplete high ground, %d tiles, 30 px lift, six bottom-aligned mowers on start and resume, three starting lanes and pea front edge\n", layout.mRows * layout.mColumns);
}
