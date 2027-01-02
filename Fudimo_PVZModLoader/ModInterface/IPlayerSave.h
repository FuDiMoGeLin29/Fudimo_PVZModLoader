#pragma once
#include "IObjectSave.h"

class PlayerInfo;

/// <summary>
/// 按玩家保存跨关卡进度。
/// </summary>
/// <remarks>以 PlayerInfo::mId、ModId 和存档项名称区分数据。玩家显示名称可能改变，指针也可能指向正在创建或删除的玩家。</remarks>
class IPlayerSave : public IObjectSave<PlayerInfo>
{
public:
	/// <summary>
	/// 在新建玩家、读取数据前或删除玩家时重置对应状态。
	/// </summary>
	/// <param name="thePlayer">本次操作对应的玩家，请勿长期保存指针。</param>
	/// <param name="theExtra">可访问该玩家附加数据的接口。</param>
	virtual void ResetData(PlayerInfo* thePlayer, IExtraClass* theExtra) = 0;
	/// <summary>
	/// 决定本次是否更新玩家的存档项。
	/// </summary>
	/// <param name="thePlayer">当前玩家档案。</param>
	/// <returns>返回 true 写入当前状态，返回 false 保留上次保存的内容。</returns>
	virtual bool ShouldSave(PlayerInfo* thePlayer) { return true; }
	/// <summary>
	/// 在存档格式版本不匹配时尝试导入旧数据。
	/// </summary>
	/// <param name="theVersion">存档中记录的格式版本。</param>
	/// <param name="theData">本次回调可读取的旧版本数据。</param>
	/// <param name="theSize">数据长度，单位为字节。</param>
	/// <param name="thePlayer">当前玩家档案。</param>
	/// <param name="theExtra">用于写回玩家附加数据的接口。</param>
	/// <returns>成功导入返回 true，下次按当前版本保存。返回 false 表示未能转换。</returns>
	virtual bool ReadOldVersion(int theVersion, uint8_t* theData, int theSize, PlayerInfo* thePlayer, IExtraClass* theExtra) { return false; }
};
