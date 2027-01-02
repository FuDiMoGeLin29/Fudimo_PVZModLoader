#pragma once
#include "Internal/ModEvent.h"

/// <summary>
/// 监听事件阶段或观察本轮分发的最终结果。
/// </summary>
/// <remarks>通过 IObjectRegistry::SubscribeEvent 登记，监听器应保留到退订或 Shutdown。</remarks>
class IModEventListener : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 在事件分发期间检查当前阶段并作出决定。
	/// </summary>
	/// <param name="theEvent">当前事件的上下文和此前的决定，仅本次回调可用。</param>
	/// <returns>Default 保持已有决定，Deny 请求取消，Allow 允许继续并可撤销此前的取消。</returns>
	virtual ModEventDecision OnEvent(const ModEventContext& theEvent) { return ModEventDecision::Default; }
	/// <summary>
	/// 在本轮分发结束时观察最终决定。
	/// </summary>
	/// <param name="theEvent">包含最终决定的只读上下文。</param>
	/// <remarks>需要在订阅时启用 mObserveResult。此时原版函数尚未继续执行，无法再修改决定。</remarks>
	virtual void OnResult(const ModEventContext& theEvent) {}
};
