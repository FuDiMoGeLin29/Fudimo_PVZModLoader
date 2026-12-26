#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Board.h"

// 对普通植物和特殊卡都生效。先处理地图、关卡和关卡事件的限制，再依次检查新增原因。
class INewPlantingReason : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 第一个返回 true 的原因将成为 Board::CanPlantAt 的返回值。预览和 AI 也会多次查询。
	virtual bool IsBlocked(Board* theBoard, int theGridX, int theGridY, SeedType theSeedType) = 0;
	// 玩家实际尝试种植并被此原因拒绝时调用，可用 Board::DisplayAdvice 给出提示。
	virtual void OnRejected(Board* theBoard, int theGridX, int theGridY, SeedType theSeedType) {}
};
