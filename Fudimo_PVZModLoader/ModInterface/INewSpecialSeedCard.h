#pragma once
#include "Internal/ModInterface.h"
#include "Internal/NewSpecialSeedCardDefinition.h"

class Board;

/// <summary>
/// 定义可加入选卡列表并自定义使用效果的特殊卡牌。
/// </summary>
class INewSpecialSeedCard : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 2;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 2。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 提供特殊卡牌的定义数据。
	/// </summary>
	/// <returns>用于生成卡面及计算费用、冷却的定义。</returns>
	virtual NewSpecialSeedCardDefinition GetCardDef() = 0;
	/// <summary>
	/// 在玩家对指定格子使用特殊卡牌时执行效果。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theGridX">从 0 开始的格子列号。</param>
	/// <param name="theGridY">从 0 开始的格子行号。</param>
	/// <returns>返回 true 确认使用并处理冷却或移除卡片，返回 false 撤销本次扣费。</returns>
	/// <remarks>请自行处理特殊效果。框架只退还本次扣除的阳光。</remarks>
	virtual bool OnPlanting(Board* theBoard, int theGridX, int theGridY) { return false; };
	/// <summary>
	/// 控制是否把此类型加入选卡列表。
	/// </summary>
	/// <returns>返回 true 时列入候选卡，返回 false 时隐藏。</returns>
	virtual bool IsShowInSeedPacket() { return true; };
	/// <summary>
	/// 提供此特殊卡牌类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，返回 nullptr 时按同类对象的注册顺序识别。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() { return nullptr; }
};
