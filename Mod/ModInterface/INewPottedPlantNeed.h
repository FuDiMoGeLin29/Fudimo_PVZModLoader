#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/PlayerInfo.h"
#include "../PVZ/Lawn/GridItem.h"

class ZenGarden;
class Plant;

// 赋给 PottedPlant::mPlantNeed 后持续保留，直到满足需求或由 Mod 更换，不参与原版每日随机覆盖。
class INewPottedPlantNeed : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual bool IsActive(PottedPlant* thePot) { return true; }
	// 原版已绘制气泡。theX 和 theY 为建议的图标左上角。
	virtual void DrawIcon(Sexy::Graphics* g, int theX, int theY) = 0;
	// 工具动画完成，返回 true 继续原版 PlantFulfillNeed。也可由 Mod 主动调用该原版函数。
	virtual bool AcceptTool(ZenGarden* theGarden, Plant* thePlant, GridItemState theTool) { return false; }
	// 原版清空需求、记录满足时间和发放奖励之前调用一次。
	virtual void OnFulfilled(ZenGarden* theGarden, Plant* thePlant, PottedPlant* thePot) {}
};
