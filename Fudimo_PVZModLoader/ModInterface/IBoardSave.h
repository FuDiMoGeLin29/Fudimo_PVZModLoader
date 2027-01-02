#pragma once
#include "IObjectSave.h"

class Board;

/// <summary>
/// 按 ModId 和存档项名称为场地保存附加数据。
/// </summary>
/// <remarks>适用于原版和新增关卡，读取时 Board 和地图均已恢复。</remarks>
class IBoardSave : public IObjectSave<Board>
{
public:
	/// <summary>
	/// 判断本局是否应写入此场地存档项。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>返回 true 继续保存，返回 false 跳过此项。</returns>
	/// <remarks>所有场地存档项均跳过时不写入该扩展块。</remarks>
	virtual bool ShouldSave(Board* theBoard) { return true; }
};
