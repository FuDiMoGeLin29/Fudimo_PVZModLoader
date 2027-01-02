#pragma once
/// <summary>
/// 所有版本化 Mod 接口的公共基类。
/// </summary>
/// <remarks>调用新增虚函数前先检查对象实现的虚表版本。Mod API 版本和单个接口的版本分别管理。</remarks>
class ModInterface {
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>此对象实现的接口版本号。</returns>
	virtual int GetVTableVersion() = 0;
};