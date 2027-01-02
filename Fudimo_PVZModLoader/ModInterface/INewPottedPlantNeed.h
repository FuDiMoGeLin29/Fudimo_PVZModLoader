#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/PlayerInfo.h"
#include "../PVZ/Lawn/GridItem.h"

class ZenGarden;
class Plant;

/// <summary>
/// 定义盆栽的持续需求。
/// </summary>
/// <remarks>写入 PottedPlant::mPlantNeed 后保留至满足或被 Mod 替换，不参与原版每日随机覆盖。</remarks>
class INewPottedPlantNeed : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此盆栽需求类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 判断当前盆栽的这项需求是否生效。
	/// </summary>
	/// <param name="thePot">正在处理的盆栽数据。</param>
	/// <returns>需求生效时返回 true。</returns>
	virtual bool IsActive(PottedPlant* thePot) { return true; }
	/// <summary>
	/// 在原版绘制的需求气泡中显示自定义图标。
	/// </summary>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <param name="theX">建议的图标左上角横坐标。</param>
	/// <param name="theY">建议的图标左上角纵坐标。</param>
	virtual void DrawIcon(Sexy::Graphics* g, int theX, int theY) = 0;
	/// <summary>
	/// 在工具动画完成后检查能否满足此需求。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	/// <param name="thePlant">正在照料的植物。</param>
	/// <param name="theTool">工具对应的 GridItemState。</param>
	/// <returns>返回 true 继续原版 PlantFulfillNeed，返回 false 保留当前需求。</returns>
	virtual bool AcceptTool(ZenGarden* theGarden, Plant* thePlant, GridItemState theTool) { return false; }
	/// <summary>
	/// 在原版清空需求、记录时间和发放奖励之前处理一次满足事件。
	/// </summary>
	/// <param name="theGarden">当前禅境花园。</param>
	/// <param name="thePlant">需求已满足的植物。</param>
	/// <param name="thePot">正在处理的盆栽数据。</param>
	virtual void OnFulfilled(ZenGarden* theGarden, Plant* thePlant, PottedPlant* thePot) {}
};
