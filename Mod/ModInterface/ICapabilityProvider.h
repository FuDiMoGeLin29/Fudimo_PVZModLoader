#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModType.h"

/// <summary>
/// 按目标对象提供特定功能的版本化接口。
/// </summary>
class ICapabilityProvider : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
	/// <summary>
	/// 为当前对象查找附加功能接口。
	/// </summary>
	/// <param name="theObject">有效的目标对象，其实际类型由注册时的 CapabilityTarget 指定。</param>
	/// <returns>可提供的接口，目标不支持此功能时返回 nullptr。</returns>
	virtual ModInterface* GetCapability(void* theObject) = 0;
};
