#pragma once

// 独立的注册示例。主菜单输入 FUDIMO 可打开说明，也可以从「扩展示例」页直接进入。
// 运行时编号只保存在本次进程中，关卡存档由框架按稳定名称恢复。
namespace ObjectExamples
{
	ChallengePage gPage;
	GameScenes gGuide;
	GridSquareType gMeadow;
	GameObjectType gFirefly;
	ParticleEffect gSpark;
	PoolEffectType gWater;
	AdviceType gHint;
	const char* gHintText = nullptr;
	int gLevel = -1;

	void DrawLight(Sexy::Graphics* g, int x, int y, int phase)
	{
		int glow = 110 + (int)(70.0f * sinf(phase * 0.07f));
		g->SetColor(Sexy::Color(255, 244, 90, glow / 3));
		g->FillRect(x - 12, y - 12, 24, 24);
		g->SetColor(Sexy::Color(255, 232, 62, glow));
		g->FillRect(x - 8, y - 8, 16, 16);
		g->SetColor(Sexy::Color(255, 255, 211));
		g->FillRect(x - 3, y - 6, 6, 12);
		g->FillRect(x - 6, y - 3, 12, 6);
	}

	class Meadow : public INewGridSquare
	{
	public:
		const char* GetTypeId() override { return "FireflyMeadow"; }

		void Draw(Board*, const MiniGameCell& cell, Sexy::Graphics* g) override
		{
			g->SetColor(Sexy::Color(255, 236, 117, 60));
			g->FillRect(cell.mX + 4, cell.mY + 5, cell.mWidth - 8, cell.mHeight - 10);
			g->SetColor(Sexy::Color(255, 240, 139, 170));
			g->DrawRect(cell.mX + 4, cell.mY + 5, cell.mWidth - 9, cell.mHeight - 11);
		}
	};

	class FireflyHint : public INewAdvice
	{
	public:
		const char* GetTypeId() override { return "FireflyHint"; }
		const char* GetText(Board*) override { return gHintText; }
		MessageStyle GetMessageStyle(Board*) override { return MESSAGE_STYLE_HINT_FAST; }
	};

	class FireflyBlock : public INewPlantingReason
	{
	public:
		const char* GetTypeId() override { return "FireflyBlock"; }

		bool IsBlocked(Board* b, int col, int row, SeedType) override
		{
			return b->mApp->mGameMode == gLevel && b->mGridSquareType[col][row] == gMeadow;
		}

		void OnRejected(Board* b, int, int, SeedType) override { b->DisplayAdvice(gHint, true); }
	};

	class Spark : public INewParticle
	{
	public:
		const char* GetTypeId() override { return "FireflySpark"; }
		ParticleParams GetParticleParams() override { return { PARTICLE_STAR_SPLAT, nullptr }; }
		void Initialize(TodParticleSystem* p) override { p->OverrideScale(1.25f); }
	};

	class Firefly : public INewGameObject
	{
	public:
		const char* GetTypeId() override { return "Firefly"; }

		void Initialize(ModGameObject* obj) override
		{
			obj->mVisible = true;
			obj->mWidth = obj->mHeight = 60;
			obj->mRenderOrder = RENDER_LAYER_PARTICLE + obj->mRow * RENDER_LAYER_ROW_OFFSET;
		}

		void Update(ModGameObject* obj) override { obj->mCounter = (obj->mCounter + 1) % 180; }

		void Draw(ModGameObject* obj, Sexy::Graphics* g) override
		{
			int y = obj->mY + 30 + (int)(6.0f * sinf(obj->mCounter * 0.07f));
			DrawLight(g, obj->mX + 30, y, obj->mCounter);
		}

		bool MouseDown(ModGameObject* obj, int, int, int clicks) override
		{
			auto b = obj->mBoard;
			if (clicks <= 0 || b->mCursorObject->mCursorType != CURSOR_TYPE_NORMAL) return false;
			// mState 存放列号，行号和计时器也会随实例一起保存，无须自行记录指针。
			int col = obj->mState, row = obj->mRow;
			if (b->mGridSquareType[col][row] == gMeadow)
				b->mGridSquareType[col][row] = GRIDSQUARE_GRASS;
			obj->Die();
			b->AddSunMoney(50);
			b->mApp->AddTodParticle(static_cast<float>(obj->mX + 30), static_cast<float>(obj->mY + 30),
				obj->mRenderOrder, gSpark);
			return true;
		}
	};

	// 保留原版波纹，另画一排随水面计时器移动的光点。
	class Water : public INewPoolEffect
	{
	public:
		const char* GetTypeId() override { return "FireflyPool"; }

		void Draw(Board*, PoolEffect* pool, Sexy::Graphics* g) override
		{
			if (!pool) return;
			pool->PoolEffectDraw(g, false);
			for (int i = 0; i < 7; ++i)
			{
				int t = (pool->mPoolCounter / 3 + 89 * i) % 630;
				int y = 302 + (i * 47) % 125;
				g->SetColor(Sexy::Color(255, 251, 153, 155));
				g->FillRect(103 + t, y, 6, 2);
				g->FillRect(105 + t, y - 2, 2, 6);
			}
		}
	};

	class Counter : public INewRenderItem
	{
	public:
		const char* GetTypeId() override { return "FireflyCounter"; }
		bool IsScreenSpace() override { return true; }

		void Collect(Board* b, IRenderQueue* queue) override
		{
			if (b->mApp->mGameMode != gLevel || b->mApp->mGameScene != SCENE_PLAYING) return;
			unsigned int count = 0;
			ModGameObject* obj = nullptr;
			while (b->IterateGameObjects(obj))
				if (obj->mType == gFirefly) ++count;
			queue->Add(RENDER_LAYER_ABOVE_UI, count);
		}

		void Draw(Board*, Sexy::Graphics* g, const RenderItem& item) override
		{
			if (!Sexy::FONT_BRIANNETOD12) return;
			g->SetColor(Sexy::Color(29, 48, 46, 220));
			g->FillRect(518, 20, 141, 32);
			char text[40];
			sprintf_s(text, "剩余萤火  %u", item.mModValue);
			TodDrawStringFix(g, std_string_PVZ(text), 588, 42, Sexy::FONT_BRIANNETOD12,
				Sexy::Color(255, 249, 170), DS_ALIGN_CENTER);
		}
	};

	class Page : public INewChallengePage
	{
	public:
		const char* GetTypeId() override { return "Objects"; }
		const char* GetTitle() override { return "扩展示例"; }
		const char* GetTabLabel() override { return "扩展"; }
	};

	class Level : public INewMiniGame
	{
		int mSeeds[6] = { SEED_SUNFLOWER, SEED_PEASHOOTER, SEED_LILYPAD, SEED_WALLNUT, SEED_SNOWPEA, SEED_SQUASH };
		int mZombies[3] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE, ZOMBIE_DUCKY_TUBE };

		static void AddLight(Board* b, int col, int row)
		{
			int x = b->GridToPixelX(col, row) + 10, y = b->GridToPixelY(col, row) + 12;
			if (auto obj = b->AddGameObject(gFirefly, x, y, row))
			{
				obj->mState = col;
				obj->mCounter = 30 * row;
				b->mGridSquareType[col][row] = gMeadow;
			}
		}

	public:
		const char* GetLevelId() override { return "FireflyLawn"; }

		MiniGameDefinition GetMiniGameDefinition() override
		{
			MiniGameDefinition d;
			d.mName = "萤火草坪";
			d.mIconIndex = 9;
			d.SetChallengePage(gPage);
			d.mBackground = BACKGROUND_3_POOL;
			d.mStartingSun = 300;
			d.mConveyorBelt = 0;
			d.mSeedTypes = mSeeds;
			d.mSeedCount = 6;
			d.mZombieTypes = mZombies;
			d.mZombieTypeCount = 3;
			d.mWaveCount = 10;
			return d;
		}

		void GetLevelSettings(MiniGameSettings& settings) override
		{
			settings.mChooseSeeds = 0;
			settings.mSeedSlots = 6;
		}

		void Initialize(Board* b) override { b->SetPoolEffectType(gWater); }

		void StartLevel(Board* b) override
		{
			// 只在新开局生成。读档时框架会恢复存活的萤火以及对应的格子。
			AddLight(b, 2, 0);
			AddLight(b, 4, 1);
			AddLight(b, 3, 4);
			b->DisplayAdvice(gHint, true);
		}
	};

	// 自定义主界面仍使用原版 Widget、石头按钮和焦点管理。
	class GuideWidget : public Sexy::Widget, public Sexy::ButtonListener
	{
		LawnApp* mApp;

	public:
		explicit GuideWidget(LawnApp* app) : mApp(app)
		{
			for (int i = 0; i < 2; ++i)
			{
				auto button = MakeButton(i, this, i ? "选关" : "返回");
				if (!button) continue;
				button->Resize(268 + 147 * i, 366, 117, 46);
				AddWidget(button);
			}
		}

		~GuideWidget() override { RemoveAllWidgets(true); }

		void Draw(Sexy::Graphics* g) override
		{
			g->SetColor(Sexy::Color(20, 42, 43));
			g->FillRect(0, 0, mWidth, mHeight);
			g->SetColor(Sexy::Color(33, 69, 60));
			g->FillRect(126, 137, 548, 326);
			g->SetColor(Sexy::Color(160, 188, 113));
			g->DrawRect(131, 142, 537, 315);
			DrawLight(g, 303, 200, 20);
			DrawLight(g, 497, 200, 20);
			auto font = Sexy::FONT_BRIANNETOD12;
			if (!font) return;
			auto title = Sexy::FONT_BRIANNETOD16 ? Sexy::FONT_BRIANNETOD16 : font;
			TodDrawStringFix(g, std_string_PVZ("萤火草坪"), 400, 209, title, Sexy::Color(255, 236, 135), DS_ALIGN_CENTER);
			auto text = Sexy::Color(232, 241, 212);
			TodDrawStringFix(g, std_string_PVZ("三只萤火停在池塘边的草地上。"), 400, 260, font, text, DS_ALIGN_CENTER);
			TodDrawStringFix(g, std_string_PVZ("每点击一只，就能获得 50 阳光，并在那格种植。"), 400, 292, font, text, DS_ALIGN_CENTER);
			TodDrawStringFix(g, std_string_PVZ("守住十波进攻即可过关。"), 400, 324, font, text, DS_ALIGN_CENTER);
		}

		void ButtonDepress(int id) override
		{
			if (id == 0) mApp->KillGameScene();
			else if (mApp->KillGameScene(false)) mApp->ShowChallengeScreen(gPage);
		}

		void KeyDown(Sexy::KeyCode key) override
		{
			if (key == Sexy::KEYCODE_ESCAPE) ButtonDepress(0);
			else if (key == Sexy::KEYCODE_RETURN) ButtonDepress(1);
		}
	};

	class Guide : public INewGameScene
	{
	public:
		const char* GetTypeId() override { return "FireflyGuide"; }
		Sexy::Widget* CreateWidget(LawnApp* app) override { return new GuideWidget(app); }
	};

	class OpenGuide : public INewTypingCheck
	{
	public:
		const char* GetPhrase() override { return "FUDIMO"; }
		bool IsEnabled(Board* b) override { return b == nullptr; }
		bool OnMatch(LawnApp* app, Board*) override { return app->ShowGameScene(gGuide) != nullptr; }
	};

	bool Register(IObjectRegistry* registry)
	{
		static Page page;
		static Guide guide;
		static OpenGuide open;
		static Firefly firefly;
		static Meadow meadow;
		static FireflyBlock block;
		static FireflyHint hint;
		static Water pool;
		static Spark spark;
		static Counter counter;
		static Level level;

		gPage = registry->RegisterNewChallengePage(&page);
		gGuide = registry->RegisterNewGameScene(&guide);
		gMeadow = registry->RegisterNewGridSquare(&meadow);
		gFirefly = registry->RegisterNewGameObject(&firefly);
		gWater = registry->RegisterNewPoolEffect(&pool);
		gSpark = registry->RegisterNewParticle(&spark);
		gHintText = registry->RegisterNewLawnString("FireflyHelp", "点击萤火获得 50 阳光，再在那格种植。");
		gHint = registry->RegisterNewAdvice(&hint);
		if (gPage < MAX_CHALLANGE_PAGES || gGuide <= SCENE_CHALLENGE || gMeadow <= GRIDSQUARE_HIGH_GROUND ||
			gFirefly <= OBJECT_TYPE_TREE_OF_WISDOM || gWater <= POOL_EFFECT_NONE || gSpark < NUM_PARTICLES ||
			!gHintText || gHint < NUM_ADVICE_TYPES || registry->RegisterNewPlantingReason(&block) <= PLANTING_NEEDS_SLEEPING ||
			registry->RegisterNewRenderItem(&counter) <= RENDER_ITEM_MOD_OBJECT || !registry->RegisterNewTypingCheck(&open))
			return false;

		gLevel = registry->RegisterNewMiniGame(&level);
		return gLevel >= NUM_GAME_MODES;
	}
}
