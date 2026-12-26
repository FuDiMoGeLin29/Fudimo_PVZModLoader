#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModType.h"

class ICapabilityProvider : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
	// theObject 类型由注册时的 CapabilityTarget 指定。不能提供该接口时返回 nullptr。
	virtual ModInterface* GetCapability(void* theObject) = 0;
};
