#pragma once
#include "../PVZ/Board.h"

struct MiniGameTile
{
	int mType = 0;	//关卡内自定义类型，由 Mod 指定固定编号
	GridSquareType mGround = GRIDSQUARE_GRASS;
	bool mCanPlant = true;
};

// 返回的数组至少保持到 RegisterNewMiniGame 返回。加载器会复制内容，空指针使用默认值。
struct MiniGameMapDefinition
{
	int mColumns = 9;
	int mRows = 5;
	const int* mColumnWidths = nullptr;	//每列宽度，默认 80
	const int* mRowHeights = nullptr;	//每行高度，泳池和屋顶默认 85，其他默认 100
	const int* mElevation = nullptr;		//从左至右共 mColumns + 1 个高度，正数向上，相邻点间线性插值
	const MiniGameTile* mTiles = nullptr;	//按 y * mColumns + x 排列
	const PlantRowType* mPlantRows = nullptr;
	int mViewX = 40;
	int mViewY = 80;
	int mViewWidth = 720;
	int mViewHeight = 500;
	int mCameraX = 0;
	int mCameraY = 0;
	int mScrollStep = 40;	//方向键每次移动的像素，0 关闭
	int mVersion = 1;	//修改不兼容的地图布局时递增
};

struct MiniGameCell
{
	int mCol = -1;
	int mRow = -1;
	int mX = 0;			//格子左上角的世界坐标
	int mY = 0;
	int mWidth = 0;
	int mHeight = 0;
	int mRightY = 0;	//右上角的世界纵坐标，绘制斜坡时使用
	MiniGameTile mTile;
};

// 世界原点位于地图包围盒左上角。所有行列从 0 开始，越界返回 false。
class IMiniGameMap
{
public:
	virtual int GetColumns() const = 0;
	virtual int GetRows() const = 0;
	virtual int GetWidth() const = 0;
	virtual int GetHeight() const = 0;
	virtual int GetCameraX() const = 0;
	virtual int GetCameraY() const = 0;
	virtual void SetCamera(int theX, int theY) = 0;
	virtual bool GetCell(int theCol, int theRow, MiniGameCell& theCell) const = 0;
	virtual bool WorldToCell(int theX, int theY, MiniGameCell& theCell) const = 0;
	virtual bool ScreenToCell(int theX, int theY, MiniGameCell& theCell) const = 0;
	virtual void WorldToScreen(int theX, int theY, int& theScreenX, int& theScreenY) const = 0;
	virtual float GetRowY(float theWorldX, int theRow) const = 0;
	virtual bool SetTile(int theCol, int theRow, const MiniGameTile& theTile) = 0;
};
