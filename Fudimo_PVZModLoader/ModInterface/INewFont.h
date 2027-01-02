#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/SexyAppFramework/Font.h"

class LawnApp;

/// <summary>
/// 为游戏创建自定义字体实例。
/// </summary>
/// <remarks>可继承 Sexy::Font 并重写宽度测量、绘制和 Duplicate 等虚函数。</remarks>
class INewFont : public ModInterface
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
	/// 在资源加载完成时创建字体实例。
	/// </summary>
	/// <param name="theApp">当前游戏的 LawnApp 实例。</param>
	/// <returns>交给框架管理的新字体，创建失败时返回 nullptr。</returns>
	/// <remarks>需要复用已有字体时请用 Duplicate 创建副本，不要直接返回资源管理器持有的字体。</remarks>
	virtual Sexy::Font* CreateFont(LawnApp* theApp) = 0;
};
