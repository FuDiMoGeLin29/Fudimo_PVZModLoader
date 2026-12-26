#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/LawnDialog.h"

// 将注册编号传给 LawnApp::DoDialog。标题、正文、按钮组合和模态状态均使用原版参数。
class INewDialog : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void Initialize(Sexy::Dialog* theDialog) {}
	// 接收 Sexy::Dialog::ID_YES / ID_NO。返回 true 自动关闭，false 继续保留。
	virtual bool ButtonDepress(Sexy::Dialog* theDialog, int theButtonId) { return true; }
	virtual void Removed(Sexy::Dialog* theDialog) {}
};
