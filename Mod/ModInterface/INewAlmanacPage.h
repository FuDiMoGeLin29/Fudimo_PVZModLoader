#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/AlmanacDialog.h"

/// <summary>
/// 扩展图鉴中的独立页面。
/// </summary>
/// <remarks>通过 AlmanacDialog::SetPage 进入。可使用 RegisterNewUI 在图鉴首页添加入口。</remarks>
class INewAlmanacPage : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此图鉴页类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 进入图鉴页时初始化页面状态。
	/// </summary>
	/// <param name="theDialog">当前图鉴窗口。</param>
	virtual void Enter(AlmanacDialog* theDialog) {}
	/// <summary>
	/// 更新当前图鉴页的内容或交互状态。
	/// </summary>
	/// <param name="theDialog">当前图鉴窗口。</param>
	virtual void Update(AlmanacDialog* theDialog) {}
	/// <summary>
	/// 绘制图鉴页的正文内容。
	/// </summary>
	/// <param name="theDialog">当前图鉴窗口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>返回目录和关闭按钮由原版绘制。</remarks>
	virtual void Draw(AlmanacDialog* theDialog, Sexy::Graphics* g) = 0;
	/// <summary>
	/// 处理在当前图鉴页上释放鼠标的操作。
	/// </summary>
	/// <param name="theDialog">当前图鉴窗口。</param>
	/// <param name="theX">窗口内的横坐标。</param>
	/// <param name="theY">窗口内的纵坐标。</param>
	/// <param name="theClickCount">本次鼠标操作的点击计数。</param>
	virtual void MouseUp(AlmanacDialog* theDialog, int theX, int theY, int theClickCount) {}
	/// <summary>
	/// 离开图鉴页时清理页面状态。
	/// </summary>
	/// <param name="theDialog">即将切换页面的图鉴窗口。</param>
	virtual void Leave(AlmanacDialog* theDialog) {}
};
