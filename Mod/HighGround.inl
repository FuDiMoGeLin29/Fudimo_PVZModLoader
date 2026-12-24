#include <array>

// Mod.cpp 和离线测试共用这个示例。行、列从 0 开始。
namespace ExampleHooks
{
	// 六行草坪使用与泳池相同的行距。世界原点取高地左上角的高度。
	constexpr int HighGroundRows = 6;
	constexpr int HighGroundRowHeight = 85;
	constexpr int HighGroundTop = 80 - HIGH_GROUND_HEIGHT;
	constexpr int HighGroundEdge = 4 * HighGroundRowHeight;
	constexpr int HighGroundBottom = HighGroundRows * HighGroundRowHeight + HIGH_GROUND_HEIGHT;

	class HighGroundBackground : public INewBackground
	{
		INewBackground& mDay;
		MiniGameTile mTiles[HighGroundRows * 9] = {};
	public:
		Sexy::Image* mImage = nullptr;

		explicit HighGroundBackground(INewBackground& theDay) : mDay(theDay)
		{
			for (int row = 0; row < 4; ++row)
				for (int col = 4; col < 9; ++col)
				{
					auto& tile = mTiles[row * 9 + col];
					tile.mGround = GRIDSQUARE_HIGH_GROUND;
					tile.mGroundHeight = HIGH_GROUND_HEIGHT;
				}
		}

		const char* GetTypeId() override { return "DayHighGround"; }
		Sexy::Image* GetImage() override { return nullptr; } // 底图由 DrawMapBackdrop 一次绘制。
		void GetBackgroundSettings(BackgroundSettings& s) override { s.mTerrain = BACKGROUND_CUSTOM; }

		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			static const PlantRowType rows[] = {
				PLANTROW_HIGH_GROUND, PLANTROW_HIGH_GROUND, PLANTROW_HIGH_GROUND, PLANTROW_HIGH_GROUND,
				PLANTROW_NORMAL, PLANTROW_NORMAL
			};
			static const auto heights = [] {
				std::array<int, HighGroundRows> result{};
				result.fill(HighGroundRowHeight);
				return result;
			}();
			static_assert(_countof(rows) == HighGroundRows, "HighGroundRows must match the row layout");
			d.mColumns = 9;
			d.mRows = HighGroundRows;
			d.mViewY = HighGroundTop;
			d.mViewHeight = HighGroundBottom;
			d.mRowHeights = heights.data();
			d.mVersion = 2; // 旧布局存的是不同的行坐标。
			d.mPlantRows = rows;
			d.mTiles = mTiles;
			d.mScrollStep = 0;
			return true;
		}

		bool DrawMapBackdrop(Board*, IMiniGameMap* map, Sexy::Graphics* g) override
		{
			// 整张背景已按六行草坪排好。图片坐标 (260, 50) 对应地图原点。
			if (mImage && mImage->mWidth == 1400 && mImage->mHeight == 600)
			{
				g->DrawImage(mImage, -260, -HighGroundTop);
				return true;
			}

			// 资源未就绪或仍是旧尺寸时，使用原版白天草坪绘制同一布局。
			auto image = mDay.GetImage();
			if (!image || image->mWidth != 1400 || image->mHeight != 600) return false;

			// 原版 background1.jpg 在屏幕 (-220, 0) 起绘，草坪从图片 (260, 80) 开始。
			// 保持原图的横坐标，每列 80 像素。房屋、推车道和右侧街道保持原尺寸。
			constexpr int lawn = 260;
			constexpr int step = 4 * 80;
			const int width = map->GetWidth();
			const int bottom = map->GetHeight();
			auto strip = [&](int x, int w, int top, int end, int srcY, int srcEnd) {
				Sexy::Rect src(lawn + x, srcY, w, srcEnd - srcY);
				Sexy::Rect dst(x, top, w, end - top);
				g->DrawImage(image, dst, src);
			};
			// 两侧建筑和街道不改变宽度。最下面的草边与第六行同时收口。
			auto margin = [&](int x, int w, int start) {
				strip(x, w, start, bottom - 80, start + HighGroundTop, 510);
				strip(x, w, bottom - 80, bottom - 10, 510, 565);
			};
			margin(-lawn, lawn, -HighGroundTop);
			strip(width, 1400 - lawn - width, -HighGroundTop, 0, 0, 80);
			strip(width, 1400 - lawn - width, 0, 90, 80, 140);
			margin(width, 1400 - lawn - width, 90);

			// 前四行由原版 100 像素行距压到 85，右侧五列整体抬高 30。
			constexpr int foot = HighGroundEdge + HIGH_GROUND_HEIGHT;
			strip(0, step, -HighGroundTop, HIGH_GROUND_HEIGHT, 0, 80);
			strip(step, width - step, -HighGroundTop, 0, 0, 80);
			strip(0, step, HIGH_GROUND_HEIGHT, foot, 80, 480);
			strip(step, width - step, 0, HighGroundEdge, 80, 480);

			// 第五行取最后一行草皮，第六行复用明暗相反的第四行，底部保留原图草边。
			strip(0, width, foot, foot + HighGroundRowHeight, 480, 560);
			strip(0, width, foot + HighGroundRowHeight, bottom - 10, 380, 470);
			strip(-lawn, 1400, bottom - 10, 600 - HighGroundTop, 565, 600);
			DrawLedge(g, step, width);
			return true;
		}

	private:
		static void DrawLedge(Sexy::Graphics* g, int left, int right)
		{
			// 墙面正好占据两块草坪之间不可种植的高度。阴影随地图一起平移缩放。
			const int y = HighGroundEdge;
			const int foot = y + HIGH_GROUND_HEIGHT;
			const int w = right - left;
			auto rect = [&](int x, int top, int width, int height, int r, int green, int b, int alpha = 255) {
				g->SetColor(Sexy::Color(r, green, b, alpha));
				g->FillRect(x, top, width, height);
			};
			for (int i = 0; i < 12; ++i)
			{
				int alpha = (12 - i) * 12;
				rect(left - 8 - i * 2, 4 + i, 2, foot - 2 + i, 12, 23, 25, alpha);
				rect(left - 6 - i * 2, foot + i * 2, w + 6 + i * 2, 2, 12, 23, 25, alpha);
			}
			rect(left - 6, 0, 12, foot, 59, 47, 64);
			rect(left - 5, 1, 9, y + 5, 175, 154, 177);
			rect(left + 1, 1, 3, y, 231, 213, 216);
			rect(left - 6, y, w + 6, HIGH_GROUND_HEIGHT, 53, 44, 58);
			rect(left - 5, y + 1, w + 4, 9, 163, 145, 164);
			rect(left + 1, y + 1, w - 2, 6, 227, 211, 214);
			rect(left - 5, y + 11, w + 4, HIGH_GROUND_HEIGHT - 13, 126, 108, 134);
			rect(left - 5, y + 11, w + 4, 2, 159, 137, 157);
			rect(left - 5, foot - 5, w + 4, 3, 93, 78, 102);
			for (int x = left + 38; x < right; x += 80)
			{
				rect(x, y + 1, 1, HIGH_GROUND_HEIGHT - 3, 47, 36, 54, 105);
				rect(x + 1, y + 2, 1, HIGH_GROUND_HEIGHT - 5, 248, 226, 215, 60);
			}
			for (int top = HighGroundRowHeight / 2; top < y; top += HighGroundRowHeight)
				rect(left - 5, top, 10, 1, 47, 36, 54, 115);
		}
	};

	// 保留原版行号、碰撞框和移动轨迹。车身和阴影都按 mAltitude 抬升。
	class HighGroundMowerEvent : public ILawnMowerEvent
	{
		int mBackground;
	public:
		explicit HighGroundMowerEvent(int theBackground) : mBackground(theBackground) {}
		int getLawnMowerType() override { return LAWNMOWER_LAWN; }
		void Initialize(LawnMower* mower, IExtraClass*) override
		{
			//if (!mower->mBoard || mower->mBoard->mBackground != mBackground) return;
			//AlignMower(mower);
		}

		static void AlignMower(LawnMower* mower)
		{
			//// 原版白天草坪每行 100 像素。按行高差抬升，保持轮底相对行底的位置。
			//constexpr float dayRowHeight = 100.0f;
			//mower->mAltitude = dayRowHeight - HighGroundRowHeight;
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

		void OnMapReady(Board* b, IMiniGameMap* map, bool loading) override
		{
			//// 续关直接恢复对象，不经过 Initialize。只校正本关仍在车道上的普通推车。
			//if (!loading || b->mBackground != mBackground) return;
			//LawnMower* mower = nullptr;
			//while (b->mLawnMowers.IterateNext(mower))
			//{
			//	if (mower->mDead || mower->mMowerType != LAWNMOWER_LAWN ||
			//		(mower->mMowerState != MOWER_READY && mower->mMowerState != MOWER_ROLLING_IN) ||
			//		mower->mRow < 0 || mower->mRow >= map->GetRows()) continue;
			//	mower->mPosY = HighGroundTop + map->GetRowY(0, mower->mRow) + 23.0f;
			//	HighGroundMowerEvent::AlignMower(mower);
			//}
		}

		void StartLevel(Board* b) override
		{
			// 仅在新局布置。第二行从低地打向台阶，第三行从台上发射，第五行全程平地。
			// 地形按发射高度拦截豌豆，伤害仍由游戏结算。
			b->AddPlant(1, 1, SEED_PEASHOOTER);
			b->AddPlant(5, 2, SEED_PEASHOOTER);
			b->AddPlant(1, 4, SEED_PEASHOOTER);
			for (int row : { 1, 2, 4 })
				b->AddZombieInRow(ZOMBIE_NORMAL, row, Zombie::ZOMBIE_WAVE_DEBUG);
		}
	};
}
