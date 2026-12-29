#pragma once
#include "LawnMapDefinition.h"
#include "../../PVZ/Lawn/CursorObject.h"

class IMiniGameMap;

// mX/mY 是相对 Board 控件的鼠标位置，mBoardX/mBoardY 可传给原版场地对象。
// mCell 在 mOnLawn 为 true 时有效。自定义地图沿用 IMiniGameMap 的世界坐标。
struct CursorContext
{
	Board* mBoard = nullptr;
	CursorObject* mCursor = nullptr;
	IMiniGameMap* mMap = nullptr;
	int mX = 0;
	int mY = 0;
	int mBoardX = 0;
	int mBoardY = 0;
	bool mOnLawn = false;
	MiniGameCell mCell;
};
