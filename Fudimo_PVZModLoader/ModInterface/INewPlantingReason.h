#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Board.h"

/// <summary>
/// 为普通植物和特殊卡牌增加可解释的种植限制。
/// </summary>
/// <remarks>先判断地图、关卡和场地事件的限制。第一个拒绝种植的自定义原因会成为 Board::CanPlantAt 的返回值。</remarks>
class INewPlantingReason : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此种植限制类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 判断本次种植是否受当前规则限制。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theGridX">从 0 开始的格子列号。</param>
	/// <param name="theGridY">从 0 开始的格子行号。</param>
	/// <param name="theSeedType">本次尝试种植的植物或特殊卡牌类型。</param>
	/// <returns>返回 true 拒绝种植并采用本原因，返回 false 检查下一条规则。</returns>
	/// <remarks>种植预览和 AI 都可能多次查询，请把提示和消耗等操作留给实际交互。</remarks>
	virtual bool IsBlocked(Board* theBoard, int theGridX, int theGridY, SeedType theSeedType) = 0;
	/// <summary>
	/// 玩家实际尝试种植且被本规则拒绝时给出反馈。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theGridX">从 0 开始的格子列号。</param>
	/// <param name="theGridY">从 0 开始的格子行号。</param>
	/// <param name="theSeedType">本次尝试种植的植物或特殊卡牌类型。</param>
	/// <remarks>可以在这里调用 Board::DisplayAdvice 提示玩家。</remarks>
	virtual void OnRejected(Board* theBoard, int theGridX, int theGridY, SeedType theSeedType) {}
};
