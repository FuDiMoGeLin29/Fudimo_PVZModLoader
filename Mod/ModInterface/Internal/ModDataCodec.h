#pragma once
#include "ModType.h"
#include <cstring>
#include <cfloat>

/// <summary>
/// 配置字段类型，包括整数、实数、布尔值、文本和对象类型引用。
/// </summary>
enum class ModDataType
{
	/// <summary>有符号整数。</summary>
	Integer,
	/// <summary>浮点数。</summary>
	Real,
	/// <summary>布尔值。</summary>
	Boolean,
	/// <summary>文本，按字节数校验长度。</summary>
	Text,
	/// <summary>用稳定名称表示的对象类型引用。</summary>
	Type
};

/// <summary>
/// 描述一个配置字段的解析、校验和编码规则。
/// </summary>
struct ModDataField
{
	/// <summary>配置文件中使用的键名。</summary>
	const char* mKey;
	/// <summary>解析该字段时使用的数据类型。</summary>
	ModDataType mType;
	/// <summary>记录中是否必须提供此字段。</summary>
	bool mRequired = true;
	/// <summary>允许的最小值，包含边界。对文本表示最少字节数。</summary>
	double mMin = -DBL_MAX;
	/// <summary>允许的最大值，包含边界。对文本表示最多字节数。</summary>
	double mMax = DBL_MAX;
	/// <summary>Type 字段对应的对象类别，用于把 ModId:TypeId 转换为本次运行的类型编号。</summary>
	ModType mKind = ModType::Count;
};

/// <summary>
/// 按照 ModDataField 的规则解析后得到的字段值。
/// </summary>
struct ModDecodedValue
{
	/// <summary>字段的键名。</summary>
	const char* mKey = nullptr;
	/// <summary>字段类型，决定读取哪个值成员。</summary>
	ModDataType mType = ModDataType::Text;
	/// <summary>该字段在源文件中的行号，未指定时为 0。</summary>
	int mLine = 0;
	/// <summary>Integer 的整数值或 Type 的运行时类型编号。</summary>
	int mInt = 0;
	/// <summary>Real 字段的数值。</summary>
	float mReal = 0;
	/// <summary>Boolean 字段的真假值。</summary>
	bool mBool = false;
	/// <summary>从输入借用的原始文本。读取回调结束后仍要使用时需自行复制。</summary>
	const char* mText = nullptr;
};

/// <summary>
/// 一组已通过校验的配置字段，仅在读取回调中有效。
/// </summary>
struct ModDataRecord
{
	/// <summary>提供数据文件的 Mod 标识。</summary>
	const char* mModId;
	/// <summary>本条记录所属的配置段名称。</summary>
	const char* mName;
	/// <summary>实际读取到的字段及其解析结果。</summary>
	const ModDecodedValue* mValues;
	/// <summary>mValues 中的有效项数。</summary>
	int mCount;

	/// <summary>
	/// 在当前记录中按键名精确查找字段。
	/// </summary>
	/// <param name="theKey">要查找的键名，区分大小写。</param>
	/// <returns>指向匹配字段的只读指针。键名为空指针或找不到时返回 nullptr。</returns>
	const ModDecodedValue* Get(const char* theKey) const
	{
		if (theKey)
			for (int i = 0; i < mCount; ++i)
				if (!strcmp(mValues[i].mKey, theKey)) return mValues + i;
		return nullptr;
	}
};
