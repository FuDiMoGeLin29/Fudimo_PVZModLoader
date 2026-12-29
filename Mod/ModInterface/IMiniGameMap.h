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

	// pvz:ModAPI >= 6。屏幕坐标与 Board 鼠标事件一致，视口外和缩小后的留白返回 false。
	virtual bool ScreenToWorld(int theX, int theY, int& theWorldX, int& theWorldY) const = 0;
	virtual Sexy::Rect GetViewRect() const = 0;

	// 原版对象坐标含草坪原点，世界坐标不含。这里同时处理镜头、缩放和居中。
	bool ScreenToBoard(int theX, int theY, int& theBoardX, int& theBoardY) const
	{
		int x, y;
		if (!ScreenToWorld(theX, theY, x, y)) return false;
		auto view = GetViewRect();
		theBoardX = x + view.mX;
		theBoardY = y + view.mY;
		return true;
	}
	void BoardToScreen(int theX, int theY, int& theScreenX, int& theScreenY) const
	{
		auto view = GetViewRect();
		WorldToScreen(theX - view.mX, theY - view.mY, theScreenX, theScreenY);
	}
};
