#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/LawnApp.h"
#include "../PVZ/SexyAppFramework/Widget.h"

// 独立的全屏界面。使用 LawnApp::ShowGameScene 从主菜单或另一个 Mod 界面进入。
// 鼠标、键盘、更新和绘制由 WidgetManager 分发，控件可直接重写原版虚函数。
class INewGameScene : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 每次返回一个新的、未挂接的根控件。返回 nullptr 取消切换。尺寸和焦点由框架设置。
	virtual Sexy::Widget* CreateWidget(LawnApp* theApp) = 0;
	// 根控件归游戏管理。使用 KillGameScene 退出，不能手动释放或移除它。
	virtual void OnRemoved(LawnApp* theApp, Sexy::Widget* theWidget) {}
};
