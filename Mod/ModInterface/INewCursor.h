#pragma once
#include "Internal/ModInterface.h"
#include "Internal/CursorContext.h"

// 战场道具光标，和铲子一样由 CursorObject 持有。对象由 Mod 保管，直到游戏退出。
class INewCursor : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	int GetVTableVersion() override { return VTableVersion; }

	// 在本 Mod 内唯一，读档用此标识重新查找 CursorType。
	virtual const char* GetTypeId() = 0;
	virtual void OnPickedUp(CursorObject* theCursor) {}
	// 续关时原版已经重新绑定 Board 和 LawnApp，小游戏地图和玩法数据也已恢复。
	virtual void OnLoaded(CursorObject* theCursor) { OnPickedUp(theCursor); }
	virtual void OnCleared(CursorObject* theCursor) {}
	virtual void Update(const CursorContext& theContext) {}

	// 原点为鼠标热点，使用屏幕像素。DrawPreview 的原点在当前格左上，自动跟随地形和镜头。
	virtual void Draw(const CursorContext& theContext, Sexy::Graphics* g) = 0;
	virtual void DrawPreview(const CursorContext& theContext, Sexy::Graphics* g) {}

	// 左键返回 true 保留工具，false 使用后放下。右键和 Esc 沿用原版取消流程。
	virtual bool MouseDown(const CursorContext& theContext, int theClickCount) { return true; }
	virtual void MouseUp(const CursorContext& theContext, int theClickCount) {}
};
