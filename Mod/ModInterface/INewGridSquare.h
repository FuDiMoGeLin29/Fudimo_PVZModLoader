#pragma once
#include "Internal/ModInterface.h"
#include "Internal/LawnMapDefinition.h"

// mGround 传注册返回值，mType 仍是关卡自用的标记。底层水池、高地等逻辑由基础地形决定。
class INewGridSquare : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	int GetVTableVersion() override { return VTableVersion; }
	virtual const char* GetTypeId() = 0;
	virtual GridSquareType GetBaseType() { return GRIDSQUARE_GRASS; }
	virtual bool CanPlantAt(Board* theBoard, int theCol, int theRow, SeedType theSeed) { return true; }
	virtual void Update(Board* theBoard, int theCol, int theRow) {}
	// 原版地图使用 Board 坐标，自定义地图使用和 DrawMap 相同的世界坐标。镜头变换由框架处理。
	virtual void Draw(Board* theBoard, const MiniGameCell& theCell, Sexy::Graphics* g) {}
};
