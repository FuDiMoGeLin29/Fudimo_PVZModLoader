#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModDataCodec.h"

// 每个读取器负责一个段。先在临时状态中解析所有来源，全部通过才提交。
// 没有匹配段时仍调用 Begin、Validate、Commit，以便撤销已删去的设置。
class IReloadableDataReader : public ModInterface
{
public:
	virtual int GetVTableVersion() override { return 1; }
	virtual bool Begin() { return true; }
	virtual bool ReadData(const ModDataRecord& theRecord) = 0;
	virtual bool Validate() { return true; }
	virtual void Commit() = 0;
	virtual void Rollback() = 0;
};
