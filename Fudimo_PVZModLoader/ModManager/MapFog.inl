#pragma once

// 原版仍决定是否有雾、起始列、三叶草的计时和哪些植物可以驱雾。
// 只在自定义地图上替换固定 9×7 的循环。最后一行是草坪下边缘的雾。
namespace
{
int MapFogOffset(Board* board, const MiniGameMap& map, int left)
{
	// 1051 用 1065 - left * 80 表示雾完全离开画面的位置。
	float distance = (float)(map.GetWidth() - map.Left(left) + 345);
	return (int)(board->mFogOffset * (distance / (1065 - left * 80)));
}

void UpdateMapFog(Board* board, MiniGameMap& map, int left, int speed)
{
	for (int x = left; x < map.GetColumns(); ++x)
		for (int y = 0; y <= map.GetRows(); ++y)
		{
			int& fog = map.Fog(board, x, y);
			fog = (std::min)(std::clamp(fog, 0, 255) + speed, x == left ? 200 : 255);
		}
}

void ClearMapFog(Board* board, MiniGameMap& map, Plant* plant, int size)
{
	if (!plant || size < 0 || !map.Contains(plant->mPlantCol, plant->mRow)) return;
	int left = board->LeftFogColumn();
	if (left >= map.GetColumns()) return;
	int speed = board->mFogBlownCountDown <= 0 ? 6 : board->mFogBlownCountDown < 2000 ? 2 : 40;
	// 在原版的等宽格子上等价于 (mFogOffset + 50) / 100 列。
	int center = (map.Left(plant->mPlantCol) + map.Left(plant->mPlantCol + 1) - 1) / 2;
	int pixel = center - (int)(MapFogOffset(board, map, left) * 0.8f);
	if (pixel < 0) return;
	int col = map.Column(pixel), row = plant->mRow;
	size = (std::min)(size, map.GetColumns() + map.GetRows());
	for (int x = (std::max)(left, col - size); x <= (std::min)(map.GetColumns() - 1, col + size); ++x)
		for (int y = (std::max)(0, row - size); y <= (std::min)(map.GetRows(), row + size); ++y)
		{
			int dx = std::abs(x - col), dy = std::abs(y - row);
			if (size == 4 && (dx > 3 || dy > 2)) continue;
			if (dx + dy > size) continue;
			int& fog = map.Fog(board, x, y);
			fog = (std::max)(0, std::clamp(fog, 0, 255) - speed);
		}
}

void DrawMapFog(Board* board, MiniGameMap& map, Sexy::Graphics* g, Sexy::Image* image, bool accelerated)
{
	if (!g || !image || image->mNumCols <= 0 || image->mNumRows <= 0) return;
	int w = image->mWidth / image->mNumCols, h = image->mHeight / image->mNumRows;
	if (w <= 0 || h <= 0) return;

	const int rows = map.GetRows(), cols = map.GetColumns();
	const int offset = MapFogOffset(board, map, board->LeftFogColumn());
	const float circle = 6.2831853f;
	const float time = board->mMainCounter * circle;
	// 只跳过完全看不见的雾片。相邻雾片有重叠，最后一列还会向右补一片。
	bool clip = g->mClipRect.mWidth > 0 && g->mClipRect.mHeight > 0 && g->mScaleX > 0 && g->mScaleY > 0;
	float left = clip ? g->mClipRect.mX / g->mScaleX - g->mTransX - 1 : 0;
	float right = clip ? left + g->mClipRect.mWidth / g->mScaleX + 2 : 0;
	float top = clip ? g->mClipRect.mY / g->mScaleY - g->mTransY - 1 : 0;
	float bottom = clip ? top + g->mClipRect.mHeight / g->mScaleY + 2 : 0;
	g->PushState();
	g->SetColorizeImages(true);
	for (int x = 0; x < cols; ++x)
	{
		int width = map.Left(x + 1) - map.Left(x);
		int px = map.mViewX + map.Left(x) + offset - (accelerated ? 55 : 45) * width / 80;
		int drawWidth = (std::max)(1, w * width / 80);
		if (clip && (px > right || px + drawWidth + (x == cols - 1 ? width : 0) < left)) continue;
		float shade = 13 + 8 * std::sin(time / 500 + 3 * circle * x / cols);
		for (int y = 0; y <= rows; ++y)
		{
			int alpha = std::clamp(map.Fog(board, x, y), 0, 255);
			if (!alpha) continue;
			// 底边的雾借用第一行的图案，位置接在最后一行下面。
			int look = (std::max)(0, map.Look(board, x, y % rows));
			MiniGameCell cell;
			map.GetCell(x, y == rows ? rows - 1 : y, cell);
			int py = map.mViewY + cell.mY - (accelerated ? 60 : 57) * cell.mHeight / 85;
			if (y == rows) py += cell.mHeight;
			int drawHeight = (std::max)(1, h * cell.mHeight / 85);
			if (clip && (py > bottom || py + drawHeight < top)) continue;

			int color = 255, light = 255;
			if (accelerated)
			{
				float motion = shade + 4 * std::sin(time / 900 + 3 * circle * y / (rows + 1));
				float variation = (std::min)(look, 255) + motion;
				color = (std::max)(0, (int)(255 - variation * 1.5f));
				light = (std::max)(0, (int)(255 - variation));
			}
			g->SetColor(Sexy::Color(color, color, light, alpha));
			Sexy::Rect src(look % image->mNumCols * w, 0, w, h);
			Sexy::Rect dst(px, py, drawWidth, drawHeight);
			g->DrawImage(image, dst, src);
			if (x == cols - 1)
			{
				dst.mX += cell.mWidth;
				g->DrawImage(image, dst, src);
			}
		}
	}
	g->PopState();
}

template<class Installer>
void InstallMapFogHooks(Installer install)
{
	install((LPVOID)0x41A65B, [](Register& r) {
		auto board = (Board*)r.ebp;
		if (auto map = ActiveMap(board))
		{
			UpdateMapFog(board, *map, r.eax, *(int*)(r.esp + 0x10));
			r.eip = 0x41A6A9; // 继续原版 IteratePlants
		}
	});
	install((LPVOID)0x41A430, [](Register& r) {
		auto board = *(Board**)(r.esp + 4);
		if (auto map = ActiveMap(board))
		{
			ClearMapFog(board, *map, *(Plant**)(r.esp + 8), r.ebx);
			r.eip = Asm_Ret(8);
		}
	});
	install((LPVOID)0x41A730, [](Register& r) {
		auto board = *(Board**)(r.esp + 4);
		if (auto map = ActiveMap(board))
		{
			bool accelerated = board->mApp->Is3DAccelerated();
			auto image = *(Sexy::Image**)(accelerated ? 0x6A7514 : 0x6A7570);
			DrawMapFog(board, *map, *(Sexy::Graphics**)(r.esp + 8), image, accelerated);
			r.eip = Asm_Ret(8);
		}
	});
}
}
