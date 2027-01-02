#pragma once
#include "Internal/ModInterface.h"
#include "Internal/BackgroundSettings.h"
#include "IMiniGameMap.h"

namespace Sexy { class Image; }

class INewBackground : public ModInterface
{
private:
	constexpr static int VTableVersion = 7;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }

	// 绘制时才取图。可以返回 RegisterNewImage 或 RegisterNewImageFromFilename 回填的指针。
	// 未提供图片时返回 nullptr。DrawMapBackdrop 未接管时使用原版底图。
	virtual Sexy::Image* GetImage() = 0;
	// 原版 1400×600 的关卡背景从 (-220, 0) 开始绘制。
	virtual int GetOffsetX() { return -220; }
	virtual int GetOffsetY() { return 0; }
	// 在本 Mod 的背景中保持唯一、固定。未指定时按本 Mod 内的注册顺序存读档。
	virtual const char* GetTypeId() { return nullptr; }

	// 注册时调用一次。自定义地图未指定的行类型、行高和坡度也由 mTerrain 决定。
	virtual void GetBackgroundSettings(BackgroundSettings& theSettings) {}

	// 使用和 INewMiniGame 相同的地图定义。数组保持有效至 RegisterNewBackground 返回。
	// 关卡 GetMapDefinition 返回 true 时采用完整的关卡地图，不再使用背景地图。
	virtual bool GetMapDefinition(LawnMapDefinition& theMap) { return false; }
	// 仅在沿用背景地图时调用。g 已按镜头平移，使用世界坐标。
	virtual void DrawMap(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}

	// 第 5 版。在原版选取底图之前调用，使用与 DrawMap 相同的世界坐标。
	// 画完整张底图后返回 true，跳过原版底图。返回 false 时继续选图。
	// 局部装饰仍用 DrawMap，它在底图和原版场景效果之后调用。
	virtual bool DrawMapBackdrop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }

	// 第 6 版。僵尸进家时，Bottom 绘制门内背景，Top 在原版遮罩层绘制门框或墙面。
	// 有地图时用 DrawMap 的世界坐标，镜头变换已应用。无地图时 theMap 为空，使用 Board 坐标。
	// 新增背景默认两层都不画。需要原版效果时可在对应回调中调用 Board 的同名函数。
	virtual void DrawHouseDoorBottom(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}
	virtual void DrawHouseDoorTop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}

	// 第 7 版。新开关卡时背景先配置场景，随后小游戏的 Initialize 可以覆盖。
	// 可调用 Board::SetPoolEffectType 和 SetCutSceneType。读档时直接恢复已保存的选择。
	virtual void Initialize(Board* theBoard) {}
};
