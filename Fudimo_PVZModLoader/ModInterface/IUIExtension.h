#pragma once
#include "Internal/ModInterface.h"
#include "Internal/UIScreenContext.h"

/// <summary>
/// 为指定的游戏界面创建扩展控件。
/// </summary>
/// <remarks>在 ModInit 通过 RegisterNewUI 登记工厂，并使工厂在界面反复打开时保持有效。</remarks>
class IUIExtension : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return VTableVersion; }

	/// <summary>
	/// 在每次打开目标界面时创建一个扩展控件。
	/// </summary>
	/// <param name="theScreen">当前界面、挂接位置和所属窗口的信息。</param>
	/// <returns>新建且尚未挂接的控件，若本次无需显示则返回 nullptr。</returns>
	/// <remarks>控件交由框架管理，Mod 无需自行挂接、移除或释放。</remarks>
	virtual Sexy::Widget* CreateWidget(const UIScreenContext& theScreen) = 0;

	/// <summary>
	/// 在控件离开界面时清理对它的引用。
	/// </summary>
	/// <param name="theScreen">正在移除控件的界面信息。</param>
	/// <param name="theWidget">即将失效的控件，不能在此回调中释放。</param>
	/// <remarks>每次移除只调用一次。</remarks>
	virtual void OnRemoved(const UIScreenContext& theScreen, Sexy::Widget* theWidget) {}
};
