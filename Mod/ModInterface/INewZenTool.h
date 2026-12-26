#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/GridItem.h"

class Plant;
class ZenGarden;

// 注册后用 ZenGarden::UseZenTool 在指定盆栽上创建 GRIDITEM_ZEN_TOOL。
// 也可在自己的光标、花园按钮或商店事件中调用。消耗品数量由注册工具的 Mod 决定。
class INewZenTool : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 对原版需求可模拟普通水壶、肥料、杀虫剂或留声机。NORMAL 表示不代替原版工具。
	virtual GridItemState GetBaseTool() { return GRIDITEM_STATE_NORMAL; }
	virtual bool CanUseOn(ZenGarden* theGarden, Plant* thePlant) { return true; }
	virtual void Initialize(GridItem* theTool, Plant* thePlant) {}
	// 返回 true 后在目标位置调用 DoFeedingTool 并回收工具。mGridItemCounter 是已过帧数。
	virtual bool Update(GridItem* theTool) { return true; }
	// 已有的 mGridItemReanimID 由原版绘制，此处只需画额外内容。
	virtual void Draw(GridItem* theTool, Sexy::Graphics* g) {}
	// 只在结算时调用。返回 true 继续匹配原版需求或 INewPottedPlantNeed::AcceptTool。
	virtual bool Apply(ZenGarden* theGarden, Plant* thePlant) { return true; }
};
