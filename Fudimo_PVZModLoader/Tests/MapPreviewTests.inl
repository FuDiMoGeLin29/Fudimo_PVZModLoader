// Exercise the actual render/tooltip callbacks with a displaced camera and a delayed intro.
static void TestMapPreview(Board* b, MiniGameMap& map)
{
	auto sceneBefore = b->mApp->mGameScene;
	int cameraX = map.GetCameraX(), cameraY = map.GetCameraY();
	map.SetCamera(117, 63);
	CutScene scene = {};
	scene.mBoard = b;
	scene.mCrazyDaveTime = 700;
	b->mCutScene = &scene;
	b->mApp->mGameScene = SCENE_LEVEL_INTRO;
	auto canvas = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	canvas->mScaleX = canvas->mScaleY = 1;
	canvas->mClipRect = Sexy::Rect(0, 0, 800, 600);
	int frame[] = { 0, 0, (int)b, (int)canvas };
	RenderItem item = {};
	item.mRenderObjectType = RENDER_ITEM_ZOMBIE;
	Register draw = {};
	draw.ebp = (int)frame;
	draw.ebx = (int)&item.mGameObject;
	auto fire = [&](int site) { registered.at(site)(draw); };
	auto nearValue = [](float a, float b) { return std::abs(a - b) < 0.001f; };
	const float fit = 800.0f / (1280 + 240);
	auto tick = [&](int t, int x, float zoom) {
		scene.mCutsceneTime = t + scene.mCrazyDaveTime;
		canvas->mTransX = (float)(b->mX = x);
		item.mRenderObjectType = RENDER_ITEM_BACKDROP;
		fire(0x416FA0);
		CHECK(nearValue(canvas->mScaleX, zoom));
		fire(0x4172CC);
		fire(0x41732E);
		item.mRenderObjectType = RENDER_ITEM_ZOMBIE;
		CHECK(!gMapGraphics && graphicsStack.empty());
		fire(0x416FA0);
		CHECK(nearValue(canvas->mScaleX, zoom) && nearValue(canvas->mScaleY, zoom));
		if (zoom == 1)
			CHECK(canvas->mTransX == x - 117 && canvas->mTransY == -63);
		if (zoom == fit)
		{
			CHECK(nearValue((map.mViewX + canvas->mTransX) * zoom, 0));
			CHECK(nearValue((map.mViewX + 1520 + canvas->mTransX) * zoom, 800));
			CHECK(nearValue((map.mViewY + 442 + canvas->mTransY) * zoom, 300));
		}
		fire(0x41732E);
		CHECK(!gMapGraphics && graphicsStack.empty());
		CHECK(canvas->mScaleX == 1 && canvas->mScaleY == 1 && canvas->mTransX == x && canvas->mTransY == 0);
		CHECK(map.GetCameraX() == 117 && map.GetCameraY() == 63);
	};
	tick(1500, 220, 1);
	tick(2500, -80, (1 + fit) / 2);
	tick(3500, -380, fit);

	using Entry = DataArray<Zombie>::DataArrayItem;
	auto& pool = b->mZombies;
	CHECK(!pool.mBlock && !pool.mMaxUsedCount);
	pool.mBlock = (Entry*)calloc(13, sizeof(Entry));
	pool.mMaxUsedCount = pool.mSize = pool.mMaxSize = 13;
	for (int i = 0; i < 13; ++i)
	{
		pool.mBlock[i].mID = 0x10000 + i;
		auto& z = pool.mBlock[i].mItem;
		z.mFromWave = i == 10 ? 0 : i == 11 ? Zombie::ZOMBIE_WAVE_UI : Zombie::ZOMBIE_WAVE_CUTSCENE;
		z.mDead = i == 12;
		z.mRenderOrder = i;
		z.mRow = i % 5;
	}
	scene.mPlacedZombies = scene.mSeedChoosing = true;
	tick(4480, 0, fit); // skip before the native widget catches up
	tick(4500, -380, fit);
	CHECK(pool.mBlock[0].mItem.mY == map.mViewY);
	CHECK(pool.mBlock[9].mItem.mY == map.mViewY + map.GetHeight() - 120);
	for (int i = 0; i < 13; ++i)
	{
		auto& z = pool.mBlock[i].mItem;
		CHECK(z.mRow == i % 5 && z.mX == (int)z.mPosX && z.mY == (int)z.mPosY);
		if (i < 10)
		{
			CHECK(z.mX >= 1320 && z.mX + 130 <= 1560);
			if (i) CHECK(z.mY > pool.mBlock[i - 1].mItem.mY);
		}
		else CHECK(z.mX == 0 && z.mY == 0);
	}

	b->mToolTip = (ToolTipWidget*)calloc(1, sizeof(ToolTipWidget));
	Register input = {};
	input.ebp = (int)b;
	for (int i = 0; i < 10; ++i)
	{
		auto& z = pool.mBlock[i].mItem;
		b->mToolTip->mX = z.mX + 70;
		b->mToolTip->mY = z.mY + 60;
		registered.at(0x40F15F)(input);
		CHECK(b->mToolTip->mX + b->mX > 670 && b->mToolTip->mX + b->mX < 800);
		int args[] = { 0, (int)b, b->mToolTip->mX, b->mToolTip->mY };
		input.esp = (int)args;
		registered.at(0x40E780)(input);
		CHECK(abs(args[2] - z.mX - 70) <= 1 && abs(args[3] - z.mY - 60) <= 1);
	}
	free(b->mToolTip);
	b->mToolTip = nullptr;

	item.mRenderObjectType = RENDER_ITEM_TOP_UI;
	fire(0x416FA0);
	CHECK(!gMapGraphics && canvas->mScaleX == 1);
	fire(0x41732E);
	item.mRenderObjectType = RENDER_ITEM_ZOMBIE;
	fire(0x416FA0);
	CHECK(gMapGraphics == canvas);
	Register blit = {};
	blit.esi = (int)canvas;
	float matrix[] = { 1, 0.5f, 1400, -0.5f, 1, 800, 0, 0, 1 };
	for (int arg : { 1, 2 })
	{
		int args[] = { 0, (int)canvas, 0 };
		blit.esp = (int)args;
		args[arg] = (int)matrix;
		registered.at(arg == 1 ? 0x512650 : 0x446300)(blit);
		auto copy = (float*)args[arg];
		CHECK(copy != matrix && matrix[2] == 1400);
		for (int i = 0; i < 9; ++i) CHECK(nearValue(copy[i], matrix[i] * (i < 6 ? fit : 1)));
	}
	for (int addr : { 0x586D8D, 0x58755F, 0x5875F3, 0x5874EE, 0x586E6F })
	{
		int args[16] = {};
		blit.esp = (int)args;
		auto rect = (Sexy::Rect*)(args + (addr == 0x586E6F ? 12 : addr == 0x58755F ? 6 : addr == 0x5875F3 ? 4 : 2));
		*rect = Sexy::Rect(1280, 0, 240, 1140);
		registered.at(addr)(blit);
		CHECK(rect->mX + rect->mWidth == 800 && rect->mHeight == 600);
	}
	fire(0x41732E);
	// A second seed selection may happen on the same board. One zombie must be
	// centered without dividing by zero. A very tall street stays on screen.
	scene.mPlacedZombies = false;
	LayoutStreetZombies(b, map);
	scene.mPlacedZombies = true;
	pool.mMaxUsedCount = 1;
	LayoutStreetZombies(b, map);
	CHECK(pool.mBlock[0].mItem.mY == map.mViewY + 442 - 60);
	pool.mMaxUsedCount = 13;
	LawnMapDefinition def;
	def.mRows = 5;
	def.mColumns = 9;
	MiniGameMap normal, tall;
	CHECK(normal.Build(def, BACKGROUND_1_DAY));
	CHECK(!MapViewTransform::IsIntro(b, normal) && MapViewTransform(b, normal).mScale == 1);
	LayoutStreetZombies(b, normal);
	def.mRows = 32;
	CHECK(tall.Build(def, BACKGROUND_1_DAY));
	LayoutStreetZombies(b, tall);
	MapViewTransform high(b, tall);
	for (int i = 0; i < 10; ++i)
	{
		auto& z = pool.mBlock[i].mItem;
		float y = (z.mY + high.mOffsetY) * high.mScale;
		CHECK(y >= 39 && y + 120 * high.mScale <= 561 && z.mX >= 760);
	}

	// Sample each 10 ms intro step, including the one-second hold.
	scene.mSeedChoosing = false;
	float previous = 1;
	for (int t = 1500; t <= 6000; t += 10)
	{
		scene.mCutsceneTime = t + scene.mCrazyDaveTime;
		float scale = MapViewTransform(b, map).mScale;
		CHECK(scale > 0 && scale <= 1);
		if (t <= 3500) CHECK(scale <= previous);
		else if (t <= 4500) CHECK(nearValue(scale, fit));
		else CHECK(scale >= previous);
		previous = scale;
	}
	tick(5250, -190, (1 + fit) / 2);
	tick(6000, 0, 1);
	b->mApp->mGameScene = SCENE_PLAYING;
	tick(4500, 0, 1);
	CHECK(!gGame.mStreetReady);
	free(pool.mBlock);
	pool.mBlock = nullptr;
	pool.mMaxUsedCount = pool.mSize = pool.mMaxSize = 0;
	b->mApp->mGameScene = sceneBefore;
	b->mCutScene = nullptr;
	map.SetCamera(cameraX, cameraY);
	free(canvas);
	puts("PASS: 16x8 preview, street placement, skip, HUD, matrix and rect scaling, mouse and camera restoration");
}
