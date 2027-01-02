#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModData.h"

/// <summary>
/// 读取数据包中由本 Mod 定义的 INI 段。
/// </summary>
/// <remarks>按依赖顺序在 AfterRegistration 前调用，此时类型、标签和数据关卡已就绪。</remarks>
class IModDataReader : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
	/// <summary>
	/// 读取并校验一个完整的数据段。
	/// </summary>
	/// <param name="theSection">段名、来源及按文件顺序排列的键值，字符串只在回调期间有效。</param>
	/// <returns>处理成功返回 true，返回 false 时加载器记录错误。</returns>
	/// <remarks>请先校验整段内容再应用，跨回调使用的字符串需要自行复制。</remarks>
	virtual bool ReadData(const ModDataSection& theSection) = 0;
};
