#pragma once
#include "Internal/ModEvent.h"

class IModEventListener : public ModInterface
{
public:
	virtual int GetVTableVersion() override { return 1; }
	virtual ModEventDecision OnEvent(const ModEventContext& theEvent) { return ModEventDecision::Default; }
	// 这里的结果表示所有监听者对当前阶段的最终决定，此时原版函数尚未继续执行。
	virtual void OnResult(const ModEventContext& theEvent) {}
};
