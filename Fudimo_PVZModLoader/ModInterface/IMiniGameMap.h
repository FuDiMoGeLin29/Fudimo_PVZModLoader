#pragma once
#include "Internal/LawnMapDefinition.h"

/// <summary>
/// 查询和操作当前场地的自定义地图。
/// </summary>
/// <remarks>地图包围盒左上角为世界坐标原点，行列从 0 开始。地图由框架持有，切换场地后须重新取得。</remarks>
class IMiniGameMap
{
public:
	/// <summary>
	/// 读取地图的横向格子数。
	/// </summary>
	/// <returns>完整地图的列数。</returns>
	virtual int GetColumns() const = 0;
	/// <summary>
	/// 读取地图的纵向格子数。
	/// </summary>
	/// <returns>完整地图的行数。</returns>
	virtual int GetRows() const = 0;
	/// <summary>
	/// 读取地图的世界宽度。
	/// </summary>
	/// <returns>整个地图包围盒的宽度，单位为世界像素。</returns>
	virtual int GetWidth() const = 0;
	/// <summary>
	/// 读取地图的世界高度。
	/// </summary>
	/// <returns>计入地形起伏的地图包围盒高度，单位为世界像素。</returns>
	virtual int GetHeight() const = 0;
	/// <summary>
	/// 获取镜头的水平滚动位置。
	/// </summary>
	/// <returns>视野左边缘的世界横坐标。</returns>
	virtual int GetCameraX() const = 0;
	/// <summary>
	/// 获取镜头的垂直滚动位置。
	/// </summary>
	/// <returns>视野上边缘的世界纵坐标。</returns>
	virtual int GetCameraY() const = 0;
	/// <summary>
	/// 按世界坐标移动镜头。
	/// </summary>
	/// <param name="theX">目标视野左边缘的世界横坐标。</param>
	/// <param name="theY">目标视野上边缘的世界纵坐标。</param>
	/// <remarks>根据当前倍率和可见范围自动限制镜头位置。</remarks>
	virtual void SetCamera(int theX, int theY) = 0;
	/// <summary>
	/// 按列号和行号读取格子。
	/// </summary>
	/// <param name="theCol">从 0 开始的列号。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	/// <param name="theCell">接收格子坐标、尺寸和地形数据。</param>
	/// <returns>坐标在地图内时返回 true，越界时返回 false。</returns>
	virtual bool GetCell(int theCol, int theRow, MiniGameCell& theCell) const = 0;
	/// <summary>
	/// 按地图世界坐标查找格子。
	/// </summary>
	/// <param name="theX">世界横坐标。</param>
	/// <param name="theY">世界纵坐标。</param>
	/// <param name="theCell">接收命中的格子及地形数据。</param>
	/// <returns>命中有效格子时返回 true。</returns>
	virtual bool WorldToCell(int theX, int theY, MiniGameCell& theCell) const = 0;
	/// <summary>
	/// 按鼠标的游戏屏幕坐标查找格子。
	/// </summary>
	/// <param name="theX">屏幕横坐标。</param>
	/// <param name="theY">屏幕纵坐标。</param>
	/// <param name="theCell">接收命中的格子及地形数据。</param>
	/// <returns>命中有效格子时返回 true。</returns>
	virtual bool ScreenToCell(int theX, int theY, MiniGameCell& theCell) const = 0;
	/// <summary>
	/// 将地图世界坐标转换为游戏屏幕坐标。
	/// </summary>
	/// <param name="theX">世界横坐标。</param>
	/// <param name="theY">世界纵坐标。</param>
	/// <param name="theScreenX">接收屏幕横坐标。</param>
	/// <param name="theScreenY">接收屏幕纵坐标。</param>
	/// <remarks>自动计入镜头、缩放和地图居中偏移。</remarks>
	virtual void WorldToScreen(int theX, int theY, int& theScreenX, int& theScreenY) const = 0;
	/// <summary>
	/// 计算指定横坐标处一行的上边缘位置。
	/// </summary>
	/// <param name="theWorldX">采样点的世界横坐标，可带小数。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	/// <returns>计入地形高度和斜坡后的世界纵坐标。</returns>
	virtual float GetRowY(float theWorldX, int theRow) const = 0;
	/// <summary>
	/// 替换本局指定格子的地形设置。
	/// </summary>
	/// <param name="theCol">从 0 开始的列号。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	/// <param name="theTile">此格新的地形、抬升和坡度设置。</param>
	/// <returns>修改成功返回 true，格子越界或设置无效返回 false。</returns>
	/// <remarks>高度变化时会重新计算地表并调整相关场上对象。</remarks>
	virtual bool SetTile(int theCol, int theRow, const MiniGameTile& theTile) = 0;
	/// <summary>
	/// 读取战斗镜头的当前倍率。
	/// </summary>
	/// <returns>当前缩放倍数，1 表示原始大小。</returns>
	virtual float GetZoom() const = 0;
	/// <summary>
	/// 以指定屏幕位置为中心缩放战斗镜头。
	/// </summary>
	/// <param name="theZoom">期望倍率，框架将有限值限制在 0.1 至 4 之间。</param>
	/// <param name="theScreenX">缩放中心的屏幕横坐标。</param>
	/// <param name="theScreenY">缩放中心的屏幕纵坐标。</param>
	/// <remarks>缩放后自动限制镜头位置。</remarks>
	virtual void SetZoom(float theZoom, int theScreenX, int theScreenY) = 0;
	/// <summary>
	/// 查询当前视口能看到的地图宽度。
	/// </summary>
	/// <returns>可见区域覆盖的世界像素宽度，不超过地图宽度。</returns>
	virtual int GetVisibleWidth() const = 0;
	/// <summary>
	/// 查询当前视口能看到的地图高度。
	/// </summary>
	/// <returns>可见区域覆盖的世界像素高度，不超过地图高度。</returns>
	virtual int GetVisibleHeight() const = 0;

	/// <summary>
	/// 将游戏屏幕坐标转换到地图世界坐标系。
	/// </summary>
	/// <param name="theX">屏幕横坐标。</param>
	/// <param name="theY">屏幕纵坐标。</param>
	/// <param name="theWorldX">接收世界横坐标。</param>
	/// <param name="theWorldY">接收世界纵坐标。</param>
	/// <returns>转换成功返回 true。视口外或缩小后的留白区域返回 false。</returns>
	/// <remarks>从第 6 版 Mod API 起可用，输入坐标与场地鼠标事件一致。</remarks>
	virtual bool ScreenToWorld(int theX, int theY, int& theWorldX, int& theWorldY) const = 0;
	/// <summary>
	/// 查询地图视口在游戏画面中的位置和大小。
	/// </summary>
	/// <returns>以游戏屏幕像素表示的视口矩形。</returns>
	virtual Sexy::Rect GetViewRect() const = 0;

	/// <summary>
	/// 将鼠标的屏幕位置换算为原版对象使用的场地坐标。
	/// </summary>
	/// <param name="theX">屏幕横坐标。</param>
	/// <param name="theY">屏幕纵坐标。</param>
	/// <param name="theBoardX">接收包含草坪原点的场地横坐标。</param>
	/// <param name="theBoardY">接收包含草坪原点的场地纵坐标。</param>
	/// <returns>转换成功返回 true，视口外或地图留白处返回 false。</returns>
	bool ScreenToBoard(int theX, int theY, int& theBoardX, int& theBoardY) const
	{
		int x, y;
		if (!ScreenToWorld(theX, theY, x, y)) return false;
		auto view = GetViewRect();
		theBoardX = x + view.mX;
		theBoardY = y + view.mY;
		return true;
	}
	/// <summary>
	/// 将原版场地坐标换算为当前游戏屏幕位置。
	/// </summary>
	/// <param name="theX">包含草坪原点的场地横坐标。</param>
	/// <param name="theY">包含草坪原点的场地纵坐标。</param>
	/// <param name="theScreenX">接收屏幕横坐标。</param>
	/// <param name="theScreenY">接收屏幕纵坐标。</param>
	/// <remarks>自动计入镜头、缩放和地图居中偏移。</remarks>
	void BoardToScreen(int theX, int theY, int& theScreenX, int& theScreenY) const
	{
		auto view = GetViewRect();
		WorldToScreen(theX - view.mX, theY - view.mY, theScreenX, theScreenY);
	}
};
