#pragma once

namespace ExampleHooks
{
	// 16×8 的关卡和底图都使用这份地形定义。每个高度都是相对本列公共坡面的像素数。
	struct TerraceTerrain
	{
		static constexpr int COLS = 16, ROWS = 8;
		MiniGameTile mTiles[ROWS * COLS] = {};

		TerraceTerrain()
		{
			for (int x = 0; x < COLS; ++x)
			{
				// 前三行从第四、七、十列各升一层。最后一个平台延伸到出怪口。
				for (int y = 0; y < 3; ++y)
					mTiles[y * COLS + x].mGroundHeight = x < 3 ? 0 : x < 6 ? 24 : x < 9 ? 48 : 72;

				// 中间两行的相邻端点完全连续，形成双向长坡。坡顶与前排之间保留断崖。
				static const int ramp[] = { 0, 0, 0, 0, 7, 14, 21, 28, 35, 42, 35, 28, 21, 14, 7, 0, 0 };
				for (int y : { 3, 4 })
				{
					auto& tile = mTiles[y * COLS + x];
					tile.mGroundHeight = ramp[x];
					tile.mSlopeHeight = ramp[x + 1] - ramp[x];
				}

				// 两块独立的突起，其中右侧高地本身也带坡度。
				for (int y : { 5, 6 })
				{
					auto& tile = mTiles[y * COLS + x];
					if (x == 3 || x == 4) tile.mGroundHeight = 22;
					if (x >= 10 && x <= 12)
					{
						tile.mGroundHeight = x == 10 ? 20 : 32;
						tile.mSlopeHeight = x == 10 ? 12 : x == 12 ? -12 : 0;
					}
				}
			}
		}

		void GetMapDefinition(LawnMapDefinition& d)
		{
			static const int hill[COLS + 1] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 12, 6, 0 };
			d.mColumns = COLS;
			d.mRows = ROWS;
			d.mElevation = hill;
			d.mTiles = mTiles;
			d.mScrollStep = 0; // 由 MyHillsGame::Update 连续移动镜头
		}
	};
}
