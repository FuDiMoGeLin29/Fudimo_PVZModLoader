#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModType.h"

class ICustomEvent : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
	// 发布方和订阅方共用同一份事件数据接口。返回 true 停止后续分发并请求发布方取消这次操作。
	// theData 由发布方持有，只在本次调用中有效。
	virtual bool OnEvent(const char* theName, ModInterface* theData) = 0;
};
