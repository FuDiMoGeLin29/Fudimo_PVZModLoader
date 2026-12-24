#pragma once
#include "Internal/LawnMapDefinition.h"

// 世界原点位于地图包围盒左上角。所有行列从 0 开始，越界返回 false。
class IMiniGameMap
{
public:
	virtual int GetColumns() const = 0;
	virtual int GetRows() const = 0;
	virtual int GetWidth() const = 0;
	virtual int GetHeight() const = 0;
	virtual int GetCameraX() const = 0;
	virtual int GetCameraY() const = 0;
	virtual void SetCamera(int theX, int theY) = 0;
	virtual bool GetCell(int theCol, int theRow, MiniGameCell& theCell) const = 0;
	virtual bool WorldToCell(int theX, int theY, MiniGameCell& theCell) const = 0;
	virtual bool ScreenToCell(int theX, int theY, MiniGameCell& theCell) const = 0;
	virtual void WorldToScreen(int theX, int theY, int& theScreenX, int& theScreenY) const = 0;
	virtual float GetRowY(float theWorldX, int theRow) const = 0;
	virtual bool SetTile(int theCol, int theRow, const MiniGameTile& theTile) = 0;
	// 战斗镜头倍率。以屏幕上的指定点缩放，超出地图范围时自动限制镜头位置。
	virtual float GetZoom() const = 0;
	virtual void SetZoom(float theZoom, int theScreenX, int theScreenY) = 0;
	// 当前视口能看到的地图宽高，单位为世界像素。
	virtual int GetVisibleWidth() const = 0;
	virtual int GetVisibleHeight() const = 0;
};
