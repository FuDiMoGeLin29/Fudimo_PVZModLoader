#include "ModManager/FudimoIModInformation.h"

// 1051 builds the cached image in a copy of Graphics. Test its actual geometry
// through the map callbacks, including the offset from the cache edge to the sprite.
static void TestCachedMapSprites(Board* b, MiniGameMap& map)
{
	auto g = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	auto local = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	g->mScaleX = g->mScaleY = 1;
	RenderItem item = {};
	int frame[] = { 0, 0, (int)b, (int)g };
	int args[16] = {};
	Register r = {};
	r.ebp = (int)frame;
	r.ebx = (int)&item.mGameObject;
	r.esp = (int)args;
	auto fire = [&](int site) { r.eip = 0; registered.at(site)(r); };
	auto nearValue = [](float a, float b) { return std::abs(a - b) < 0.001f; };
	auto blit = [&](float x, float y, float w, float h) {
		float matrix[] = { local->mScaleX, 0, local->mTransX + x + w * local->mScaleX / 2,
			0, local->mScaleY, local->mTransY + y + h * local->mScaleY / 2, 0, 0, 1 };
		args[1] = (int)matrix;
		r.esi = (int)local;
		fire(0x512650);
		auto result = (float*)args[1];
		float zoom = map.GetZoom();
		CHECK(nearValue(result[0], zoom) && nearValue(result[4], zoom));
		CHECK(nearValue(result[2] - w * result[0] / 2, (local->mTransX + x) * zoom));
		CHECK(nearValue(result[5] - h * result[4] / 2, (local->mTransY + y) * zoom));
	};
	for (float zoom : { 0.5625f, 0.6f, 0.9f, 1.0f, 1.3f, 1.9f, 2.0f })
	{
		map.SetZoom(zoom, 400, 330);
		for (int row = 0; row < map.GetRows(); ++row)
		{
			map.SetCamera(0, row * 100 - 150);
			item.mRenderObjectType = RENDER_ITEM_MOWER;
			fire(0x416FA0);
			static_cast<Sexy::GraphicsState&>(*local) = *g;
			local->mTransX += -21 + 6;
			local->mTransY += map.mViewY + map.GetRowY(0, row);
			r.edi = (int)local;
			fire(0x458CB7);
			CHECK(local->mScaleX == 1 && local->mScaleY == 1 && g->mScaleX == zoom);
			blit(-20, 19, 90, 100);

			// SetClipRect has already applied the translation, but not yet intersected with the screen.
			auto clip = (Sexy::Rect*)(args + 2);
			*clip = Sexy::Rect(-20, 175, 150, 132);
			args[15] = 0;
			fire(0x5877C6);
			CHECK(*clip == Sexy::Rect(-20, 175, 150, 132));
			args[15] = 0x458C40;
			fire(0x5877C6);
			CHECK(clip->mX == std::round(-20 * zoom) && clip->mY == std::round(175 * zoom));
			CHECK(clip->mX + clip->mWidth == std::round(130 * zoom));
			CHECK(clip->mY + clip->mHeight == std::round(307 * zoom));
			fire(0x41732E);

			for (int col = 0; col < map.GetColumns(); ++col)
			{
				MiniGameCell cell;
				CHECK(map.GetCell(col, row, cell));
				map.SetCamera(cell.mX - 180, cell.mY - 125);
				item.mRenderObjectType = RENDER_ITEM_CURSOR_PREVIEW;
				fire(0x416FA0);
				static_cast<Sexy::GraphicsState&>(*local) = *g;
				local->mTransX += map.mViewX + cell.mX;
				local->mTransY += map.mViewY + cell.mY;
				r.edi = (int)local;
				fire(0x4660E8);
				args[11] = (int)local;
				fire(0x470056);
				CHECK(r.eip == (zoom == 1 ? 0 : 0x4700B2));
				CHECK(local->mScaleX == 1 && local->mScaleY == 1 && g->mScaleY == zoom);
				int sx, sy;
				map.WorldToScreen(cell.mX, cell.mY, sx, sy);
				CHECK(std::abs(local->mTransX * zoom - sx) <= 0.51f);
				CHECK(std::abs(local->mTransY * zoom - sy) <= 0.51f);
				blit(-20 * local->mScaleX, -20 * local->mScaleY, 120, 120);
				args[11] = (int)g;
				fire(0x470056);
				CHECK(r.eip == (zoom == 1 ? 0 : 0x470081));
				fire(0x41732E);
				CHECK(!gMapGraphics && graphicsStack.empty() && g->mScaleX == 1);
			}
		}
	}
	free(local);
	free(g);
	map.SetZoom(1, 400, 330);
	map.SetCamera(0, 0);
	puts("PASS: cached mower and pool clip, 896 planting previews at seven zoom levels, graphics restored");
}

// Stand-ins for the two native particle operations, independent of effect type.
static float emitterX, emitterY, emitterScale;
void TodParticleSystem::SystemMove(float x, float y) { emitterX = x; emitterY = y; }
void TodParticleSystem::OverrideScale(float scale) { emitterScale = scale; }

static void TestPacketParticles(Board* b, MiniGameMap& map)
{
	auto oldEffects = b->mApp->mEffectSystem;
	auto oldBank = b->mSeedBank;
	auto bank = (SeedBank*)calloc(1, sizeof(SeedBank));
	auto holder = (TodParticleHolder*)calloc(1, sizeof(TodParticleHolder));
	EffectSystem effects = {};
	effects.mParticleHolder = holder;
	b->mApp->mEffectSystem = &effects;
	b->mSeedBank = bank;
	DataArray<TodParticleSystem>::DataArrayItem slot = {};
	slot.mID = 0x10000;
	holder->mParticleSystems.mBlock = &slot;
	holder->mParticleSystems.mMaxSize = holder->mParticleSystems.mMaxUsedCount = 1;
	holder->mParticleSystems.mFreeListHead = holder->mParticleSystems.mSize = 1;
	slot.mItem.mParticleHolder = holder;
	slot.mItem.mEffectType = PARTICLE_SEED_PACKET_FLASH;
	auto& packet = bank->mSeedPackets[3];
	packet.mBoard = b;
	bank->mX = 17;
	bank->mY = 3;
	packet.mX = 209;
	packet.mY = 8;
	packet.mWidth = 50;
	packet.mHeight = 70;
	auto g = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	g->mScaleX = g->mScaleY = 1;
	RenderItem item = {};
	item.mRenderObjectType = RENDER_ITEM_PARTICLE;
	item.mParticleSytem = &slot.mItem;
	item.mZPos = RENDER_LAYER_UI_BOTTOM + 2;
	int frame[] = { 0, 0, (int)b, (int)g };
	Register r = {};
	r.edi = (int)&packet;
	r.ebp = (int)frame;
	r.ebx = (int)&item.mGameObject;
	auto fire = [&](int site) { registered.at(site)(r); };
	emitterScale = 0;
	fire(0x4871FC); // Full pool, no particle allocated.
	CHECK(!emitterScale);
	r.eax = (int)&slot.mItem;
	fire(0x4871FC);
	auto check = [&]() {
		fire(0x416FA0);
		CHECK(g->mScaleX == map.GetZoom() && g->mScaleY == map.GetZoom());
		CHECK(std::abs((emitterX + 25 + g->mTransX) * g->mScaleX - 251) < 0.001f);
		CHECK(std::abs((emitterY + 35 + g->mTransY) * g->mScaleY - 46) < 0.001f);
		CHECK(std::abs(emitterScale * g->mScaleX - 1) < 0.0001f);
		fire(0x41732E);
		CHECK(!gMapGraphics && graphicsStack.empty());
	};
	check();
	for (float zoom : { 0.5625f, 0.7f, 1.0f, 1.3f, 2.0f })
	{
		map.SetZoom(zoom, 400, 330);
		map.SetCamera(0, 0);
		check();
		map.SetCamera(map.MaxX(), map.MaxY());
		check();
	}
	// A new particle of the same type in the same slot must follow the map normally.
	slot.mID = 0x20000;
	emitterScale = 1;
	map.SetCamera(140, 120);
	fire(0x416FA0);
	CHECK(emitterScale == 1 && g->mScaleX == 2 && g->mScaleY == 2);
	CHECK(g->mTransX == -160 && g->mTransY == -160);
	fire(0x41732E);
	b->mApp->mEffectSystem = oldEffects;
	b->mSeedBank = oldBank;
	free(g);
	free(bank);
	free(holder);
	puts("PASS: packet particle creation, moving camera at five zoom levels, full pool and slot reuse");
}

// Exercise WidgetManager::MouseWheel, planting, pickup, rendering and resume on the same map.
static void TestMapZoom(Board* b, MiniGameMap& map)
{
	auto previous = b->mApp->mGameScene;
	auto ui = (Sexy::WidgetManager*)calloc(1, sizeof(Sexy::WidgetManager));
	ui->mFocusWidget = b;
	ui->mMouseIn = ui->mHasFocus = true;
	ui->mLastMouseX = 400;
	ui->mLastMouseY = 330;
	int args[16] = {};
	Register r = {};
	r.esp = (int)args;
	auto fire = [&](int site) { r.eip = 0; registered.at(site)(r); };
	auto wheel = [&](int delta) {
		args[1] = delta;
		r.eax = (int)ui;
		fire(0x5395F9);
		return r.eip == 101;
	};
	b->mApp->mGameScene = SCENE_PLAYING;
	CHECK(!wheel(1));
	gGame.mStarted = true;
	b->mPaused = true;
	CHECK(!wheel(1));
	b->mPaused = false;
	ui->mFocusWidget = nullptr;
	CHECK(!wheel(1));
	ui->mFocusWidget = b;
	ui->mLastMouseY = 50;
	CHECK(!wheel(1));
	ui->mLastMouseY = 330;
	b->mApp->mGameScene = SCENE_LEVEL_INTRO;
	CHECK(!wheel(1));
	b->mApp->mGameScene = SCENE_PLAYING;
	TestCachedMapSprites(b, map);
	CHECK(!wheel(0) && map.GetZoom() == 1);
	FudimoIModInformation info;
	IMiniGameMap* api = info.getBoardMap(b);
	CHECK(api == &map && !info.getBoardMap(nullptr) && !info.getBoardMap((Board*)ui));
	auto view = api->GetViewRect();
	CHECK(view.mX == 40 && view.mY == 80 && view.mWidth == 720 && view.mHeight == 500);
	int wx = -17, wy = -18, px, py, sx, sy;
	CHECK(!api->ScreenToWorld(39, 100, wx, wy) && wx == -17 && wy == -18);
	CHECK(!api->ScreenToBoard(760, 100, wx, wy) && wx == -17 && wy == -18);
	api->SetZoom(0.25f, 400, 330);
	CHECK(!api->ScreenToWorld(40, 80, wx, wy));
	CHECK(api->ScreenToWorld(400, 330, wx, wy) && api->ScreenToBoard(400, 330, px, py));
	CHECK(px == wx + view.mX && py == wy + view.mY);
	api->BoardToScreen(px, py, sx, sy);
	CHECK(sx == 400 && sy == 330);
	api->SetZoom(1, 400, 330);
	map.SetCamera(140, 100);

	struct Wheel : IBoardEvent
	{
		int calls = 0;
		bool MouseWheel(Board*, int x, int y, int delta) override
		{
			CHECK(x == 400 && y == 330 && delta == 10);
			return ++calls == 1;
		}
	} listener;
	struct Old : Wheel { int GetVTableVersion() override { return 1; } } old;
	ModInformation owner{};
	auto& list = ModEventManager::gBoardEvents;
	auto count = list.size();
	CHECK(ModEventManager::Register<IBoardEvent>(list, &owner, &old));
	CHECK(ModEventManager::Register<IBoardEvent>(list, &owner, &listener));
	const auto started = BoardEvents::gStarted;
	BoardEvents::gStarted = true;
	gGame.mBoard = nullptr; // same input hook on an ordinary board without a custom map
	CHECK(wheel(10) && !old.calls && listener.calls == 1 && map.GetZoom() == 1);
	gGame.mBoard = b;
	CHECK(wheel(10) && map.GetZoom() == 2);
	CHECK(listener.calls == 2 && !old.calls);
	list.resize(count);
	BoardEvents::gStarted = started;
	CHECK(map.GetCameraX() == 320 && map.GetCameraY() == 225);
	CHECK(api->ScreenToWorld(400, 330, wx, wy) && wx == 500 && wy == 350);
	CHECK(api->ScreenToBoard(400, 330, px, py) && px == 540 && py == 430);
	api->BoardToScreen(px, py, sx, sy);
	CHECK(sx == 400 && sy == 330);
	puts("PASS: world, board and screen coordinates, centered margins, event priority and native wheel");
	CHECK(map.WorldX(400) == 500 && map.WorldY(330) == 350);
	CHECK(wheel(-10) && map.GetZoom() == 1 && map.GetCameraX() == 140 && map.GetCameraY() == 100);
	free(ui);
	map.SetZoom(1.9f, 400, 330);
	CHECK(map.InWorldView(map.WorldX(759), map.WorldY(579)));

	auto g = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	g->mScaleX = g->mScaleY = 1;
	RenderItem item = {};
	item.mRenderObjectType = RENDER_ITEM_PLANT;
	int frame[] = { 0, 0, (int)b, (int)g };
	auto coin = (Coin*)calloc(1, sizeof(Coin));
	coin->mBoard = b;
	coin->mType = COIN_SUN;
	for (float zoom : { 0.5625f, 0.7f, 1.0f, 1.3f, 2.0f })
	{
		map.SetZoom(zoom, 400, 330);
		if (zoom == 0.5625f) CHECK(!map.MaxX() && !map.MaxY());
		for (int y = 0; y < map.GetRows(); ++y)
			for (int x = 0; x < map.GetColumns(); ++x)
			{
				MiniGameCell cell;
				CHECK(map.GetCell(x, y, cell));
				int cx = cell.mX + cell.mWidth / 2, cy = (cell.mY + cell.mRightY + cell.mHeight) / 2;
				map.SetCamera(cx - map.GetVisibleWidth() / 2, cy - map.GetVisibleHeight() / 2);
				int sx, sy;
				map.WorldToScreen(cx, cy, sx, sy);
				CHECK(map.ScreenToCell(sx, sy, cell) && x == cell.mCol && y == cell.mRow);
				args[1] = sx;
				args[2] = sy;
				r.ecx = r.esi = (int)b;
				r.edx = sy;
				fire(0x41C2D0);
				CHECK(r.eax == x);
				r.eax = SEED_PEASHOOTER;
				fire(0x41C320);
				CHECK(r.eax == y);

				r.ebp = (int)frame;
				r.ebx = (int)&item.mGameObject;
				fire(0x416FA0);
				CHECK(std::abs((cx + map.mViewX + g->mTransX) * g->mScaleX - sx) <= 0.51f);
				CHECK(std::abs((cy + map.mViewY + g->mTransY) * g->mScaleY - sy) <= 0.51f);
				fire(0x41732E);
				CHECK(g->mScaleX == 1 && g->mTransX == 0 && !gMapGraphics && graphicsStack.empty());
				r.ebp = (int)b;
				args[11] = sx;
				args[12] = sy;
				fire(0x411893);
				CHECK(abs(args[11] - cx - map.mViewX) <= 1 && abs(args[12] - cy - map.mViewY) <= 1);
				fire(0x41190E);
				CHECK(!r.eip);
				coin->mPosX = (float)(cx + map.mViewX);
				coin->mPosY = (float)(cy + map.mViewY);
				r.ebp = (int)coin;
				fire(0x43208E);
				CHECK(std::abs(coin->mPosX - sx) <= 0.51f && std::abs(coin->mPosY - sy) <= 0.51f);
			}
	}
	TestPacketParticles(b, map);
	free(g);
	free(coin);
	map.SetCamera(INT_MAX, INT_MAX);
	CHECK(map.GetCameraX() == 920 && map.GetCameraY() == 634);
	bytes.clear();
	SaveGameContext save = {};
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && *(int*)bytes.data() == MG04);
	map.SetZoom(1, 400, 330);
	r.ebp = (int)b->mApp;
	fire(0x44F804);
	auto reader = Reader();
	MiniGameManager::SyncGame(&reader, b);
	CHECK(!reader.mFailed && reader.mBuffer.mReadBitPos == bytes.size() * 8);
	fire(0x44F817);
	CHECK(map.GetZoom() == 2 && map.GetCameraX() == 920 && map.GetCameraY() == 634);
	map.SetZoom(1, 400, 330);
	map.SetCamera(0, 0);
	gGame.mStarted = false;
	b->mApp->mGameScene = previous;
	puts("PASS: wheel focus, cursor anchor, 640 zoomed cells, planting, pickup, draw state and MG04 edge resume");
}
