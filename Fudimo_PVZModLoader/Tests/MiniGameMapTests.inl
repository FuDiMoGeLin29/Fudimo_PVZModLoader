// Stand-ins for the two original ice images and the 1051 drawing calls.
bool Coin::IsLevelAward() { return mType == COIN_TROPHY || mType == COIN_AWARD_PRESENT; }
bool Coin::IsPresentWithAdvice() { return mType == COIN_PRESENT_MINIGAMES; }

// The game supplies the easing curve. Check its arguments and simulate the endpoints.
int TodAnimateCurve(int start, int end, int age, int from, int to, TodCurves curve)
{
	CHECK(end == start + 250 && age > start && from == -80 && to == -21 && curve == CURVE_EASE_IN_OUT);
	return age >= end ? to : from;
}

static int iceStart, iceEnd;
static std::vector<std::pair<Sexy::Rect, Sexy::Color>>* terrainFills;
void Sexy::Graphics::FillRect(int x, int y, int width, int height)
{
	if (terrainFills) terrainFills->emplace_back(Sexy::Rect(x, y, width, height), mColor);
}
int Sexy::Image::GetWidth() { return 72; }
int Sexy::Image::GetHeight() { return 42; }
Sexy::Color::Color(int r, int g, int b, int a) : mRed(r), mGreen(g), mBlue(b), mAlpha(a) {}
void Sexy::Graphics::SetColorizeImages(bool enabled) { mColorizeImages = enabled; }
void Sexy::Graphics::SetColor(const Color& color) { mColor = color; }
static std::vector<std::pair<Sexy::Rect, Sexy::Rect>>* terrainRects;
void Sexy::Graphics::DrawImage(Image*, const Rect& dst, const Rect& src)
{
	if (terrainRects)
	{
		terrainRects->emplace_back(src, dst);
		return;
	}
	CHECK(src.mX >= 0 && src.mWidth > 0 && src.mX + src.mWidth <= 72);
	CHECK(dst.mWidth == src.mWidth && dst.mHeight == 42);
	if (!iceEnd) iceStart = dst.mX;
	else CHECK(iceEnd == dst.mX);
	iceEnd = dst.mX + dst.mWidth;
}

// Uses the same Win32 register and save-buffer doubles as MiniGameTests.
struct HillsTest : INewMiniGame
{
	int cols = 12;
	int ready = 0;
	int hits = 0;
	int terrainDraws = 0;
	void DrawMap(Board*, IMiniGameMap* map, Sexy::Graphics* g) override
	{
		CHECK(g->mClipRect == Sexy::Rect(6, 10, 790, 590));
		CHECK(g->mTransX == 44 - map->GetCameraX() && g->mTransY == 87 - map->GetCameraY());
		++terrainDraws;
	}
	MiniGameTile tiles[96] = {};
	MiniGameDefinition GetMiniGameDefinition() override
	{
		MiniGameDefinition d;
		d.mName = "Hills";
		return d;
	}
	bool GetMapDefinition(LawnMapDefinition& d) override
	{
		static const int widths[] = { 80, 90, 70, 80, 80, 80, 80, 80, 80, 80, 80, 80 };
		static const int heights[] = { 90, 110, 100, 100, 100, 100, 100, 100 };
		static const int slope[] = { 0, 20, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
		d.mRows = 8;
		d.mColumns = cols;
		d.mColumnWidths = widths;
		d.mRowHeights = heights;
		d.mElevation = slope;
		d.mTiles = tiles;
		return true;
	}
	void OnMapReady(Board*, IMiniGameMap* map, bool loading) override
	{
		CHECK(map->GetColumns() == 12 && map->GetRows() == 8);
		ready += loading ? 10 : 1;
	}
	bool MapMouseDown(Board*, IMiniGameMap*, const MiniGameCell& c, int) override
	{
		CHECK(c.mCol == 11 && c.mRow == 7);
		++hits;
		return true;
	}
};

int Board::LeftFogColumn() { return 5; }
bool Sexy::SexyAppBase::Is3DAccelerated() { return true; }

static void TestMapGraveStone(Board* b, MiniGameMap& map)
{
	using namespace ArrayTest;
	auto& looks = Grid<Member::GridCelLook>(b->mGridCelLook);
	auto& offsets = Grid<Member::GridCelOffset>(b->mGridCelOffset);
	auto item = (GridItem*)calloc(1, sizeof(GridItem));
	item->mBoard = b;
	Register r = {};
	r.ebp = (int)item;
	for (auto xy : { std::pair<int, int>(2, 3), { 2, 7 }, { 11, 3 }, { 11, 7 }, { 12, 0 }, { 0, -1 } })
	{
		int x = item->mGridX = xy.first, y = item->mGridY = xy.second;
		bool valid = map.Contains(x, y);
		looks[x][y] = 17;
		offsets[x][y][0] = -3;
		offsets[x][y][1] = 4;
		r.ecx = (int)b;
		registered.at(0x44D3E5)(r);
		CHECK(r.eip == 0x44D3F6 && r.esi == (valid ? 17 : 0) && r.edx == (valid ? -3 : 0) && r.eax == (valid ? 4 : 0));
		r.eax = (int)b;
		registered.at(0x44E0AA)(r);
		CHECK(r.eip == 0x44E0B8 && r.eax == (int)b && r.edx == (valid ? -3 : 0) && r.ecx == (valid ? 4 : 0));
		r.esi = (int)b;
		r.edx = x;
		registered.at(0x44D4D2)(r);
		CHECK(r.eip == (valid ? 0x44D4E2 : 0x44D58E));
	}
	// Second column is 90 pixels wide. The next one starts at 40 + 80 + 90, not 200.
	r.ebx = (int)b;
	r.ecx = r.edi = 2;
	registered.at(0x44D617)(r);
	CHECK(r.eip == 0x44D620 && r.eax == 210);
	r.eax = (int)b;
	registered.at(0x44E0F6)(r);
	CHECK(r.eip == 0x44E0FF && r.esi == 210);
	registered.at(0x44D8AC)(r);
	CHECK(r.eip == 0x44D8B5 && r.eax == 210);
	item->mBoard = nullptr;
	r.eip = 0;
	registered.at(0x44D3E5)(r);
	CHECK(!r.eip && r.eax == 210);
	free(item);
	map.mVisuals.clear();
	puts("PASS: native and extended gravestones, particles, grave buster clipping, variable column widths and crater position");
}

static void TestMapFog(Board* b, MiniGameMap& map)
{
	using namespace ArrayTest;
	auto& fog = Grid<Member::GridCelFog>(b->mGridCelFog);
	auto& look = Grid<Member::GridCelLook>(b->mGridCelLook);
	int frame[6] = {};
	Register r = {};
	r.esp = (int)frame;
	r.ebp = (int)b;
	r.eax = 5;
	frame[4] = 3;
	fog[5][6] = 199;
	fog[11][7] = INT_MAX;
	fog[11][8] = 11;
	registered.at(0x41A65B)(r);
	CHECK(r.eip == 0x41A6A9 && !fog[4][0] && fog[5][6] == 200 && fog[11][7] == 255 && fog[11][8] == 14);
	auto plant = (Plant*)calloc(1, sizeof(Plant));
	plant->mPlantCol = 11;
	plant->mRow = 7;
	frame[1] = (int)b;
	frame[2] = (int)plant;
	r.ebx = 1;
	fog[10][6] = 20;
	registered.at(0x41A430)(r);
	CHECK(r.eip == 101 && fog[10][6] == 20 && fog[11][7] == 249 && fog[11][8] == 8);
	r.ebx = 4;
	fog[8][5] = fog[8][6] = 20;
	registered.at(0x41A430)(r);
	CHECK(fog[8][5] == 20 && fog[8][6] == 14 && fog[10][6] == 14 && fog[11][8] == 2);
	free(plant);
	for (int x = 0; x < map.GetColumns(); ++x)
		for (int y = 0; y <= map.GetRows(); ++y) fog[x][y] = 0;
	auto canvas = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	auto image = (Sexy::Image*)calloc(1, sizeof(Sexy::Image));
	image->mWidth = 1280;
	image->mHeight = 170;
	image->mNumCols = 8;
	image->mNumRows = 1;
	std::vector<std::pair<Sexy::Rect, Sexy::Rect>> rects;
	terrainRects = &rects;
	fog[11][8] = 255;
	look[11][0] = 10;
	DrawMapFog(b, map, canvas, image, true);
	CHECK(graphicsStack.empty() && !canvas->mColorizeImages && rects.size() == 2);
	CHECK(rects[0].first.mX == 320 && rects[0].second.mX == 865 && rects[1].second.mX == 945);
	CHECK(rects[0].second.mY == 830 && rects[0].second.mHeight == 200);
	rects.clear();
	DrawMapFog(b, map, canvas, image, false);
	CHECK(rects.size() == 2 && rects[0].second.mX == 875 && rects[0].second.mY == 833);
	rects.clear();
	canvas->mClipRect = Sexy::Rect(0, 0, 800, 600);
	canvas->mScaleX = canvas->mScaleY = 1;
	DrawMapFog(b, map, canvas, image, true);
	CHECK(rects.empty());
	canvas->mTransX = -240;
	canvas->mTransY = -320;
	DrawMapFog(b, map, canvas, image, true);
	CHECK(rects.size() == 2);
	rects.clear();
	canvas->mTransX = canvas->mTransY = 0;
	canvas->mScaleX = canvas->mScaleY = 0.5f;
	DrawMapFog(b, map, canvas, image, true);
	CHECK(rects.size() == 2);
	terrainRects = nullptr;
	free(canvas);
	free(image);
	map.mVisuals.clear();
	puts("PASS: map fog updates, lantern and torchwood radius, extra fog row, world drawing and edge overlap");
}

static void TestMap(Board* b, LawnApp* app)
{
	HillsTest game;
	auto add = [&] { return ModResourceManager::RegisterNewMiniGame(&game, nullptr); };
	game.cols = 0;
	CHECK(add() == -1);
	game.cols = INT_MAX;
	CHECK(add() == -1);
	game.cols = 12;
	game.tiles[95].mType = -3;
	CHECK(add() == -1);
	game.tiles[95] = { 7, GRIDSQUARE_POOL, false };
	auto mode = add();
	CHECK(mode >= NUM_GAME_MODES);
	game.tiles[95] = {};
	registered.clear();
	CHECK(MiniGameManager::InitHooks());
	Register r = {};
	int frame[20] = {};
	auto fire = [&](int address) {
		r.esp = (int)frame;
		r.eip = 0;
		registered.at(address)(r);
	};
	auto start = [&]() {
		app->mGameMode = (GameMode)mode;
		b->mLevelComplete = false;
		b->mBackground = BACKGROUND_1_DAY;
		frame[1] = (int)b;
		fire(0x40AF90);
		r.ebp = (int)b;
		fire(0x40B00D);
		r.edi = (int)b;
		fire(0x40BE2E);
	};
	start();
	auto& map = gGame.mMap;
	CHECK(game.ready == 1 && map.GetWidth() == 960 && map.GetHeight() == 820);
	TestMapGraveStone(b, map);
	TestMapFog(b, map);

	CutScene scene = {};
	scene.mBoard = b;
	scene.mSodTime = 30;
	scene.mGraveStoneTime = 50;
	scene.mCrazyDaveTime = 20;
	r.ebp = (int)&scene;
	fire(0x43BE70); // empty mower pool, skip the fixed six-row loop
	CHECK(r.eip == 0x43BEE8);
	DataArray<LawnMower>::DataArrayItem fleet[8] = {};
	auto& pool = b->mLawnMowers;
	CHECK(!pool.mBlock);
	pool.mBlock = fleet;
	pool.mMaxSize = 8;
	pool.mNextKey = DATA_ARRAY_KEY_FIRST; // This fixture bypasses DataArrayInitialize.
	r.ebp = (int)b;
	fire(0x40BC7A);
	CHECK(r.eip == 0x40BC80 && r.ebx == (int)map.mRows.data());
	for (int row = 0; row < 8; ++row)
	{
		fleet[row].mID = 0x10000 + row;
		auto& car = fleet[row].mItem;
		car.mBoard = b;
		car.mRow = row;
		car.mMowerState = MOWER_READY;
		car.mPosX = -160;
		pool.mFreeListHead = pool.mMaxUsedCount = pool.mSize = row + 1;
		r.edi = row + 1;
		fire(0x40BD1E);
		CHECK(r.eip == (row < 7 ? 0x40BC80 : 0x40BD27));
	}
	const int times[] = { 1300, 1250, 1200, 1150, 1100, 1050 };
	for (int tick : { 1150, 1151, 1190, 1400, 1650 })
	{
		scene.mCutsceneTime = tick;
		UpdateMapMowerIntro(&scene, map, times);
		for (int row = 0; row < 8; ++row)
		{
			auto& car = fleet[row].mItem;
			int startTime = 1400 - 250 * row / 7;
			CHECK(car.mVisible == (tick > startTime));
			CHECK(car.mPosX == (tick <= startTime ? -160 : tick < startTime + 250 ? -80 : -21));
		}
	}
	auto& seventh = fleet[6].mItem;
	auto& eighth = fleet[7].mItem;
	seventh.mVisible = eighth.mVisible = false;
	seventh.mPosX = eighth.mPosX = -160;
	seventh.mDead = true;
	eighth.mMowerState = MOWER_TRIGGERED;
	FinishMapMowerIntro(b, map);
	CHECK(!seventh.mVisible && !eighth.mVisible);
	seventh.mDead = false;
	eighth.mMowerState = MOWER_READY;
	r.edi = (int)b;
	fire(0x40BE2E); // skipped intro
	CHECK(seventh.mVisible && eighth.mVisible && seventh.mPosX == -21 && eighth.mPosX == -21);
	puts("PASS: eight mower rows, staggered entry, skipped intro and inactive mowers");
	CHECK(map.GetRowY(40, 1) == 100 && map.GetRowY(80, 1) == 90);
	CHECK(map.GetRowY(80, 2) == 200 && map.RightEdge() == 1040);
	CHECK(!map.SetTile(12, 7, {}) && !map.SetTile(-1, 0, {}));
	CHECK(map.Ground(11, 7) == GRIDSQUARE_POOL && map.Tile(11, 7).mType == 7);
	MiniGameCell c;
	CHECK(!map.ScreenToCell(39, 90, c) && !map.ScreenToCell(40, 80, c));
	for (int y = 0; y < 8; ++y)
		for (int x = 0; x < 12; ++x)
		{
			CHECK(map.GetCell(x, y, c));
			CHECK(map.WorldToCell(c.mX, c.mY, c) && c.mCol == x && c.mRow == y);
			int cx = c.mX + c.mWidth / 2, cy = (c.mY + c.mRightY + c.mHeight) / 2;
			map.SetCamera(cx - 300, cy - 200);
			int sx, sy;
			map.WorldToScreen(cx, cy, sx, sy);
			CHECK(map.ScreenToCell(sx, sy, c) && c.mCol == x && c.mRow == y);
		}
	map.SetCamera(INT_MAX, INT_MAX);
	CHECK(map.GetCameraX() == 240 && map.GetCameraY() == 320);
	frame[1] = VK_LEFT;
	r.ecx = (int)b;
	fire(0x41B820);
	CHECK(r.eip == 101 && map.GetCameraX() == 200);
	b->mPaused = true;
	fire(0x41B820);
	CHECK(!r.eip && map.GetCameraX() == 200);
	b->mPaused = false;
	map.SetCamera(240, 320);
	frame[1] = (int)b->mChallenge;
	frame[2] = 720;
	frame[3] = 530;
	frame[4] = 1;
	fire(0x421F10);
	CHECK(game.hits == 1 && r.eip == 101);
	frame[1] = 720;
	frame[2] = 530;
	r.edx = 530;
	r.ecx = (int)b;
	fire(0x41C2D0);
	CHECK(r.eax == 11);
	r.esi = (int)b;
	fire(0x41C320);
	CHECK(r.eax == 7);
	// World y=690 is 30 pixels above row 7 at column 11.
	mapSleepingPlant = (Plant*)calloc(1, sizeof(Plant));
	mapSleepingPlant->mIsAsleep = true;
	mapSleepingPlant->mPlantCol = 11;
	mapSleepingPlant->mRow = 7;
	CHECK(PlantingRow(b, map, 720, 450, SEED_PEASHOOTER) == 6);
	CHECK(PlantingRow(b, map, 720, 450, SEED_INSTANT_COFFEE) == 7);
	CHECK(PlantingRow(b, map, 720, 485, SEED_SPIKEWEED) == 6);
	free(mapSleepingPlant);
	mapSleepingPlant = nullptr;
	r.ebp = (int)b;
	r.edx = 11;
	frame[6] = 7;
	fire(0x41096C);
	CHECK(r.eip == 0x410971);
	r.edx = 12;
	fire(0x41096C);
	CHECK(r.eip == 0x4109D4);
	r.ebx = 11;
	r.esi = 7;
	fire(0x40FE16);
	CHECK(r.eip == 0x40FE25);
	r.ebp = 11;
	r.edi = 7;
	frame[11] = (int)b;
	fire(0x40E034);
	CHECK(r.eip == 0x40E043);
	r.edi++;
	fire(0x40E034);
	CHECK(r.eip == 0x40E511);
	r.edi = 7;
	r.esi = (int)b;
	fire(0x40E1F4);
	CHECK(r.eip == 0x40E1FB && *(GridSquareType*)((uintptr_t)b + (unsigned)r.ecx * 4) == GRIDSQUARE_POOL);
	r.ecx = (int)b->mChallenge;
	frame[1] = SEED_PEASHOOTER;
	fire(0x425550);
	CHECK(r.eip && r.eax == PLANTING_NOT_HERE);
	CHECK(map.SetTile(11, 7, { 8, GRIDSQUARE_GRASS, true }));
	fire(0x425550);
	CHECK(!r.eip);
	// Exercise the render hooks as a pair. The actor can straddle x=760 even
	// when the camera is one pixel short of the rightmost position.
	auto canvas = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	const Sexy::Rect originalClip(6, 10, 790, 590);
	canvas->mClipRect = originalClip;
	canvas->mTransX = 4;
	canvas->mTransY = 7;
	int renderFrame[] = { 0, 0, (int)b, (int)canvas };
	RenderItem drawItem = {};
	Register draw = {};
	draw.ebp = (int)renderFrame;
	draw.ebx = (int)&drawItem.mGameObject;
	for (int x : { 0, 1, 120, 239, 240 })
		for (int y : { 0, 1, 160, 319, 320 })
		{
			map.SetCamera(x, y);
			registered.at(0x4172CC)(draw);
			CHECK(graphicsStack.empty() && canvas->mClipRect == originalClip);
			for (auto type : { RENDER_ITEM_ZOMBIE, RENDER_ITEM_ZOMBIE_SHADOW, RENDER_ITEM_ZOMBIE_BUNGEE_TARGET,
				RENDER_ITEM_PLANT, RENDER_ITEM_PLANT_OVERLAY, RENDER_ITEM_PLANT_MAGNET_ITEMS,
				RENDER_ITEM_MOWER, RENDER_ITEM_PROJECTILE, RENDER_ITEM_PROJECTILE_SHADOW, RENDER_ITEM_GRID_ITEM,
				RENDER_ITEM_GRID_ITEM_OVERLAY, RENDER_ITEM_CURSOR_PREVIEW, RENDER_ITEM_PARTICLE, RENDER_ITEM_REANIMATION,
				RENDER_ITEM_ICE, RENDER_ITEM_BOSS_PART, RENDER_ITEM_COIN, RENDER_ITEM_FOG })
			{
				drawItem.mRenderObjectType = type;
				registered.at(0x416FA0)(draw);
				CHECK(canvas->mClipRect == originalClip);
				CHECK(canvas->mTransX == 4 - x && canvas->mTransY == 7 - y);
				registered.at(0x41732E)(draw);
				CHECK(graphicsStack.empty() && canvas->mTransX == 4 && canvas->mTransY == 7);
			}
			for (auto type : { RENDER_ITEM_TOP_UI, RENDER_ITEM_BOTTOM_UI, RENDER_ITEM_COIN_BANK, RENDER_ITEM_SCREEN_FADE,
				RENDER_ITEM_BACKDROP, RENDER_ITEM_DOOR_MASK, RENDER_ITEM_STORM })
			{
				drawItem.mRenderObjectType = type;
				registered.at(0x416FA0)(draw);
				CHECK(canvas->mClipRect == originalClip && canvas->mTransX == 4 && canvas->mTransY == 7);
				registered.at(0x41732E)(draw);
				CHECK(graphicsStack.empty());
			}
		}
	CHECK(game.terrainDraws == 25);
	free(canvas);
	puts("PASS: all 25 render types at 25 camera positions, terrain clip and graphics state restoration");
	// The HUD paths branch before this hook, the field uses world coordinates.
	r.ebp = (int)b;
	frame[11] = 720;
	frame[12] = 530;
	fire(0x411893);
	CHECK(!r.eip && frame[11] == 960 && frame[12] == 850 && r.edi == 850);
	fire(0x41190E);
	CHECK(!r.eip);
	// The visible part of a sun can extend above and left of the lawn.
	frame[11] = 35;
	frame[12] = 65;
	fire(0x411893);
	CHECK(!r.eip && frame[11] == 275 && r.edi == 385);
	auto sun = (Coin*)calloc(1, sizeof(Coin));
	sun->mBoard = b;
	// Only level-ending rewards are repositioned. Verify visibility at both zoom extremes.
	b->mLevelAwardSpawned = true;
	sun->mCoinMotion = COIN_MOTION_COIN;
	sun->mWidth = sun->mHeight = 60;
	for (auto type : { COIN_TROPHY, COIN_AWARD_MONEY_BAG })
		for (float zoom : { 0.5f, 1.0f, 4.0f })
		{
			map.SetZoom(zoom, 400, 300);
			map.SetCamera(map.MaxX(), map.MaxY());
			sun->mType = type;
			sun->mPosX = 5;
			sun->mPosY = 80;
			sun->mGroundY = 115;
			gGame.mStarted = false;
			MiniGameManager::PlaceLevelAward(sun);
			float x = sun->mPosX + 30, y = (float)sun->mGroundY + 30;
			map.BoardToScreen(x, y);
			CHECK(map.InView((int)x, (int)y) && sun->mGroundY - sun->mPosY == 35);
			gGame.mStarted = true;
			sun->mPosX += 7;
			float visible = sun->mPosX;
			MiniGameManager::PlaceLevelAward(sun);
			CHECK(sun->mPosX == visible);
			sun->mPosX = -200;
			MiniGameManager::PlaceLevelAward(sun);
			CHECK(sun->mPosX == visible - 7);
		}
	b->mLevelAwardSpawned = false;
	map.SetZoom(1, 400, 300);
	map.SetCamera(240, 320);
	frame[10] = (int)sun;
	RenderItem item = {};
	item.mRenderObjectType = RENDER_ITEM_COIN;
	item.mCoin = sun;
	const Sexy::Rect parentClip(8, 12, 780, 570);
	for (auto type : { COIN_SMALLSUN, COIN_SUN, COIN_LARGESUN, COIN_GOLD, COIN_SILVER, COIN_DIAMOND })
	{
		sun->mType = type;
		sun->mPosX = 275.5f;
		sun->mPosY = 385.25f;
		sun->mIsBeingCollected = false;
		sun->mCollectionDistance = 0;
		Sexy::GraphicsState g = {};
		g.mClipRect = parentClip;
		g.mTransX = 4;
		g.mTransY = 7;
		auto state = g;
		PrepareMapItem(&state, map, item);
		CHECK(state.mClipRect == parentClip && state.mTransX == -236 && state.mTransY == -313);
		r.ebp = (int)sun;
		fire(0x43208E);
		CHECK(sun->mPosX == 35.5f && sun->mPosY == 65.25f);
		sun->mIsBeingCollected = true;
		fire(0x43208E);
		CHECK(sun->mPosX == 35.5f && sun->mPosY == 65.25f);
		state = g;
		PrepareMapItem(&state, map, item);
		if (type == COIN_GOLD || type == COIN_SILVER)
			CHECK(state.mTransX == 4 && state.mTransY == 7);
		else
			CHECK(state.mTransX == -236 && state.mTransY == -313);
		sun->mCollectionDistance = 60;
		map.SetCamera(120, 40);
		state = g;
		PrepareMapItem(&state, map, item);
		CHECK(state.mClipRect == parentClip && state.mTransX == 4 && state.mTransY == 7);
		map.SetCamera(240, 320);
	}
	// A mod icon changes from world to screen space at pickup, retaining its center.
	map.SetZoom(1.5f, 300, 200);
	sun->mType = (CoinType)(COIN_PRESENT_SURVIVAL_MODE + 1);
	sun->mWidth = 60;
	sun->mHeight = 40;
	sun->mPosX = 500;
	sun->mPosY = 600;
	sun->mIsBeingCollected = false;
	float cx = 530, cy = 620;
	map.BoardToScreen(cx, cy);
	r.ebp = (int)sun;
	fire(0x43208E);
	CHECK(sun->mPosX == cx - 30 && sun->mPosY == cy - 20);
	sun->mIsBeingCollected = true;
	map.SetZoom(1, 300, 200);
	map.SetCamera(240, 320);
	fire(0x43208E);
	Sexy::GraphicsState hud = {};
	CHECK(!PrepareMapItem(&hud, map, item) && !hud.mTransX && !hud.mTransY);
	CHECK(sun->mPosX == cx - 30 && sun->mPosY == cy - 20);
	r.ebp = (int)b;
	sun->mType = COIN_USABLE_SEED_PACKET;
	CHECK(!registered.count(0x4118C0));
	fire(0x41190E);
	CHECK(r.eip == 0x411BEF);
	Sexy::GraphicsState field = {};
	field.mClipRect = parentClip;
	PrepareMapItem(&field, map, item);
	CHECK(field.mClipRect == parentClip && field.mTransX == -240 && field.mTransY == -320);
	// Collected level awards use their stored origin, gifts use their current position.
	r.esi = (int)sun;
	sun->mType = COIN_TROPHY;
	sun->mCollectX = 500;
	sun->mCollectY = 600;
	fire(0x430F34);
	CHECK(sun->mCollectX == 260 && sun->mCollectY == 280);
	sun->mDisappearCounter = 1;
	fire(0x430F34);
	CHECK(sun->mCollectX == 260 && sun->mCollectY == 280);
	field = {};
	field.mClipRect = parentClip;
	PrepareMapItem(&field, map, item);
	CHECK(field.mClipRect == parentClip && !field.mTransX && !field.mTransY);
	sun->mType = COIN_PRESENT_MINIGAMES;
	sun->mCollectionDistance = 0;
	sun->mPosX = 500;
	sun->mPosY = 600;
	fire(0x430F01);
	sun->mCollectionDistance = 10;
	fire(0x430F01);
	CHECK(sun->mPosX == 260 && sun->mPosY == 280);
	PrepareMapItem(&field, map, item);
	CHECK(field.mClipRect == parentClip && !field.mTransX && !field.mTransY);
	sun->mType = COIN_AWARD_PRESENT;
	PrepareMapItem(&field, map, item);
	CHECK(field.mTransX == -240 && field.mTransY == -320);
	r.esi = (int)b;
	frame[0] = 649;
	frame[1] = 60;
	fire(0x413BEA);
	CHECK(frame[0] == 889 && frame[1] == 380);
	r.ebp = (int)sun;
	sun->mType = COIN_SUN;
	sun->mPosX = (float)frame[0];
	sun->mWidth = 60;
	r.eax = 249;
	fire(0x43071E);
	CHECK(r.eip == 0x430723 && r.eax == 869);
	sun->mType = COIN_GOLD;
	r.eax = 720;
	fire(0x4307EC);
	CHECK(r.eip == 0x43080A && sun->mGroundY == 720);
	r.eax = 999;
	fire(0x4307EC);
	CHECK(sun->mGroundY == 841);
	map.SetCamera(0, 0);
	frame[0] = 100;
	frame[1] = 60;
	fire(0x413BEA);
	CHECK(frame[0] == 100 && frame[1] == 60);
	r.eax = 720;
	fire(0x4307EC);
	CHECK(sun->mGroundY == 720);
	free(sun);
	frame[10] = 0;
	puts("PASS: sun, silver, gold, diamond, HUD flight, sky spawn and lower-row drops");

	item = {};
	map.SetCamera(240, 320);
	auto animation = (Reanimation*)calloc(1, sizeof(Reanimation));
	item.mRenderObjectType = RENDER_ITEM_REANIMATION;
	item.mReanimation = animation;
	for (auto type : { REANIM_READYSETPLANT, REANIM_FINAL_WAVE, REANIM_ZOMBIES_WON })
	{
		animation->mReanimationType = type;
		field = {};
		field.mClipRect = parentClip;
		PrepareMapItem(&field, map, item);
		CHECK(field.mClipRect == parentClip && !field.mTransX && !field.mTransY);
	}
	free(animation);
	auto preview = (CursorPreview*)calloc(1, sizeof(CursorPreview));
	preview->mBoard = b;
	r.edi = (int)preview;
	r.esi = 11;
	r.edx = 7;
	fire(0x438E0E);
	CHECK(r.eip == 0x438E26);
	r.edx = 8;
	fire(0x438E0E);
	CHECK(r.eip == 0x438EA0);
	free(preview);
	for (auto [site, next] : std::map<int, int>{ {0x40ECC9,0x40ECDD}, {0x40EDB6,0x40EDCA}, {0x40EE81,0x40EE8D} })
	{
		r.edi = (int)b;
		r.ebx = 11;
		r.eax = 7;
		fire(site);
		CHECK(r.eip == next && r.esi == 7);
		r.ebx++;
		fire(site);
		CHECK(r.eip == 0x40EEF0);
	}
	puts("PASS: HUD animations, preview and highlights in column 12 row 8");
	r.esi = (int)b;
	r.edi = 11;
	r.ebp = 7;
	fire(0x411636);
	CHECK(r.eip == 0x411648);
	frame[1] = ZOMBIE_NORMAL;
	for (int y = 0; y < 6; ++y) b->mWaveRowGotLawnMowered[y] = -100;
	for (int i = 0; i < 8; i++)
	{
		map.mPicks.assign(8, {});
		mapRoll = (i + 0.5f) / 8;
		r.eax = (int)b;
		fire(0x40DC50);
		CHECK(r.eax == i);
	}
	mapRake = (GridItem*)calloc(1, sizeof(GridItem));
	mapRake->mGridY = 6;
	mapRake->mGridItemState = GRIDITEM_STATE_RAKE_ATTRACTING;
	r.eax = (int)b;
	fire(0x40DC50);
	CHECK(r.eax == 6 && mapRake->mGridItemState == GRIDITEM_STATE_RAKE_WAITING);
	free(mapRake);
	mapRake = nullptr;
	CHECK(map.mPicks[6].mLastPicked == 0 && map.mPicks[6].mSecondLastPicked == 2);
	map.mMowered[7] = b->mCurrentWave;
	mapRoll = 0.95f;
	r.eax = (int)b;
	fire(0x40DC50);
	CHECK(r.eax != 7);
	frame[2] = 8;
	r.eax = (int)b;
	fire(0x40DDC0);
	CHECK(r.eip && !r.eax);
	frame[2] = 7;
	r.eax = (int)b;
	fire(0x40DDC0);
	CHECK(!r.eip);
	r.edx = (int)b;
	r.ecx = -1;
	fire(0x5281DB);
	CHECK(r.eip == 0x52822D);
	for (int row : { 1, 7 })
	{
		r.edx = (int)b;
		r.ecx = row;
		r.eax = 895;
		fire(0x52A890);
		r.esi = (int)b;
		frame[1] = 11;
		r.eax = row;
		fire(0x40DFC0);
		CHECK(r.eax == 1);
	}
	DataArrayHooks::RenderQueue queue;
	auto& iceItems = queue.mItems;
	queue.AddIce(*b, &map);
	CHECK(iceItems.size() == 2);
	CHECK(iceItems[0].mBoardGridY == 1 && iceItems[1].mBoardGridY == 7);
	CHECK(iceItems[1].mZPos == 270002 && iceItems[1].mRenderObjectType == RENDER_ITEM_ICE);
	iceItems.resize(MAX_RENDER_ITEMS);
	queue.AddIce(*b, &map);
	CHECK(iceItems.size() == MAX_RENDER_ITEMS + 2 && iceItems.back().mBoardGridY == 7);
	b->mIceTimer[1] = 0;
	for (int x : { 940, 939 })
	{
		map.IceMinX(7) = x;
		r.eax = (int)b;
		fire(0x40DD90);
		CHECK(r.eax == (x < 940));
	}
	// The draw stubs use these two addresses as distinct image handles.
	alignas(Sexy::Image) unsigned char ice[sizeof(Sexy::Image)]{}, cap[sizeof(Sexy::Image)]{};
	auto* iceImage = reinterpret_cast<Sexy::Image*>(ice);
	auto* capImage = reinterpret_cast<Sexy::Image*>(cap);
	auto graphics = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	map.IceTimer(7) = 5;
	graphics->mClipRect = Sexy::Rect(0, 0, 800, 600);
	graphics->mTransX = -240;
	iceStart = iceEnd = 0;
	DrawMapIce(map, 7, graphics, iceImage, capImage);
	CHECK(iceStart == 952 && iceEnd == 1040);
	CHECK(graphics->mColorizeImages && graphics->mColor.mAlpha == 127);
	// A narrow map viewport must not cut the ice strip short of the screen edge.
	int savedWidth = map.mViewWidth;
	map.mViewWidth = 480;
	graphics->mTransX = -200.5f;
	iceStart = iceEnd = 0;
	DrawMapIce(map, 7, graphics, iceImage, capImage);
	CHECK(iceStart == 952 && iceEnd == 1001);
	map.mViewWidth = savedWidth;
	graphics->mScaleX = graphics->mScaleY = 800.0f / 1200;
	graphics->mTransX = -40;
	iceStart = iceEnd = 0;
	DrawMapIce(map, 7, graphics, iceImage, capImage);
	CHECK(iceStart == 952 && iceEnd == 1040);
	free(graphics);
	puts("PASS: extended ice rendering, fade, dynamic render queue and bobsled eligibility");
	// Follow 1051's per-row register layout through the 6/7 boundary and the loop exit.
	r.ebx = (int)b;
	for (int row = 1; row <= 8; ++row)
	{
		frame[4] = row;
		r.eax = 200003 + row * 10000;
		fire(0x414254);
		if (row == 8)
		{
			CHECK(r.eip == 0x414266);
			break;
		}
		CHECK(r.eip == 0x414121 && frame[5] == r.eax && r.ebp == (int)&map.IceTimer(row));
		CHECK(r.ebp - 0x18 == (int)&map.IceMinX(row) && r.ebp + 0x18 == (int)&map.IceParticle(row));
	}
	map.IceTimer(7) = 1;
	map.IceParticle(7) = (ParticleSystemID)233;
	frame[7] = 200;
	fire(0x414194);
	CHECK(r.ecx == 1 && r.eip == 0x414199 && map.HasIceParticles());
	r.esi = 1;
	--*(int*)r.ebp;
	fire(0x414171);
	CHECK(r.eip == 0x41417E && !map.IceTimer(7) && map.IceMinX(7) == map.RightEdge());
	map.IceParticle(7) = PARTICLESYSTEMID_NULL;
	r.esi = 0;
	fire(0x414171);
	CHECK(r.eip == 0x414246 && !map.HasIceParticles());
	puts("PASS: native ice loop across rows 6/7, particle slot layout, slope column and melt branches");
	auto shot = (Projectile*)calloc(1, sizeof(Projectile));
	auto mower = (LawnMower*)calloc(1, sizeof(LawnMower));
	auto z = (Zombie*)calloc(1, sizeof(Zombie));
	auto coin = (Coin*)calloc(1, sizeof(Coin));
	coin->mBoard = shot->mBoard = mower->mBoard = z->mBoard = b;
	r.ebp = (int)coin;
	fire(0x430B52);
	CHECK(r.eax == 1040 && r.eip == 0x430B57);
	free(coin);
	r.edi = (int)z;
	for (auto [site, offset] : std::map<int, int>{
		{0x5225A4,-20}, {0x522CE0,70}, {0x522DF4,0}, {0x522E96,25}, {0x523D3D,45} })
	{
		z->mFromWave = Zombie::ZOMBIE_WAVE_UI;
		r.eax = 5;
		fire(site);
		CHECK(!r.eip && r.eax == 5);
		z->mFromWave = 0;
		fire(site);
		CHECK(r.eax == 1045 + offset);
	}
	z->mZombieType = ZOMBIE_FLAG;
	fire(0x523E4E);
	CHECK(z->mPosX == 1040);
	fire(0x52310D);
	CHECK(z->mPosX == 1120);
	for (int y : { 39, 40, 601, 920, 921 })
	{
		r.ebp = (int)shot;
		shot->mPosY = (float)y;
		fire(0x46CF74);
		CHECK(r.eip == (y < 40 || y > 920 ? 0x46D047 : 0x46CF9C));
	}
	for (int cam : { 0, 240 })
	{
		map.SetCamera(cam, 320);
		for (int pos : { 801, 851, 1040, 1041, 1090, 1091 })
		{
			shot->mPosX = mower->mPosX = z->mPosX = (float)pos;
			r.ebp = (int)shot;
			fire(0x46CE9D);
			CHECK(r.eip == (pos > 1040 ? 0x46D047 : 0x46CEB1));
			r.ebp = (int)mower;
			fire(0x458A34);
			CHECK(r.eip == (pos > 1040 ? 0x458A44 : 0x458A4B));
			r.esi = (int)z;
			fire(0x52B290);
			CHECK(r.eip == (pos > 1090 ? 0x52B2A0 : 0x52B2A9));
			z->mX = pos;
			fire(0x52AD86);
			CHECK(z->mPosX == pos + 10 && r.eip == (pos > 1090 ? 0x52AD9B : 0x52ADA6));
			frame[10] = pos;
			r.ebx = (int)z;
			fire(0x46208E);
			CHECK(r.eip == (pos > 1040 ? 0x46218F : 0x46209C));
			frame[2] = pos;
			fire(0x531BEC);
			CHECK(r.eip == (pos > 1040 ? 0x531AB6 : 0x531BFA));
		}
	}
	const auto savedPick = map.mPicks[6];
	map.IceTimer(7) = 30;
	map.IceMinX(7) = 865;
	bytes.clear();
	SaveGameContext save = {};
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && !bytes.empty());
	start();
	CHECK(gGame.mMap.GetCameraX() == 0 && !gGame.mMap.Tile(11, 7).mCanPlant);
	r.ebp = (int)app;
	fire(0x44F804);
	auto last = bytes.back();
	bytes.pop_back();
	auto read = Reader();
	MiniGameManager::SyncGame(&read, b);
	CHECK(read.mFailed);
	bytes.push_back(last);
	read = Reader();
	MiniGameManager::SyncGame(&read, b);
	CHECK(!read.mFailed && read.mBuffer.mReadBitPos == bytes.size() * 8);
	// Legacy MG02 had invisible, unstarted mowers outside the original six rows.
	// Row 8 already has a recorded use, so only row 7 should be restored.
	seventh.mVisible = eighth.mVisible = false;
	seventh.mPosX = eighth.mPosX = -160;
	fire(0x44F817);
	CHECK(seventh.mVisible && seventh.mPosX == -21 && !eighth.mVisible && eighth.mPosX == -160);
	CHECK(pool.mSize == 8);
	pool.mBlock = nullptr;
	pool.mFreeListHead = pool.mMaxUsedCount = pool.mSize = pool.mMaxSize = 0;
	CHECK(game.ready == 12 && map.GetCameraX() == 240 && map.GetCameraY() == 320);
	CHECK(map.mPicks[6].mSecondLastPicked == savedPick.mSecondLastPicked &&
		map.mPicks[6].mLastPicked == savedPick.mLastPicked);
	CHECK(map.Tile(11, 7).mType == 8 && map.Tile(11, 7).mCanPlant && map.IceTimer(7) == 30);
	r.edi = (int)app;
	fire(0x44F380);
	r.ebp = (int)&scene;
	fire(0x43BE70);
	CHECK(!r.eip);
	r.ebp = (int)shot;
	fire(0x46CE9D);
	CHECK(!r.eip);
	free(shot);
	free(mower);
	free(z);
	puts("PASS: 12x8 terrain, 96 cells, camera, planting, lanes, projectile/zombie/mower edges and MG02 resume");
}
