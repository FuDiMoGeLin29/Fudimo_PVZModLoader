#pragma once
#include "Internal/ModRegistry.h"

class IObjectRegistry;

/// <summary>
/// 将一批对象的登记推迟到本 Mod 的 ModInit 返回后。
/// </summary>
class IDeferredRegistration : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 在计算本 Mod 类型区间前按登记顺序注册对象。
	/// </summary>
	/// <param name="theRegistry">当前注册阶段可用的对象注册器。</param>
	/// <returns>批次成功返回 true，返回 false 中止后续批次。</returns>
	/// <remarks>此回调中不能再次调用 RegisterDeferred 排队。</remarks>
	virtual bool RegisterObjects(IObjectRegistry* theRegistry) = 0;
};

/// <summary>
/// 在读档遇到本 Mod 已失效的类型名时提供替代名称。
/// </summary>
class IMissingMappingEvent : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 为已失效的存档类型名选择现有类型。
	/// </summary>
	/// <param name="theMapping">失效的类别和原完整名称。</param>
	/// <returns>现有类型的名称，不识别时返回 nullptr 并保留异常存档确认流程。</returns>
	/// <remarks>只处理本 Mod 的失效名称，不能替换仍然有效的映射。</remarks>
	virtual const char* Remap(const MissingMapping& theMapping) = 0;
};
