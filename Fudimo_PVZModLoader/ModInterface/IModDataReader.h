#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModData.h"

class IModDataReader : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
	// 类型、标签和数据关卡就绪后，按依赖顺序调用，在 AfterRegistration 之前。
	// 字符串只在回调期间有效。校验整段后再应用，返回 false 由加载器记录错误。
	virtual bool ReadData(const ModDataSection& theSection) = 0;
};
