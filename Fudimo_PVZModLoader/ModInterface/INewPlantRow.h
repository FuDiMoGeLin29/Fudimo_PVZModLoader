#pragma once
#include "Internal/ModInterface.h"
#include "Internal/LawnMapDefinition.h"

class INewPlantRow : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	int GetVTableVersion() override { return VTableVersion; }
	virtual const char* GetTypeId() = 0;
	// 供出怪、小推车、水池与原版植物判断使用。
	virtual PlantRowType GetBaseType() { return PLANTROW_NORMAL; }
	virtual bool CanPlantAt(Board* theBoard, int theCol, int theRow, SeedType theSeed) { return true; }
	virtual void Update(Board* theBoard, int theRow) {}
	// 每行只调用一次，theFirstCell 给出行首位置、行高和坡度。
	virtual void Draw(Board* theBoard, const MiniGameCell& theFirstCell, Sexy::Graphics* g) {}
};
