// Mod.cpp 和离线测试共用这个示例。行、列从 0 开始。
namespace ExampleHooks
{
	class HighGroundBackground : public INewBackground
	{
		MiniGameTile mTiles[6 * 9] = {};
	public:
		Sexy::Image* mImage = nullptr;

		HighGroundBackground()
		{
			for (int row = 0; row < 4; ++row)
				for (int col = 4; col < 9; ++col)
					mTiles[row * 9 + col].mGround = GRIDSQUARE_HIGH_GROUND;
		}

		const char* GetTypeId() override { return "DayHighGround"; }
		Sexy::Image* GetImage() override { return nullptr; } // 原图尺寸不同，下面按地形边界绘制。
		void GetBackgroundSettings(BackgroundSettings& s) override { s.mTerrain = BACKGROUND_CUSTOM; }

		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			static const PlantRowType rows[] = {
				PLANTROW_HIGH_GROUND, PLANTROW_HIGH_GROUND, PLANTROW_HIGH_GROUND, PLANTROW_HIGH_GROUND,
				PLANTROW_NORMAL, PLANTROW_NORMAL
			};
			static const int heights[] = { 90, 90, 90, 90, 75, 75 };
			d.mColumns = 9;
			d.mRows = 5;
			d.mViewHeight = 510;
			d.mRowHeights = heights;
			d.mPlantRows = rows;
			d.mTiles = mTiles;
			d.mScrollStep = 0;
			return true;
		}

		void DrawMap(Board*, IMiniGameMap*, Sexy::Graphics* g) override
		{
			if (!mImage) return;
			// 以草坪左端、台阶、草坪右端为分界，将整张图对齐到世界坐标 0、320、720。
			// 左侧房屋和右侧道路也保留，选卡时镜头可以正常滑动。
			const int src[] = { 0, 340, 728, 1355, 1915 };
			const int dst[] = { -260, 0, 320, 720, 1140 };
			for (int i = 0; i < 4; ++i)
			{
				Sexy::Rect from(src[i], 0, src[i + 1] - src[i], 821);
				Sexy::Rect to(dst[i], -80, dst[i + 1] - dst[i], 600);
				g->DrawImage(mImage, to, from);
			}
		}
	};

	class HighGroundGame : public INewMiniGame
	{
		int mBackground;
	public:
		explicit HighGroundGame(int theBackground) : mBackground(theBackground) {}
		const char* GetLevelId() override { return "HighGroundPeas"; }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			static const int seeds[] = { SEED_PEASHOOTER, SEED_SUNFLOWER, SEED_WALLNUT, SEED_SNOWPEA, SEED_CABBAGEPULT };
			static const int zombies[] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE };
			MiniGameDefinition d;
			d.mName = "高地防线";
			d.mIconIndex = 0;
			d.mBackground = mBackground;
			d.mStartingSun = 1000;
			d.mSeedTypes = seeds;
			d.mSeedCount = _countof(seeds);
			d.mZombieTypes = zombies;
			d.mZombieTypeCount = _countof(zombies);
			d.mWaveCount = 10;
			return d;
		}

		void GetLevelSettings(MiniGameSettings& s) override { s.mFirstWaveDelay = 1500; }

		void StartLevel(Board* b) override
		{
			// 仅在新局布置。第二行从低地打向台阶，第三行从台上发射，第五行全程平地。
			// 子弹的出生高度、撞击和伤害全部由原版计算。
			b->AddPlant(1, 1, SEED_PEASHOOTER);
			b->AddPlant(5, 2, SEED_PEASHOOTER);
			b->AddPlant(1, 4, SEED_PEASHOOTER);
			for (int row : { 1, 2, 4 })
				b->AddZombieInRow(ZOMBIE_NORMAL, row, Zombie::ZOMBIE_WAVE_DEBUG);
		}
	};
}
