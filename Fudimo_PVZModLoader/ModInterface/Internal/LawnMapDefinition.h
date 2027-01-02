#pragma once
#include "../../PVZ/Lawn/Board.h"

struct MiniGameTile
{
	int mType = 0;	//关卡内自定义类型，由 Mod 指定固定编号
	GridSquareType mGround = GRIDSQUARE_GRASS;
	bool mCanPlant = true;
	int mGroundHeight = 0;	//相对整列坡面的左端高度，单位为像素，正数向上。原版高地填 0 时沿用 30
	int mSlopeHeight = 0;	//右端相对左端再抬高的像素数，负数为下坡。与相邻格高度不连续时形成台阶
};

// 数组至少保持到对应的 RegisterNewMiniGame 或 RegisterNewBackground 返回。加载器会复制内容，空指针使用默认值。
struct LawnMapDefinition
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
