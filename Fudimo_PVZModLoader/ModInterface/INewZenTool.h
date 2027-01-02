#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/GridItem.h"

class Plant;
class ZenGarden;

/// <summary>
/// 定义用于照料盆栽的花园工具。
/// </summary>
/// <remarks>通过 ZenGarden::UseZenTool 在目标盆栽上创建 GRIDITEM_ZEN_TOOL。工具库存和消耗由 Mod 管理。</remarks>
class INewZenTool : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此花园工具类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 指定此工具可代替的原版照料工具。
	/// </summary>
	/// <returns>水壶、肥料、杀虫剂或留声机对应的状态。返回 GRIDITEM_STATE_NORMAL 表示不代替原版工具。</returns>
	virtual GridItemState GetBaseTool() { return GRIDITEM_STATE_NORMAL; }
	/// <summary>
	/// 检查工具能否用于指定盆栽。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	/// <param name="thePlant">准备照料的植物。</param>
	/// <returns>返回 true 允许使用，返回 false 拒绝。</returns>
	virtual bool CanUseOn(ZenGarden* theGarden, Plant* thePlant) { return true; }
	/// <summary>
	/// 在目标植物上创建工具后初始化本次效果。
	/// </summary>
	/// <param name="theTool">代表本次工具操作的场地物品。</param>
	/// <param name="thePlant">本次照料的植物。</param>
	virtual void Initialize(GridItem* theTool, Plant* thePlant) {}
	/// <summary>
	/// 推进工具的使用动画。
	/// </summary>
	/// <param name="theTool">代表本次工具操作的场地物品。</param>
	/// <returns>返回 true 在目标位置调用 DoFeedingTool 并回收工具，返回 false 继续更新。</returns>
	/// <remarks>mGridItemCounter 记录已过帧数。</remarks>
	virtual bool Update(GridItem* theTool) { return true; }
	/// <summary>
	/// 在原版工具动画之外追加绘制。
	/// </summary>
	/// <param name="theTool">代表本次工具操作的场地物品。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>mGridItemReanimID 指向的动画由游戏绘制，请勿重复绘制。</remarks>
	virtual void Draw(GridItem* theTool, Sexy::Graphics* g) {}
	/// <summary>
	/// 在工具效果结算时应用自定义行为。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	/// <param name="thePlant">应用工具效果的植物。</param>
	/// <returns>返回 true 继续匹配原版需求或调用自定义需求的 AcceptTool，返回 false 结束匹配。</returns>
	virtual bool Apply(ZenGarden* theGarden, Plant* thePlant) { return true; }
};
