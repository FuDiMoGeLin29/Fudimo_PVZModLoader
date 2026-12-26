#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/SexyAppFramework/Font.h"

class LawnApp;

// 自定义字体可继承 Sexy::Font，并通过 C++ override 实现宽度测量、绘制和 Duplicate 等虚函数。
class INewFont : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	int GetVTableVersion() override { return VTableVersion; }

	// 游戏加载完成时调用。返回一个交给框架管理的新对象，失败返回 nullptr。
	// 不要返回资源管理器中的原字体。若复用已有字体，请用 Duplicate() 创建副本。
	virtual Sexy::Font* CreateFont(LawnApp* theApp) = 0;
};
