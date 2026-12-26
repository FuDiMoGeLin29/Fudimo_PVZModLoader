#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/AwardScreen.h"

// 由 LawnApp::ShowAwardScreen 创建。沿用原版按钮和淡入。
class INewAwardScreen : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void Initialize(AwardScreen* theScreen) {}
	virtual void Update(AwardScreen* theScreen) {}
	virtual void Draw(AwardScreen* theScreen, Sexy::Graphics* g) = 0;
	// 鼠标、回车和空格走同一入口。返回 true 已自行处理，false 由原版返回主菜单。
	virtual bool StartButtonPressed(AwardScreen* theScreen) { return false; }
	virtual void Removed(AwardScreen* theScreen) {}
};
