#pragma once
#include "IMemory64.h"

// 可缓存此入口。每次取得的内存块接口只属于发起调用的 Mod。
class IMemory64Api : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }

	// 未启用扩展、助手不可用或调用方未登记时返回 nullptr。
	IMemory64* GetMemory64()
	{
		// 标记位于调用方 DLL 中，避免内联或尾调用改变归属。
		static char aMarker;
		return QueryMemory64(&aMarker);
	}

private:
	virtual IMemory64* QueryMemory64(void* theCaller) = 0;
};
