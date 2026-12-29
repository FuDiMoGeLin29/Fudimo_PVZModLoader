#pragma once
#include "NewTerrainManager.h"
#include "SharedMapTiles.h"
#include "../ModInterface/IMiniGameMap.h"
#include "../PVZ/Lawn/LawnApp.h"
#include "../PVZ/TodLib/EffectSystem.h"
#include "../PVZ/TodLib/TodParticle.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <random>

// 地图定义在注册时复制。每次进关另建一份，镜头和运行中修改的格子不会污染下一局。
class MiniGameMap : public IMiniGameMap
{
	std::vector<int> mLeft, mTop, mSlope;
	Memory64::MapTiles<MiniGameTile> mTiles;
	int mCameraX = 0, mCameraY = 0;
	float mZoom = 1;
	int mWaterTiles = 0;
	int mWaterRows = 0, mLanes = 0;
	Board* mBoard = nullptr;
	bool mRelief = false;
	int mOriginY = 0;	//最高格对齐世界坐标 0
	int mMinShift = 0, mMaxShift = 0;	//由高度范围缩小选格时需要检查的行区间

	struct ScreenParticle
	{
		unsigned int mID;
		float mX, mY, mOffsetX, mOffsetY;
	};
	std::vector<ScreenParticle> mScreenParticles;

	// 镜头变化时从最初的屏幕坐标重新计算，避免多次滚轮缩放积累误差。
	void UpdateScreenParticles()
	{
		if (mScreenParticles.empty() || !mBoard || !mBoard->mApp->mEffectSystem) return;
		auto& pool = mBoard->mApp->mEffectSystem->mParticleHolder->mParticleSystems;
		std::erase_if(mScreenParticles, [&](const ScreenParticle& p) {
			auto system = pool.DataArrayTryToGet(p.mID);
			if (!system || system->mDead) return true;
			// SystemMove 移动发射点，OverrideScale 只影响贴图，不影响发射点到粒子中心的偏移。
			float x = mViewX + mCameraX + (p.mX + p.mOffsetX - ViewLeft()) / mZoom;
			float y = mViewY + mCameraY + (p.mY + p.mOffsetY - ViewTop()) / mZoom;
			system->SystemMove(x - p.mOffsetX, y - p.mOffsetY);
			system->OverrideScale(1.0f / mZoom);
			return false;
		});
	}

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

	// 1051 的 UpdateIce 以倒计时为基址，分别在 -0x18 和 +0x18 访问左端坐标与粒子 ID。
	// 扩展行也按六行一组分配，切换行指针即可继续原版的粒子创建、移动与销毁流程。
	struct IceBlock
	{
		int mMinX[MAX_GRID_SIZE_Y];
		int mTimer[MAX_GRID_SIZE_Y];
		ParticleSystemID mParticle[MAX_GRID_SIZE_Y];
	};
	static_assert(offsetof(IceBlock, mTimer) == 0x18 && offsetof(IceBlock, mParticle) == 0x30);
	std::vector<IceBlock> mExtraIce;
	IceBlock& ExtraIce(int y) { return mExtraIce[y / MAX_GRID_SIZE_Y - 1]; }

public:
	std::vector<PlantRowType> mRows; // 1051 按连续数组扫描小推车和可用行。
	std::vector<PlantRowType> mRowTypes;
	std::vector<int> mMowered;
	std::vector<ReanimationID> mFwoosh;
	int mViewX = LAWN_XMIN, mViewY = LAWN_YMIN, mViewWidth = 720, mViewHeight = 500;
	int mVersion = 0, mScrollStep = 0;
	// 与 1051 的 mRowPickingArray 共享元素布局，扩展行也使用同一份出怪历史。
	std::vector<TodSmoothArray> mPicks;
	struct GridVisual
	{
		int mLook = 0;
		int mOffset[2] = {};
		int mFog = 0;
	};
	std::vector<GridVisual> mVisuals;
	bool mHasRowFields = false;

	// 原生范围仍由 Board 保存。扩展区域仅在访问时分配，雾另有底边的一行。
	GridVisual& Visual(int x, int y)
	{
		if (mVisuals.empty())
		{
			mVisuals.resize(GetColumns() * (GetRows() + 1));
			// 对应 Board 构造时的 Rand(20) 和 Rand(10) - 5，不消耗游戏的随机数序列。
			std::minstd_rand random(1051);
			for (auto& cell : mVisuals)
			{
				cell.mLook = (int)(random() % 20);
				for (int& offset : cell.mOffset) offset = (int)(random() % 10) - 5;
			}
		}
		return mVisuals[y * GetColumns() + x];
	}

	int& Look(Board* board, int x, int y)
	{
		return x < MAX_GRID_SIZE_X && y < MAX_GRID_SIZE_Y ? board->mGridCelLook[x][y] : Visual(x, y).mLook;
	}

	auto& Offset(Board* board, int x, int y)
	{
		return x < MAX_GRID_SIZE_X && y < MAX_GRID_SIZE_Y ? board->mGridCelOffset[x][y] : Visual(x, y).mOffset;
	}

	int& Fog(Board* board, int x, int y)
	{
		return x < MAX_GRID_SIZE_X && y <= MAX_GRID_SIZE_Y ? board->mGridCelFog[x][y] : Visual(x, y).mFog;
	}

	bool SetRow(int y, PlantRowType row, bool restoring = false)
	{
		if ((unsigned)y >= mRows.size() || (unsigned)row >= (unsigned)NewTerrainManager::gRows.Size()) return false;
		auto type = row;
		row = NewTerrainManager::Base(row);
		// 和 Build 一样，至少留一条可出怪的行。读档时整批恢复后再检查。
		int lanes = mLanes + (row != PLANTROW_DIRT) - (mRows[y] != PLANTROW_DIRT);
		if (!restoring && !lanes) return false;
		mLanes = lanes;
		mWaterRows += (row == PLANTROW_POOL) - (mRows[y] == PLANTROW_POOL);
		mRows[y] = row;
		mRowTypes[y] = type;
		if (type >= NewTerrainManager::FIRST_ROW) mHasRowFields = true;
		if (mBoard && y < MAX_GRID_SIZE_Y) mBoard->mPlantRow[y] = row;
		return true;
	}

	bool Enabled() const { return mVersion > 0; }
	bool HasLane() const { return mLanes > 0; }
	bool HasPool() const { return mWaterRows || mWaterTiles > 0; }
	// 1051 以 [Board + index * 4] 取格子。用无符号 32 位差值保留向低地址寻址的情况。
	int GroundIndex(Board* b, int x, int y) const
	{
		// 原版随后只读取基底类型。不能把临时格子或可换出的映射地址传给它。
		static constexpr GridSquareType types[] = { GRIDSQUARE_NONE, GRIDSQUARE_GRASS, GRIDSQUARE_DIRT,
			GRIDSQUARE_POOL, GRIDSQUARE_HIGH_GROUND };
		auto type = Ground(x, y);
		auto p = &types[(unsigned)type < _countof(types) ? type : GRIDSQUARE_NONE];
		return ((uintptr_t)p - (uintptr_t)b) / sizeof(GridSquareType);
	}
	int BoardRow(int x, int y) const
	{
		if (x < mViewX || y < mViewY) return -1;
		if (mRelief) return SurfaceRow((std::min)(x - mViewX, GetWidth() - 1), y - mViewY);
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
	float GetZoom() const override { return mZoom; }
	int GetVisibleWidth() const override { return std::clamp((int)(mViewWidth / mZoom + 0.0005f), 1, GetWidth()); }
	int GetVisibleHeight() const override { return std::clamp((int)(mViewHeight / mZoom + 0.0005f), 1, GetHeight()); }
	int MaxX() const { return GetWidth() - GetVisibleWidth(); }
	int MaxY() const { return GetHeight() - GetVisibleHeight(); }

	// 缩小到整张地图都可见后，短边居中。原始倍率保留 Mod 指定的视口原点。
	int ViewLeft() const { return mViewX + (mZoom < 1 ? (std::max)(0, (int)((mViewWidth - GetWidth() * mZoom) / 2)) : 0); }
	int ViewTop() const { return mViewY + (mZoom < 1 ? (std::max)(0, (int)((mViewHeight - GetHeight() * mZoom) / 2)) : 0); }
	int WorldX(int x) const { return mCameraX + (int)std::floor((x - ViewLeft()) / mZoom); }
	int WorldY(int y) const { return mCameraY + (int)std::floor((y - ViewTop()) / mZoom); }

	void SetZoom(float zoom, int x, int y) override
	{
		if (!std::isfinite(zoom)) return;
		zoom = std::clamp(zoom, 0.1f, 4.0f);
		if (zoom == mZoom) return;
		x = std::clamp(x, mViewX, mViewX + mViewWidth - 1);
		y = std::clamp(y, mViewY, mViewY + mViewHeight - 1);
		float dx = (x - ViewLeft()) / mZoom, dy = (y - ViewTop()) / mZoom;
		mZoom = zoom;
		SetCamera(mCameraX + (int)std::round(dx - (x - ViewLeft()) / zoom),
			mCameraY + (int)std::round(dy - (y - ViewTop()) / zoom));
	}

	// 原版对象的坐标包含草坪原点。拾取后转为固定的屏幕坐标。
	void BoardToScreen(float& x, float& y) const
	{
		x = ViewLeft() + (x - mViewX - mCameraX) * mZoom;
		y = ViewTop() + (y - mViewY - mCameraY) * mZoom;
	}
	bool InWorldView(int x, int y) const
	{
		// 在非整数倍率下，屏幕最末一个像素可能落在只显示了一部分的世界像素上。
		return x >= mCameraX && y >= mCameraY && x < GetWidth() && y < GetHeight() &&
			x <= WorldX(mViewX + mViewWidth - 1) && y <= WorldY(mViewY + mViewHeight - 1);
	}
	bool Contains(int x, int y) const { return (unsigned)x < (unsigned)GetColumns() && (unsigned)y < mRows.size(); }
	bool InView(int x, int y) const
	{
		return x >= mViewX && y >= mViewY && x < mViewX + mViewWidth && y < mViewY + mViewHeight;
	}
	PlantRowType Row(int y) const { return (unsigned)y < mRows.size() ? mRows[y] : PLANTROW_DIRT; }
	MiniGameTile Tile(int x, int y) const { return mTiles.Read(y * GetColumns() + x); }
	GridSquareType& GroundSlot(int x, int y) { return mTiles.Edit(y * GetColumns() + x).mGround; }
	GridSquareType Ground(int x, int y) const { return Contains(x, y) ? NewTerrainManager::Base(Tile(x, y).mGround) : GRIDSQUARE_NONE; }
	static bool Valid(const MiniGameTile& t)
	{
		return (unsigned)t.mGround < (unsigned)NewTerrainManager::gSquares.Size() && t.mType >= 0 &&
			t.mGroundHeight >= -65536 && t.mGroundHeight <= 65536 &&
			t.mSlopeHeight >= -65536 && t.mSlopeHeight <= 65536;
	}

	static PlantRowType RowForMap(const LawnMapDefinition& d, int theBackground, int y)
	{
		if (d.mPlantRows) return d.mPlantRows[y];
		bool aPool = theBackground == BACKGROUND_3_POOL || theBackground == BACKGROUND_4_FOG;
		return aPool && (y == 2 || y == 3) ? PLANTROW_POOL : PLANTROW_NORMAL;
	}

	static GridSquareType GroundForRow(PlantRowType theRow)
	{
		if (theRow == PLANTROW_POOL) return GRIDSQUARE_POOL;
		if (theRow == PLANTROW_DIRT) return GRIDSQUARE_DIRT;
		if (theRow == PLANTROW_HIGH_GROUND) return GRIDSQUARE_HIGH_GROUND;
		return GRIDSQUARE_GRASS;
	}

	bool Build(const LawnMapDefinition& d, int theBackground)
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
		mRowTypes.resize(d.mRows);
		mPicks.assign(d.mRows, {});
		mHasRowFields = false;
		mVisuals.clear();
		mTiles.Reset(d.mRows * d.mColumns);
		mBoard = nullptr;
		mRelief = false;
		mOriginY = 0;
		mLaunchHeights.clear();
		mScreenParticles.clear();
		mWaterTiles = 0;
		mWaterRows = 0;
		mLanes = 0;
		for (int y = 0; y < d.mRows; y++)
		{
			auto aRow = RowForMap(d, theBackground, y);
			if ((unsigned)aRow >= (unsigned)NewTerrainManager::gRows.Size()) return false;
			mRowTypes[y] = aRow;
			if (aRow >= NewTerrainManager::FIRST_ROW) mHasRowFields = true;
			aRow = NewTerrainManager::Base(aRow);
			mRows[y] = aRow;
			mPicks[y].mItem = y;
			if (aRow == PLANTROW_POOL) ++mWaterRows;
			if (aRow != PLANTROW_DIRT) ++mLanes;
			for (int x = 0; x < d.mColumns; x++)
			{
				int i = y * d.mColumns + x;
				auto& t = mTiles.Edit(i);
				if (d.mTiles) t = d.mTiles[i];
				else t.mGround = GroundForRow(aRow);
				if (!Valid(t)) return false;
				if (t.mGroundHeight || t.mSlopeHeight) mRelief = true;
				if (NewTerrainManager::Base(t.mGround) == GRIDSQUARE_POOL) ++mWaterTiles;
			}
		}
		if (!HasLane()) return false;
		if (mRelief) MeasureTerrain();
		mVersion = d.mVersion;
		mViewX = d.mViewX;
		mViewY = d.mViewY;
		mViewWidth = d.mViewWidth;
		mViewHeight = d.mViewHeight;
		mScrollStep = d.mScrollStep;
		mZoom = 1;
		SetCamera(d.mCameraX, d.mCameraY);
		mExtraIce.assign((d.mRows - 1) / MAX_GRID_SIZE_Y, {});
		for (int y = MAX_GRID_SIZE_Y; y < d.mRows; ++y) IceMinX(y) = RightEdge();
		mMowered.assign(d.mRows, -100);
		mFwoosh.assign(d.mRows * 12, REANIMATIONID_NULL);
		mTiles.Store();
		return true;
	}

	// 前六行由 Board 持有。访问额外行不依赖 mBoard，读档时可以先填入，再 Bind。
	int& IceTimer(int y)
	{
		return y < MAX_GRID_SIZE_Y ? mBoard->mIceTimer[y] : ExtraIce(y).mTimer[y % MAX_GRID_SIZE_Y];
	}

	int& IceMinX(int y)
	{
		return y < MAX_GRID_SIZE_Y ? mBoard->mIceMinX[y] : ExtraIce(y).mMinX[y % MAX_GRID_SIZE_Y];
	}

	ParticleSystemID& IceParticle(int y)
	{
		return y < MAX_GRID_SIZE_Y ? mBoard->mIceParticleID[y] : ExtraIce(y).mParticle[y % MAX_GRID_SIZE_Y];
	}

	bool HasIceParticles() const
	{
		for (const auto& block : mExtraIce)
			for (auto id : block.mParticle)
				if (id != PARTICLESYSTEMID_NULL) return true;
		return false;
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

	// 读档时一次恢复所有格子后再计算包围盒，避免对大地图逐格重复扫描。
	void RestoreTile(int x, int y, const MiniGameTile& t)
	{
		auto old = Tile(x, y);
		// 读档会遍历全部格子。与初始地形一致的格子仍可共享。
		if (old.mGround == t.mGround && old.mType == t.mType && old.mCanPlant == t.mCanPlant &&
			old.mGroundHeight == t.mGroundHeight && old.mSlopeHeight == t.mSlopeHeight) return;
		mWaterTiles += (NewTerrainManager::Base(t.mGround) == GRIDSQUARE_POOL) - (NewTerrainManager::Base(old.mGround) == GRIDSQUARE_POOL);
		mTiles.Edit(y * GetColumns() + x) = t;
	}

	bool SetTile(int x, int y, const MiniGameTile& t) override
	{
		if (!Contains(x, y) || !Valid(t)) return false;
		const auto& old = Tile(x, y);
		bool changed = Lift(old) != Lift(t) || old.mSlopeHeight != t.mSlopeHeight;
		bool enable = !mRelief && (t.mGroundHeight || t.mSlopeHeight);
		int delta = Lift(old) - Lift(t);
		int slopeDelta = old.mSlopeHeight - t.mSlopeHeight;
		RestoreTile(x, y, t);
		if (enable || (mRelief && changed))
		{
			int origin = mOriginY;
			MeasureTerrain();
			int offset = mOriginY - origin;
			SetCamera(mCameraX, mCameraY + offset);
			MoveObjects(x, y, offset, delta, slopeDelta, enable);
		}
		if (mBoard && x < MAX_GRID_SIZE_X && y < MAX_GRID_SIZE_Y) mBoard->mGridSquareType[x][y] = NewTerrainManager::Base(t.mGround);
		return true;
	}

	// 保存完整 ID，粒子结束后即使原槽位被复用，也不会移动新的场景粒子。
	void PinScreenParticle(TodParticleSystem* system, float x, float y, float offsetX, float offsetY)
	{
		auto id = system->mParticleHolder->mParticleSystems.DataArrayGetID(system);
		mScreenParticles.push_back({ id, x, y, offsetX, offsetY });
		UpdateScreenParticles();
	}

	void SetCamera(int x, int y) override
	{
		mCameraX = std::clamp(x, 0, MaxX());
		mCameraY = std::clamp(y, 0, MaxY());
		UpdateScreenParticles();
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

	bool HasRelief() const { return mRelief; }

	static int Lift(const MiniGameTile& t)
	{
		return !t.mGroundHeight && NewTerrainManager::Base(t.mGround) == GRIDSQUARE_HIGH_GROUND ? HIGH_GROUND_HEIGHT : t.mGroundHeight;
	}

	// 相邻两格各自保留边界高度。不能用下一格左端代替这一格右端。
	int Surface(int col, int row, bool right = false) const
	{
		const auto& t = Tile(col, row);
		int lift = mRelief ? Lift(t) + (right ? t.mSlopeHeight : 0) : 0;
		return mOriginY + mTop[row] + mSlope[col + right] - lift;
	}

	void MeasureTerrain()
	{
		mRelief = true;
		mOriginY = 0;
		int top = INT_MAX, bottom = INT_MIN;
		mMinShift = INT_MAX;
		mMaxShift = INT_MIN;
		for (int y = 0; y < GetRows(); ++y)
			for (int x = 0; x < GetColumns(); ++x)
			{
				int left = Surface(x, y), right = Surface(x, y, true);
				mMinShift = (std::min)(mMinShift, (std::min)(left, right) - mTop[y]);
				mMaxShift = (std::max)(mMaxShift, (std::max)(left, right) - mTop[y]);
				top = (std::min)(top, (std::min)(left, right));
				bottom = (std::max)(bottom, (std::max)(left, right) + mTop[y + 1] - mTop[y]);
			}
		mOriginY = -top;
		mMinShift += mOriginY;
		mMaxShift += mOriginY;
		mRange = bottom - top - mTop.back();
	}

	float GetRowY(float x, int y) const override
	{
		if (!mRelief) return mTop[std::clamp(y, 0, GetRows())] + Slope(x);
		x = std::clamp(x, 0.0f, (float)GetWidth());
		int col = Column((int)x);
		int row = std::clamp(y, 0, GetRows() - 1);
		int left = Surface(col, row), right = Surface(col, row, true);
		float t = (x - mLeft[col]) / (mLeft[col + 1] - mLeft[col]);
		return left + (right - left) * t + (y >= GetRows() ? mTop.back() - mTop[row] : 0);
	}

	// 绘制和点击使用相同的前后顺序。前排遮挡后排时选择前排，裸露的断崖不能种植。
	int SurfaceRow(int x, int y) const
	{
		if (!mRelief) return Index(mTop, y - (int)Slope((float)x));
		int last = (std::min)(GetRows() - 1, Index(mTop, y - mMinShift));
		int first = (std::max)(0, Index(mTop, y - mMaxShift));
		for (int row = last; row >= first; --row)
		{
			int top = (int)GetRowY((float)x, row);
			if (y >= top && y < top + mTop[row + 1] - mTop[row]) return row;
		}
		return -1;
	}

	bool GetCell(int x, int y, MiniGameCell& c) const override
	{
		if (!Contains(x, y)) return false;
		c.mCol = x;
		c.mRow = y;
		c.mX = mLeft[x];
		c.mY = Surface(x, y);
		c.mRightY = Surface(x, y, true);
		c.mWidth = mLeft[x + 1] - c.mX;
		c.mHeight = mTop[y + 1] - mTop[y];
		c.mTile = Tile(x, y);
		return true;
	}

	bool WorldToCell(int x, int y, MiniGameCell& c) const override
	{
		if (x < 0 || x >= GetWidth() || y < 0 || y >= GetHeight()) return false;
		return GetCell(Column(x), SurfaceRow(x, y), c);
	}
	using IMiniGameMap::BoardToScreen;
	Sexy::Rect GetViewRect() const override
	{
		return Sexy::Rect(mViewX, mViewY, mViewWidth, mViewHeight);
	}
	bool ScreenToWorld(int x, int y, int& wx, int& wy) const override
	{
		if (!InView(x, y)) return false;
		int worldX = WorldX(x), worldY = WorldY(y);
		if (worldX < 0 || worldY < 0 || worldX >= GetWidth() || worldY >= GetHeight()) return false;
		wx = worldX;
		wy = worldY;
		return true;
	}
	bool ScreenToCell(int x, int y, MiniGameCell& c) const override
	{
		int wx, wy;
		return ScreenToWorld(x, y, wx, wy) && WorldToCell(wx, wy, c);
	}
	void WorldToScreen(int x, int y, int& sx, int& sy) const override
	{
		sx = ViewLeft() + (int)std::round((x - mCameraX) * mZoom);
		sy = ViewTop() + (int)std::round((y - mCameraY) * mZoom);
	}
	// 发射瞬间的地面高度按原版子弹槽保存。槽被复用时重新填写，读档不依赖内存地址。
	std::vector<int> mLaunchHeights;
	int ShotSlot(const Projectile* shot) const
	{
		if (!mBoard || !mBoard->mProjectiles.mBlock) return -1;
		auto& pool = mBoard->mProjectiles;
		uintptr_t offset = (uintptr_t)shot - (uintptr_t)pool.mBlock;
		auto slot = offset / sizeof(*pool.mBlock);
		return slot < pool.mMaxUsedCount && slot < DATA_ARRAY_MAX_SIZE && offset % sizeof(*pool.mBlock) == 0 ?
			(int)slot : -1;
	}

	void RecordLaunch(const Projectile* shot, int col, int row)
	{
		if (!mRelief || !Contains(col, row)) return;
		int slot = ShotSlot(shot);
		if (slot < 0) return;
		if ((size_t)slot >= mLaunchHeights.size()) mLaunchHeights.resize(slot + 1);
		mLaunchHeights[slot] = Lift(Tile(col, row)) - mSlope[col];
	}

	// 连续斜坡由原版子弹离地距离判断。只有向上的断面才与发射高度比较。
	bool BlocksShot(const Projectile* shot, int toX) const
	{
		int row = shot->mRow;
		if (!mRelief || !Contains(0, row) || shot->mMotionType == MOTION_BACKWARDS ||
			shot->mMotionType == MOTION_HOMING || shot->mMotionType == MOTION_LOBBED) return false;
		switch (shot->mProjectileType)
		{
		case PROJECTILE_PEA: case PROJECTILE_SNOWPEA: case PROJECTILE_FIREBALL:
		case PROJECTILE_STAR: case PROJECTILE_PUFF: break;
		default: return false;
		}
		int slot = ShotSlot(shot);
		int launch = (unsigned)slot < mLaunchHeights.size() ? mLaunchHeights[slot] :
			(shot->mOnHighGround ? HIGH_GROUND_HEIGHT : 0);
		int first = Column(shot->mX - mViewX);
		int last = Column(toX - mViewX);
		// 从上一帧位置扫到弹头，避免窄格或高速子弹穿墙。
		for (int x = first + 1; x <= last; ++x)
		{
			int left = Lift(Tile(x, row));
			auto prev = Tile(x - 1, row);
			if (left > Lift(prev) + prev.mSlopeHeight && left - mSlope[x] > launch) return true;
		}
		return false;
	}

	int LandingY(float x, int y) const
	{
		if (!mRelief || SurfaceRow((int)x, y) >= 0) return y;
		int best = 0, distance = INT_MAX;
		for (int row = 0; row < GetRows(); ++row)
		{
			int top = (int)GetRowY(x, row);
			int onGrass = std::clamp(y, top, top + mTop[row + 1] - mTop[row] - 1);
			int delta = std::abs(onGrass - y);
			if (delta < distance) { distance = delta; best = onGrass; }
		}
		return best;
	}

private:
	// 编辑地形时同步已种下的植物。抬高整张图的原点时，空中的对象也需同步平移。
	void MoveObjects(int col, int row, int offset, int delta, int slopeDelta, bool enable)
	{
		if (!mBoard) return;
		Plant* plant = nullptr;
		while (mBoard->mPlants.IterateNext(plant))
			plant->mY += offset + (plant->mRow == row && plant->mPlantCol == col ? delta : 0);
		LawnMower* mower = nullptr;
		while (mBoard->mLawnMowers.IterateNext(mower))
			mower->mPosY = mViewY + GetRowY(mower->mPosX + 40 - mViewX, mower->mRow) + 23;
		Projectile* shot = nullptr;
		while (mBoard->mProjectiles.IterateNext(shot))
		{
			float x = std::clamp(shot->mPosX - mViewX, 0.0f, (float)GetWidth());
			float change = 0;
			if (shot->mRow == row && Column((int)x) == col)
				change = delta + slopeDelta * ((x - Left(col)) / (Left(col + 1) - Left(col)));
			if (enable)
			{
				// 平地局中首次启用独立高度，补记已经在飞行的子弹。
				int slot = ShotSlot(shot);
				if (slot >= 0)
				{
					if ((size_t)slot >= mLaunchHeights.size()) mLaunchHeights.resize(slot + 1);
					mLaunchHeights[slot] = (shot->mOnHighGround ? HIGH_GROUND_HEIGHT : 0) - (int)Slope(x);
				}
			}
			shot->mPosY += offset;
			shot->mShadowY += offset + change;
			if (shot->mMotionType == MOTION_LOBBED)
			{
				shot->mPosY += change;
				shot->mPosZ -= change;
			}
			else if (shot->mMotionType == MOTION_FLOAT_OVER) shot->mPosY += change;
			shot->mY = (int)(shot->mPosY + shot->mPosZ);
		}
		if (!offset) return;
		Zombie* zombie = nullptr;
		while (mBoard->mZombies.IterateNext(zombie))
		{
			zombie->mY += offset;
			zombie->mPosY += offset;
		}
		Coin* coin = nullptr;
		while (mBoard->mCoins.IterateNext(coin))
		{
			if (coin->mIsBeingCollected) continue;
			coin->mY += offset;
			coin->mPosY += offset;
			coin->mGroundY += offset;
		}
	}

	int mRange = 0;
};
