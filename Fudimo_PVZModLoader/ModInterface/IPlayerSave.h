#pragma once
#include "IObjectSave.h"

class PlayerInfo;

// 跨关卡的玩家数据。以 PlayerInfo::mId、ModId 和注册名称区分，不能把显示名称当作永久标识。
// 按 mId 保存各玩家的状态。回调中的 PlayerInfo 可能是正在创建或删除的玩家。
class IPlayerSave : public IObjectSave<PlayerInfo>
{
public:
	// 新建、读取前、删除时调用。不要长期保存 PlayerInfo 指针。
	virtual void ResetData(PlayerInfo* thePlayer, IExtraClass* theExtra) = 0;
	// 返回 false 时保留上次保存的内容。尚未使用的功能可避免创建存档项。
	virtual bool ShouldSave(PlayerInfo* thePlayer) { return true; }
	// 版本不同才调用。返回 true 表示已导入旧数据，下一次用当前版本写出。
	virtual bool ReadOldVersion(int theVersion, uint8_t* theData, int theSize, PlayerInfo* thePlayer, IExtraClass* theExtra) { return false; }
};
