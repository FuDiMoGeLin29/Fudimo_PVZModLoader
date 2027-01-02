#pragma once
#include "../../PVZ/Lawn/Board.h"

/// <summary>
/// 描述单个格子的地形、种植权限和局部高度。
/// </summary>
struct MiniGameTile
{
	/// <summary>供关卡自行解释的非负标记，可在同一地形上区分多种玩法。</summary>
	int mType = 0;
	/// <summary>原版地形或 RegisterNewGridSquare 返回的类型，默认是草地。</summary>
	GridSquareType mGround = GRIDSQUARE_GRASS;
	/// <summary>此格是否允许种植。设为 true 时仍需通过其他种植检查。</summary>
	bool mCanPlant = true;
	/// <summary>相对整列坡面的左端高度，单位为像素，正数向上。原版高地填 0 时沿用 30 像素。</summary>
	int mGroundHeight = 0;
	/// <summary>本格右端相对左端额外抬升的像素数，负数表示下坡。相邻格边界高度不连续时形成台阶。</summary>
	int mSlopeHeight = 0;
};

/// <summary>
/// 定义背景或小游戏使用的地图布局、地形和镜头。
/// </summary>
/// <remarks>
/// 数组保持有效至 RegisterNewMiniGame 或 RegisterNewBackground 返回。加载器会复制内容，传 nullptr 使用默认值。
/// 行列数均须为正数，总格数最多为 65536，视口必须位于 800 × 600 的游戏界面内。
/// </remarks>
struct LawnMapDefinition
{
	/// <summary>从左到右的总列数。</summary>
	int mColumns = 9;
	/// <summary>从上到下的总行数。</summary>
	int mRows = 5;
	/// <summary>包含 mColumns 项的列宽数组，每列 1 到 4096 像素，默认 80 像素。</summary>
	const int* mColumnWidths = nullptr;
	/// <summary>包含 mRows 项的行高数组，每行 1 到 4096 像素。泳池和屋顶默认 85 像素，其余默认 100 像素。</summary>
	const int* mRowHeights = nullptr;
	/// <summary>从左到右的 mColumns + 1 个列边界高度，单位为像素，正数向上。相邻边界之间线性插值。</summary>
	/// <remarks>各行共用此坡面，单格的额外起伏用 MiniGameTile::mGroundHeight 和 mSlopeHeight 设置。</remarks>
	const int* mElevation = nullptr;
	/// <summary>共 mRows × mColumns 个格子，按行排列，格子 (x, y) 的下标为 y * mColumns + x。留空时从行类型推导地形。</summary>
	const MiniGameTile* mTiles = nullptr;
	/// <summary>从上到下的 mRows 个行类型，支持注册的新行类型。留空时根据背景设置水路。</summary>
	const PlantRowType* mPlantRows = nullptr;
	/// <summary>地图视口左上角在界面中的横坐标。</summary>
	int mViewX = 40;
	/// <summary>地图视口左上角在界面中的纵坐标。</summary>
	int mViewY = 80;
	/// <summary>地图视口宽度，单位为像素。</summary>
	int mViewWidth = 720;
	/// <summary>地图视口高度，单位为像素。</summary>
	int mViewHeight = 500;
	/// <summary>初始镜头相对地图左边界的偏移，自动限制在可滚动范围内。</summary>
	int mCameraX = 0;
	/// <summary>初始镜头相对地图上边界的偏移，自动限制在可滚动范围内。</summary>
	int mCameraY = 0;
	/// <summary>方向键每次移动的像素数，取值 0 到 4096，0 关闭方向键滚动。</summary>
	int mScrollStep = 40;
	/// <summary>用于读档校验的地图版本，从 1 开始。布局变更与旧存档不兼容时递增。</summary>
	int mVersion = 1;
};

/// <summary>
/// 查询格子后得到的位置、尺寸和实际地形。
/// </summary>
struct MiniGameCell
{
	/// <summary>列号，从 0 开始，-1 表示尚未指定。</summary>
	int mCol = -1;
	/// <summary>行号，从 0 开始，-1 表示尚未指定。</summary>
	int mRow = -1;
	/// <summary>格子左上角的世界横坐标。</summary>
	int mX = 0;
	/// <summary>格子左上角的世界纵坐标。</summary>
	int mY = 0;
	/// <summary>格子宽度，单位为像素。</summary>
	int mWidth = 0;
	/// <summary>格子高度，单位为像素。</summary>
	int mHeight = 0;
	/// <summary>格子右上角的世界纵坐标，可与 mY 一起用于绘制斜坡。</summary>
	int mRightY = 0;
	/// <summary>该格子的地形、局部高度及种植权限。</summary>
	MiniGameTile mTile;
};
