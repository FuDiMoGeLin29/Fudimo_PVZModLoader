#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/ZenGarden.h"
#include "../PVZ/Lawn/PlayerInfo.h"

/// <summary>
/// 定义可在禅境花园中切换的庭院。
/// </summary>
/// <remarks>庭院具有独立的 GardenType，沿用原版盆栽、搬运、施肥和生长流程。</remarks>
class INewZenGarden : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此禅境花园类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 选择本庭院继承的原版花园规则。
	/// </summary>
	/// <returns>温室、蘑菇园或水族馆对应的 GardenType，默认使用 GARDEN_MAIN。</returns>
	/// <remarks>手推车只用于临时存放盆栽，不能作为基础花园。</remarks>
	virtual GardenType GetBaseType() { return GARDEN_MAIN; }
	/// <summary>
	/// 指定可摆放盆栽的位置。
	/// </summary>
	/// <param name="theCount">输出数组中的位置数量。</param>
	/// <returns>注册时复制的位置数组。返回 nullptr 且数量为 0 时沿用基础花园布局。</returns>
	/// <remarks>逻辑坐标必须在 9×6 范围内且不能重复。</remarks>
	virtual const SpecialGridPlacement* GetPlacements(int& theCount) { theCount = 0; return nullptr; }
	/// <summary>
	/// 判断当前玩家能否进入此庭院。
	/// </summary>
	/// <param name="thePlayer">当前玩家档案。</param>
	/// <returns>允许进入返回 true，禁止进入返回 false。</returns>
	virtual bool CanEnter(PlayerInfo* thePlayer) { return true; }
	/// <summary>
	/// 决定是否允许在指定位置摆放盆栽。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	/// <param name="theGridX">从 0 开始的格子列号。</param>
	/// <param name="theGridY">从 0 开始的格子行号。</param>
	/// <param name="theSeed">准备放入的植物类型。</param>
	/// <returns>返回 false 禁止摆放，返回 true 继续其余检查。</returns>
	virtual bool CanPlantAt(ZenGarden* theGarden, int theGridX, int theGridY, SeedType theSeed) { return true; }
	/// <summary>
	/// 进入此庭院时初始化花园状态。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	virtual void Initialize(ZenGarden* theGarden) {}
	/// <summary>
	/// 更新本庭院的附加逻辑。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	virtual void Update(ZenGarden* theGarden) {}
	/// <summary>
	/// 绘制当前庭院的背景。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 替换整个底图，返回 false 使用基础花园背景。</returns>
	virtual bool DrawBackdrop(ZenGarden* theGarden, Sexy::Graphics* g) { return false; }
	/// <summary>
	/// 离开此庭院时清理临时状态。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	virtual void Leave(ZenGarden* theGarden) {}
};
