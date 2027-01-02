#pragma once
#include "LawnMapDefinition.h"
#include "../../PVZ/Lawn/CursorObject.h"

class IMiniGameMap;

/// <summary>
/// 提供当前光标在界面和场地中的位置，以及命中的格子。
/// </summary>
/// <remarks>mBoardX 和 mBoardY 可以传给原版场地对象。自定义地图沿用 IMiniGameMap 的世界坐标。</remarks>
struct CursorContext
{
	/// <summary>当前关卡场地。</summary>
	Board* mBoard = nullptr;
	/// <summary>正在处理的游戏光标对象。</summary>
	CursorObject* mCursor = nullptr;
	/// <summary>当前自定义地图接口，未使用自定义地图时为 nullptr。</summary>
	IMiniGameMap* mMap = nullptr;
	/// <summary>鼠标相对 Board 控件的横坐标。</summary>
	int mX = 0;
	/// <summary>鼠标相对 Board 控件的纵坐标。</summary>
	int mY = 0;
	/// <summary>转换到场地坐标系后的横坐标。</summary>
	int mBoardX = 0;
	/// <summary>转换到场地坐标系后的纵坐标。</summary>
	int mBoardY = 0;
	/// <summary>鼠标当前是否指向有效的草坪格子。</summary>
	bool mOnLawn = false;
	/// <summary>鼠标命中的格子，仅在 mOnLawn 为 true 时有效。</summary>
	MiniGameCell mCell;
};
