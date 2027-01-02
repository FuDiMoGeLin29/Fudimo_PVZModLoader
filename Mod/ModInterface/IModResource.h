#pragma once
#include "Internal/ModInterface.h"

/// <summary>
/// 在游戏加载完成后补载普通音效。
/// </summary>
class IModResource : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 4;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 4。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }

	/// <summary>
	/// 在资源加载完成后从主线程补载普通音效并恢复关联的组合音效。
	/// </summary>
	/// <param name="theFilename">音效文件的相对路径。</param>
	/// <returns>可用于 LawnApp::PlaySample 的编号，失败返回 -1。</returns>
	/// <remarks>需要预加载时请在 ModInit 中调用 RegisterNewSound。</remarks>
	virtual int LoadNewSound(const char* theFilename) = 0;
};
