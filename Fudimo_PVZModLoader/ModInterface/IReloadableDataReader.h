#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModDataCodec.h"

/// <summary>
/// 分阶段准备、校验和应用可重载的数据包内容。
/// </summary>
/// <remarks>在 Commit 前保留正在使用的数据。即使没有匹配段也会执行准备和校验，成功提交后可以清除已删除的设置。</remarks>
class IReloadableDataReader : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 开始一轮重载并准备临时数据。
	/// </summary>
	/// <returns>成功准备返回 true，返回 false 中止本轮重载。</returns>
	virtual bool Begin() { return true; }
	/// <summary>
	/// 将一条已按字段声明解析的记录写入临时数据。
	/// </summary>
	/// <param name="theRecord">本次记录中的来源、段名和字段值，仅在读取期间有效。</param>
	/// <returns>接收成功返回 true，返回 false 拒绝本轮更新。</returns>
	virtual bool ReadData(const ModDataRecord& theRecord) = 0;
	/// <summary>
	/// 检查本轮所有临时记录是否一致。
	/// </summary>
	/// <returns>校验通过返回 true，返回 false 阻止提交。</returns>
	virtual bool Validate() { return true; }
	/// <summary>
	/// 在所有校验通过后用本轮数据替换旧状态。
	/// </summary>
	virtual void Commit() = 0;
	/// <summary>
	/// 放弃本轮准备的数据，保留当前生效的状态。
	/// </summary>
	virtual void Rollback() = 0;
};
