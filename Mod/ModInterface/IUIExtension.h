#pragma once
#include "Internal/ModInterface.h"
#include "Internal/UIScreenContext.h"

// 在 ModInit 中注册长期有效的工厂。每次打开界面都会重新调用 CreateWidget。
class IUIExtension : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	int GetVTableVersion() override { return VTableVersion; }

	// 返回一个新建、未挂接的控件，或返回 nullptr 跳过本次显示。
	// 控件交给框架管理，Mod 不再手动 AddWidget、RemoveWidget 或 delete。
	virtual Sexy::Widget* CreateWidget(const UIScreenContext& theScreen) = 0;

	// 控件离开界面时调用一次，可在此清理 Mod 保存的指针。不要在回调中释放控件。
	virtual void OnRemoved(const UIScreenContext& theScreen, Sexy::Widget* theWidget) {}
};
