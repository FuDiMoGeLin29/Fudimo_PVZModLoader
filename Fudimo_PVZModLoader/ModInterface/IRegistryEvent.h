#pragma once
#include "Internal/ModRegistry.h"

class IObjectRegistry;

class IDeferredRegistration : public ModInterface
{
public:
	virtual int GetVTableVersion() override { return 1; }
	// 在本 Mod 的 ModInit 返回后、计算类型区间前按登记顺序执行。不可嵌套排队。
	virtual bool RegisterObjects(IObjectRegistry* theRegistry) = 0;
};

class IMissingMappingEvent : public ModInterface
{
public:
	virtual int GetVTableVersion() override { return 1; }
	// 返回已有对象的名称或 nullptr。仅处理本 Mod 旧名，不能修改仍然有效的映射。
	// 不认识的旧名保留原来的异常存档确认流程。
	virtual const char* Remap(const MissingMapping& theMapping) = 0;
};
