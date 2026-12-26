#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Plant.h"

// 吸附物保存在 Plant::mMagnetItems 中，飞向磁力菇和充能结束清空均由原版处理。
class INewMagnetItem : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void Initialize(Plant* thePlant, MagnetItem* theItem, Zombie* theSource) {}
	virtual void Update(Plant* thePlant, MagnetItem* theItem) {}
	// 画布原点位于植物，mPosX、mPosY 为场地坐标。
	virtual void Draw(Plant* thePlant, MagnetItem* theItem, Sexy::Graphics* g) = 0;
};
