#pragma once
#include "IObjectSave.h"

class Board;

// 以 ModId 和存档项名称配对，适用于原版及新增关卡。读取时 Board 和地图已恢复。
class IBoardSave : public IObjectSave<Board>
{
public:
	// 未启用的玩法可以不写入本局存档。没有任一项需要保存时不添加扩展块。
	virtual bool ShouldSave(Board* theBoard) { return true; }
};
