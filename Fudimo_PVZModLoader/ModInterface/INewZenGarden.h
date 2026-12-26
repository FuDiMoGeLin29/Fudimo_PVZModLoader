#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/ZenGarden.h"
#include "../PVZ/Lawn/PlayerInfo.h"

// 庭院使用独立 GardenType，沿用原版盆栽、搬运、施肥和生长流程。
class INewZenGarden : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 可选温室、蘑菇园或水族馆。手推车只是临时存放位置。
	virtual GardenType GetBaseType() { return GARDEN_MAIN; }
	// 返回 nullptr 且数量为 0 时沿用基础花园。注册时复制。逻辑坐标在 9×6 内且不可重复。
	virtual const SpecialGridPlacement* GetPlacements(int& theCount) { theCount = 0; return nullptr; }
	virtual bool CanEnter(PlayerInfo* thePlayer) { return true; }
	virtual bool CanPlantAt(ZenGarden* theGarden, int theGridX, int theGridY, SeedType theSeed) { return true; }
	virtual void Initialize(ZenGarden* theGarden) {}
	virtual void Update(ZenGarden* theGarden) {}
	// 返回 true 替换原版底图，返回 false 使用基础花园的背景。
	virtual bool DrawBackdrop(ZenGarden* theGarden, Sexy::Graphics* g) { return false; }
	virtual void Leave(ZenGarden* theGarden) {}
};
