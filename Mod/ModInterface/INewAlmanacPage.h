#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/AlmanacDialog.h"

// 通过 AlmanacDialog::SetPage 进入。入口可用 RegisterNewUI 在图鉴首页添加。
class INewAlmanacPage : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void Enter(AlmanacDialog* theDialog) {}
	virtual void Update(AlmanacDialog* theDialog) {}
	// 只绘制页面本身，返回目录和关闭按钮由原版绘制。
	virtual void Draw(AlmanacDialog* theDialog, Sexy::Graphics* g) = 0;
	virtual void MouseUp(AlmanacDialog* theDialog, int theX, int theY, int theClickCount) {}
	virtual void Leave(AlmanacDialog* theDialog) {}
};
