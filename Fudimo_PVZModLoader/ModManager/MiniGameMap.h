#pragma once
#include "../ModInterface/IMiniGameMap.h"
#include <algorithm>
#include <vector>

// 地图定义在注册时复制。每次进关另建一份，镜头和运行中修改的格子不会污染下一局。
class MiniGameMap : public IMiniGameMap
{
	std::vector<int> mLeft, mTop, mSlope;
	std::vector<MiniGameTile> mTiles;
	int mCameraX = 0, mCameraY = 0;
	Board* mBoard = nullptr;

	static bool BuildAxis(std::vector<int>& theAxis, int theCount, const int* theSizes, int theDefault)
	{
		theAxis.assign(theCount + 1, 0);
		for (int i = 0; i < theCount; ++i)
		{
			int aSize = theSizes ? theSizes[i] : theDefault;
			if (aSize < 1 || aSize > 4096) return false;
			theAxis[i + 1] = theAxis[i] + aSize;
		}
		return true;
	}

	static int Index(const std::vector<int>& theAxis, int x)
	{
		return (int)(std::upper_bound(theAxis.begin(), theAxis.end(), x) - theAxis.begin()) - 1;
	}

public:
	std::vector<PlantRowType> mRows;
	std::vector<int> mIceTimer, mIceMinX, mMowered;
	std::vector<ReanimationID> mFwoosh;
	int mViewX = LAWN_XMIN, mViewY = LAWN_YMIN, mViewWidth = 720, mViewHeight = 500;
	int mVersion = 0, mScrollStep = 0;
	struct RowPick
	{
		int mLastPicked = 0, mSecondLastPicked = 0;
		float mWeight = 0;
	};
	std::vector<RowPick> mPicks;

	bool Enabled() const { return mVersion > 0; }
	// 1051 以 [Board + index * 4] 取格子。用无符号 32 位差值保留向低地址寻址的情况。
	int GroundIndex(Board* b, int x, int y) const
	{
		static const GridSquareType aNone = GRIDSQUARE_NONE;
		auto p = Contains(x, y) ? &Tile(x, y).mGround : &aNone;
		return ((uintptr_t)p - (uintptr_t)b) / sizeof(GridSquareType);
	}
	int BoardRow(int x, int y) const
	{
		if (x < mViewX || y < mViewY) return -1;
		int top = mViewY + (int)Slope((float)(x - mViewX));
		return std::clamp(Index(mTop, y - top), 0, GetRows() - 1);
	}
	int GetColumns() const override { return (int)mLeft.size() - 1; }
	int GetRows() const override { return (int)mRows.size(); }
	int GetWidth() const override { return mLeft.back(); }
	int GetHeight() const override { return mTop.back() + mRange; }
	int GetCameraX() const override { return mCameraX; }
	int GetCameraY() const override { return mCameraY; }
	int RightEdge() const { return mViewX + GetWidth() + 40; }
	int BottomEdge() const { return mViewY + GetHeight() + 20; }
	int MaxX() const { return (std::max)(0, GetWidth() - mViewWidth); }
	int MaxY() const { return (std::max)(0, GetHeight() - mViewHeight); }
	bool Contains(int x, int y) const { return (unsigned)x < (unsigned)GetColumns() && (unsigned)y < mRows.size(); }
	bool InView(int x, int y) const
	{
		return x >= mViewX && y >= mViewY && x < mViewX + mViewWidth && y < mViewY + mViewHeight;
	}
	PlantRowType Row(int y) const { return (unsigned)y < mRows.size() ? mRows[y] : PLANTROW_DIRT; }
	const MiniGameTile& Tile(int x, int y) const { return mTiles[y * GetColumns() + x]; }
	GridSquareType Ground(int x, int y) const { return Contains(x, y) ? Tile(x, y).mGround : GRIDSQUARE_NONE; }
	static bool Valid(const MiniGameTile& t)
	{
		return t.mGround >= GRIDSQUARE_NONE && t.mGround <= GRIDSQUARE_HIGH_GROUND && t.mType >= 0;
	}

	bool Build(const MiniGameMapDefinition& d, int theBackground)
	{
		if (d.mVersion < 1 || d.mColumns < 1 || d.mRows < 1 || d.mRows > 65536 / d.mColumns ||
			d.mViewX < 0 || d.mViewY < 0 || d.mViewWidth <= 0 || d.mViewHeight <= 0 ||
			d.mViewWidth > 800 - d.mViewX || d.mViewHeight > 600 - d.mViewY ||
			d.mScrollStep < 0 || d.mScrollStep > 4096) return false;
		bool aPool = theBackground == BACKGROUND_3_POOL || theBackground == BACKGROUND_4_FOG;
		bool aRoof = theBackground == BACKGROUND_5_ROOF || theBackground == BACKGROUND_6_BOSS;
		if (!BuildAxis(mLeft, d.mColumns, d.mColumnWidths, 80) ||
			!BuildAxis(mTop, d.mRows, d.mRowHeights, aPool || aRoof ? 85 : 100)) return false;
		mSlope.resize(d.mColumns + 1);
		for (int x = 0; x <= d.mColumns; x++)
		{
			int h = d.mElevation ? d.mElevation[x] : aRoof ? (std::min)(x, 5) * 20 : 0;
			if (h < -65536 || h > 65536) return false;
			mSlope[x] = h;
		}
		int aPeak = *std::max_element(mSlope.begin(), mSlope.end());
		mRange = aPeak - *std::min_element(mSlope.begin(), mSlope.end());
		for (int& h : mSlope) h = aPeak - h;
		mRows.resize(d.mRows);
		mPicks.assign(d.mRows, {});
		mTiles.resize(d.mRows * d.mColumns);
		bool aLane = false;
		for (int y = 0; y < d.mRows; y++)
		{
			auto aRow = d.mPlantRows ? d.mPlantRows[y] : (aPool && (y == 2 || y == 3) ? PLANTROW_POOL : PLANTROW_NORMAL);
			if (aRow < PLANTROW_DIRT || aRow > PLANTROW_HIGH_GROUND) return false;
			mRows[y] = aRow;
			if (aRow != PLANTROW_DIRT) aLane = true;
			for (int x = 0; x < d.mColumns; x++)
			{
				int i = y * d.mColumns + x;
				auto& t = mTiles[i];
				if (d.mTiles) t = d.mTiles[i];
				else t.mGround = aRow == PLANTROW_POOL ? GRIDSQUARE_POOL : aRow == PLANTROW_DIRT ? GRIDSQUARE_DIRT :
					aRow == PLANTROW_HIGH_GROUND ? GRIDSQUARE_HIGH_GROUND : GRIDSQUARE_GRASS;
				if (!Valid(t)) return false;
			}
		}
		if (!aLane) return false;
		mVersion = d.mVersion;
		mViewX = d.mViewX;
		mViewY = d.mViewY;
		mViewWidth = d.mViewWidth;
		mViewHeight = d.mViewHeight;
		mScrollStep = d.mScrollStep;
		SetCamera(d.mCameraX, d.mCameraY);
		mIceMinX.assign(d.mRows, RightEdge());
		mIceTimer.assign(d.mRows, 0);
		mMowered.assign(d.mRows, -100);
		mFwoosh.assign(d.mRows * 12, REANIMATIONID_NULL);
		return true;
	}

	// 前六行由 Board 负责更新和存档。调用方须先检查行号。
	int& IceTimer(int row) { return row < MAX_GRID_SIZE_Y ? mBoard->mIceTimer[row] : mIceTimer[row]; }
	int& IceMinX(int row) { return row < MAX_GRID_SIZE_Y ? mBoard->mIceMinX[row] : mIceMinX[row]; }

	void UpdateIce()
	{
		for (int y = MAX_GRID_SIZE_Y; y < GetRows(); y++)
			if (mIceTimer[y] > 0 && --mIceTimer[y] == 0) mIceMinX[y] = RightEdge();
	}

	void Bind(Board* b)
	{
		mBoard = b;
		for (int y = 0; y < MAX_GRID_SIZE_Y; ++y)
		{
			b->mPlantRow[y] = Row(y);
			for (int x = 0; x < MAX_GRID_SIZE_X; ++x) b->mGridSquareType[x][y] = Ground(x, y);
		}
	}

	bool SetTile(int x, int y, const MiniGameTile& t) override
	{
		if (!Contains(x, y) || !Valid(t)) return false;
		mTiles[y * GetColumns() + x] = t;
		if (mBoard && x < MAX_GRID_SIZE_X && y < MAX_GRID_SIZE_Y) mBoard->mGridSquareType[x][y] = t.mGround;
		return true;
	}

	void SetCamera(int x, int y) override
	{
		mCameraX = std::clamp(x, 0, MaxX());
		mCameraY = std::clamp(y, 0, MaxY());
	}

	bool Scroll(int key)
	{
		if (!mScrollStep || key < VK_LEFT || key > VK_DOWN || (!MaxX() && !MaxY())) return false;
		SetCamera(mCameraX + ((key == VK_RIGHT) - (key == VK_LEFT)) * mScrollStep,
			mCameraY + ((key == VK_DOWN) - (key == VK_UP)) * mScrollStep);
		return true;
	}

	int Column(int x) const { return std::clamp(Index(mLeft, x), 0, GetColumns() - 1); }
	int Left(int x) const { return mLeft[std::clamp(x, 0, GetColumns())]; }
	float Slope(float x) const
	{
		x = std::clamp(x, 0.0f, (float)GetWidth());
		int c = Column((int)x);
		return mSlope[c] + (mSlope[c + 1] - mSlope[c]) * ((x - mLeft[c]) / (mLeft[c + 1] - mLeft[c]));
	}

	float GetRowY(float x, int y) const override
	{
		return mTop[std::clamp(y, 0, GetRows())] + Slope(x);
	}

	bool GetCell(int x, int y, MiniGameCell& c) const override
	{
		if (!Contains(x, y)) return false;
		c.mCol = x;
		c.mRow = y;
		c.mX = mLeft[x];
		c.mY = mTop[y] + mSlope[x];
		c.mRightY = mTop[y] + mSlope[x + 1];
		c.mWidth = mLeft[x + 1] - c.mX;
		c.mHeight = mTop[y + 1] - mTop[y];
		c.mTile = Tile(x, y);
		return true;
	}

	bool WorldToCell(int x, int y, MiniGameCell& c) const override
	{
		if (x < 0 || x >= GetWidth() || y < 0 || y >= GetHeight()) return false;
		return GetCell(Column(x), Index(mTop, y - (int)Slope((float)x)), c);
	}
	bool ScreenToCell(int x, int y, MiniGameCell& c) const override
	{
		return InView(x, y) && WorldToCell(x - mViewX + mCameraX, y - mViewY + mCameraY, c);
	}
	void WorldToScreen(int x, int y, int& sx, int& sy) const override
	{
		sx = x + mViewX - mCameraX;
		sy = y + mViewY - mCameraY;
	}
private:
	int mRange = 0;
};
