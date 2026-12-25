#include "../../Mod/TerraceTerrain.inl"
#include "MapPreviewTests.inl"
#include "MapZoomTests.inl"

namespace
{
	struct TerraceTest : INewMiniGame
	{
		ExampleHooks::TerraceTerrain terrain;
		bool MapMouseWheel(Board*, IMiniGameMap* map, int x, int y, int delta) override
		{
			map->SetZoom(map->GetZoom() + delta * 0.1f, x, y);
			return true;
		}
		MiniGameDefinition GetMiniGameDefinition() override
		{
			MiniGameDefinition d;
			d.mName = "Terraces";
			return d;
		}
		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			terrain.GetMapDefinition(d);
			return true;
		}
	};
}

// 1051 Projectile::Draw builds a screen-space matrix for spinning/scaled sprites.
// Follow one throw while the camera moves, including a frame above the top edge.
static void TestLobCamera(Board* b, MiniGameMap& map)
{
	int oldX = map.GetCameraX(), oldY = map.GetCameraY();
	Projectile shot = {};
	shot.mBoard = b;
	shot.mMotionType = MOTION_LOBBED;
	Register draw = {};
	float args[9] = {};
	draw.esp = (int)args;
	draw.esi = (int)&shot;
	auto rotate = registered.at(0x46E7CF);
	for (auto type : { PROJECTILE_CABBAGE, PROJECTILE_KERNEL, PROJECTILE_BUTTER,
		PROJECTILE_MELON, PROJECTILE_WINTERMELON })
	{
		shot.mProjectileType = type;
		shot.mPosX = 180.25f;
		shot.mPosY = 475.5f;
		shot.mPosZ = 0;
		shot.mVelZ = -7;
		shot.mAccZ = 0.115f;
		for (int tick = 0; tick <= 120; ++tick)
		{
			map.SetCamera(tick * 5, tick * 4);
			if (tick)
			{
				float oldGround = map.GetRowY(shot.mPosX - map.mViewX, 3);
				shot.mPosX += 8;
				float dy = map.GetRowY(shot.mPosX - map.mViewX, 3) - oldGround;
				shot.mVelZ += shot.mAccZ;
				shot.mPosY += dy;
				shot.mPosZ += shot.mVelZ - dy;
			}
			// Include fractional sprite centers and the Board offset from a screen shake.
			float x = shot.mPosX + 19.5f + 4, y = shot.mPosY + shot.mPosZ + 20.5f + 7;
			args[4] = 0.95f;
			args[6] = x;
			args[7] = y;
			args[8] = 17;
			Projectile before = shot;
			rotate(draw);
			CHECK(args[6] == x - map.GetCameraX() && args[7] == y - map.GetCameraY());
			CHECK(args[4] == 0.95f && args[8] == 17 && !draw.eip);
			CHECK(shot.mPosX == before.mPosX && shot.mPosY == before.mPosY && shot.mPosZ == before.mPosZ);
		}
	}
	shot.mBoard = nullptr;
	args[6] = 603.75f;
	args[7] = 290.5f;
	rotate(draw);
	CHECK(args[6] == 603.75f && args[7] == 290.5f);
	map.SetCamera(oldX, oldY);
	puts("PASS: camera follows five lobbed sprites for 121 frames each, world trajectory unchanged");
}

static void TestTerraces()
{
	// Prove that the sample's three steps are not a limit. Exercise a narrow ridge
	// and multiple steps in a single projectile update.
	LawnMapDefinition def;
	MiniGameTile tiles[101] = {};
	int widths[101];
	for (int i = 0; i <= 100; ++i)
	{
		widths[i] = 2;
		tiles[i].mGroundHeight = i * 5;
	}
	def.mColumns = 101;
	def.mRows = 1;
	def.mTiles = tiles;
	def.mColumnWidths = widths;
	MiniGameMap steps;
	CHECK(steps.Build(def, BACKGROUND_1_DAY));
	CHECK(steps.GetHeight() == 600 && steps.GetRowY(0, 0) == 500 && steps.GetRowY(201, 0) == 0);
	MiniGameCell picked;
	CHECK(steps.WorldToCell(201, 1, picked) && picked.mCol == 100);
	Projectile testShot = {};
	testShot.mRow = 0;
	testShot.mX = steps.mViewX;
	CHECK(steps.BlocksShot(&testShot, steps.mViewX + 198));
	TerraceTest game;
	ModInformation mod;
	mod.mModId = "ExampleMod";
	struct OldMap : TerraceTest { int GetVTableVersion() override { return 3; } } old;
	CHECK(ModResourceManager::RegisterNewMiniGame(&old, &mod) < 0);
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
	int frame[8] = {};
	r.esp = (int)frame;
	auto fire = [&](int addr) { r.eip = 0; registered.at(addr)(r); };
	auto start = [&]() {
		frame[1] = (int)b;
		fire(0x40AF90);
		r.esi = (int)b;
		fire(0x40A635);
		r.ebp = (int)b;
		fire(0x40B00D);
	};
	start();
	auto& map = gGame.mMap;
	// Terraces uses the stock day type for rules only. Neither door layer belongs here.
	auto canvas = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	r.ecx = (int)b;
	r.eax = (int)canvas;
	CHECK(b->mBackground == BACKGROUND_1_DAY);
	fire(0x41653A);
	CHECK(r.eip == 0x41653F);
	fire(0x4172D9);
	CHECK(r.eip == 0x4172DE && graphicsStack.empty());
	free(canvas);
	TestMapPreview(b, map);
	TestMapZoom(b, map);
	TestLobCamera(b, map);
	CHECK(map.HasRelief() && map.GetWidth() == 1280 && map.GetHeight() == 884);
	MiniGameCell c;
	for (int row = 0; row < 8; ++row)
		for (int col = 0; col < 16; ++col)
		{
			CHECK(map.GetCell(col, row, c));
			int x = c.mX + 40, y = (c.mY + c.mRightY) / 2 + 50;
			r.ebx = (int)b;
			r.eax = row;
			r.ecx = col;
			fire(0x41C740);
			CHECK(r.eax == map.mViewY + c.mY);
			CHECK(map.GetRowY((float)x, row) == (c.mY + c.mRightY) / 2.0f);
			map.SetCamera(x - 350, y - 250);
			int sx, sy;
			map.WorldToScreen(x, y, sx, sy);
			CHECK(map.ScreenToCell(sx, sy, c) && c.mRow == row && c.mCol == col);
			CHECK(map.BoardRow(x + map.mViewX, y + map.mViewY) == row);
			CHECK(PlantingRow(b, map, sx, sy, SEED_PEASHOOTER) == row);
		}
	CHECK(map.Surface(2, 1, true) - map.Surface(3, 1) == 24);
	CHECK(map.Surface(5, 1, true) - map.Surface(6, 1) == 24);
	CHECK(map.Surface(8, 1, true) - map.Surface(9, 1) == 24);
	CHECK(!map.WorldToCell(900, 340, c) && map.LandingY(900, 340) == 357 && map.LandingY(900, 326) == 311);
	CHECK(map.WorldToCell(280, 570, c) && c.mRow == 5);
	CHECK(map.GetRowY(280, 4) == 480.5f);
	CHECK(map.GetRowY(280, 6) == 662);
	CHECK(map.GetRowY(1000, 6) == 655); // local descent and shared ascent
	for (int col = 1; col < 16; ++col) CHECK(map.Surface(col - 1, 4, true) == map.Surface(col, 4));

	auto& shot = MakeItem(b->mProjectiles);
	auto& z = MakeItem(b->mZombies);
	shot.mBoard = z.mBoard = b;
	auto launch = [&](int col, int row) {
		shot.mRow = row;
		shot.mX = map.mViewX + map.Left(col) + 20;
		shot.mPosX = (float)shot.mX;
		shot.mProjectileType = PROJECTILE_PEA;
		shot.mMotionType = MOTION_STRAIGHT;
		shot.mShadowY = (float)(map.mViewY + map.Surface(col, row) + 67);
		r.ebp = (int)&shot;
		fire(0x46CA88);
	};
	for (int i = 0; i < 3; ++i)
	{
		launch(1 + i * 3, i);
		int edge = map.mViewX + map.Left(3 + i * 3);
		shot.mX = edge - 34;
		r.esi = (int)&shot;
		shot.mPosX = (float)edge - 31;
		fire(0x46D186);
		CHECK(r.eip == 0x46D1E0);
		z.mX = edge - 75;
		r.edx = (int)&z;
		fire(0x46D063);
		CHECK(r.eip == 0x46D04E);
		shot.mPosX++;
		fire(0x46CE9D);
		CHECK(r.eip == 0x46D04E);
		fire(0x46D186);
		CHECK(r.eip == 0x46D1D1);
		shot.mMotionType = MOTION_HOMING;
		CHECK(!map.BlocksShot(&shot, edge));
		shot.mMotionType = MOTION_LOBBED;
		CHECK(!map.BlocksShot(&shot, edge));
	}
	launch(3, 4);
	CHECK(shot.mShadowY == map.mViewY + map.GetRowY(260, 4) + 67);
	CHECK(!map.BlocksShot(&shot, map.RightEdge()));
	launch(3, 6);
	CHECK(!map.BlocksShot(&shot, 760));
	CHECK(!map.BlocksShot(&shot, 841)); // step to 20 is below the launch height of 22
	r.ebx = (int)b;
	fire(0x46E91C);
	CHECK(r.eip == 0x46E95A);
	// Zombie uses +75 for its feet and mower uses its original +40.
	for (int caller : { 0x5318E4, 0x458941 })
	{
		r.eax = (int)b;
		r.ecx = 0;
		frame[1] = caller;
		*(float*)&frame[2] = 260;
		fire(0x41C6C1);
		CHECK(*(float*)&frame[2] == map.mViewY + (caller == 0x5318E4 ? 60 : 84));
	}
	auto& plant = MakeItem(b->mPlants);
	plant.mRow = 7;
	plant.mPlantCol = 2;
	plant.mY = 864;
	CHECK(!map.SetTile(2, 7, { 0, GRIDSQUARE_GRASS, true, INT_MAX, 0 }));
	CHECK(map.SetTile(2, 7, { 0, GRIDSQUARE_GRASS, true, -19, 11 }));
	CHECK(plant.mY == 883 && map.GetHeight() == 903);
	map.SetCamera(9999, 9999);
	launch(4, 1);
	bytes.clear();
	SaveGameContext save = {};
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && *(int*)bytes.data() == MG03);
	start();
	CHECK(!map.Tile(2, 7).mGroundHeight && map.mLaunchHeights.empty());
	r.ebp = (int)app;
	fire(0x44F804);
	auto copy = bytes;
	bytes.resize(60);
	auto reader = Reader();
	MiniGameManager::SyncGame(&reader, b);
	CHECK(reader.mFailed);
	bytes = copy;
	reader = Reader();
	MiniGameManager::SyncGame(&reader, b);
	CHECK(!reader.mFailed && reader.mBuffer.mReadBitPos == bytes.size() * 8);
	fire(0x44F817);
	CHECK(map.Tile(2, 7).mGroundHeight == -19 && map.Tile(2, 7).mSlopeHeight == 11);
	CHECK(map.GetCameraY() == 403 && map.GetCameraX() == 560);
	CHECK(!map.BlocksShot(&shot, 500) && map.BlocksShot(&shot, 520));
	r.edi = (int)app;
	fire(0x44F380);
	free(b->mProjectiles.mBlock);
	free(b->mZombies.mBlock);
	free(b->mPlants.mBlock);
	free(app);
	free(b);
	gMiniGames.clear();
	gRegistrationClosed = false;
	registered.clear();
	bytes.clear();
	puts("PASS: 128 cells, three ledges, ramps, cliff hits, landings, slot reuse, MG03 and edits");
}
