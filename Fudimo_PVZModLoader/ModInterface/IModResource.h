#pragma once
#include "Internal/ModInterface.h"

class IModResource : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 4;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }

	/// <summary>
	/// 游戏加载完成后在主线程补载普通音效，恢复关联的编号和 Foley 变体。
	/// 返回 LawnApp::PlaySample 的编号，失败返回 -1。预加载请用 RegisterNewSound。
	/// </summary>
	virtual int LoadNewSound(const char* theFilename) = 0;
};
