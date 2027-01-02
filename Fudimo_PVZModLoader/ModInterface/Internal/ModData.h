#pragma once

/// <summary>
/// 数据包配置文件中的一条原始键值记录。
/// </summary>
struct ModDataValue
{
	/// <summary>配置键名。</summary>
	const char* mKey;
	/// <summary>该键对应的原始文字。</summary>
	const char* mValue;
	/// <summary>该条记录在源文件中的行号。</summary>
	int mLine;
};

/// <summary>
/// 传给自定义读取器的配置段，只在读取期间有效。
/// </summary>
/// <remarks>同一份 data\Fudimo.ini 中的同名段合并后传入，保留键值的原始顺序和行号。</remarks>
struct ModDataSection
{
	/// <summary>提供文件的 Mod 标识，可能与注册读取器的 Mod 不同。</summary>
	const char* mModId;
	/// <summary>完整配置段名称，例如 ExampleMod:ShotStats。</summary>
	const char* mName;
	/// <summary>按源文件顺序排列的键值数组。</summary>
	const ModDataValue* mValues;
	/// <summary>mValues 中的有效项数。</summary>
	int mCount;
};
