#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/LawnApp.h"
#include "../PVZ/SexyAppFramework/Widget.h"

/// <summary>
/// 定义可从主菜单或另一个 Mod 界面打开的独立全屏界面。
/// </summary>
/// <remarks>使用 LawnApp::ShowGameScene 进入。WidgetManager 通过根控件的虚函数分发输入、更新和绘制。</remarks>
class INewGameScene : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此全屏界面类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 为本次界面切换创建根控件。
	/// </summary>
	/// <param name="theApp">当前游戏的 LawnApp 实例。</param>
	/// <returns>新建且尚未挂接的根控件，返回 nullptr 取消切换。</returns>
	/// <remarks>尺寸和焦点由框架设置，退出时使用 KillGameScene。</remarks>
	virtual Sexy::Widget* CreateWidget(LawnApp* theApp) = 0;
	/// <summary>
	/// 根控件离开界面时解除对它的引用。
	/// </summary>
	/// <param name="theApp">当前游戏的 LawnApp 实例。</param>
	/// <param name="theWidget">由游戏管理的根控件，不要手动移除或释放。</param>
	virtual void OnRemoved(LawnApp* theApp, Sexy::Widget* theWidget) {}
};
