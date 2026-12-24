#pragma once
#include "Internal/ModInterface.h"
#include "Internal/BackgroundSettings.h"
#include "IMiniGameMap.h"

namespace Sexy { class Image; }

class INewBackground : public ModInterface
{
private:
	constexpr static int VTableVersion = 4;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }

	// 绘制时才取图。可以返回 RegisterNewImage 或 RegisterNewImageFromFilename 回填的指针。
	// 尚未加载时返回 nullptr，使用所选地形的原版底图。
	virtual Sexy::Image* GetImage() = 0;
	// 原版 1400×600 的关卡背景从 (-220, 0) 开始绘制。
	virtual int GetOffsetX() { return -220; }
	virtual int GetOffsetY() { return 0; }
	// 在本 Mod 的背景中保持唯一、固定。未指定时按本 Mod 内的注册顺序存读档。
	virtual const char* GetTypeId() { return nullptr; }

	// 注册时调用一次。自定义地图未指定的行类型、行高和坡度也由 mTerrain 决定。
	virtual void GetBackgroundSettings(BackgroundSettings& theSettings) {}

	// 使用和 INewMiniGame 相同的地图定义。数组保持有效至 RegisterBackground 返回。
	// 关卡 GetMapDefinition 返回 true 时采用完整的关卡地图，不再使用背景地图。
	virtual bool GetMapDefinition(LawnMapDefinition& theMap) { return false; }
	// 仅在沿用背景地图时调用。g 已按镜头平移，使用世界坐标。
	virtual void DrawMap(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}
};
