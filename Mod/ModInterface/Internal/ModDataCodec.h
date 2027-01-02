#pragma once
#include "ModType.h"
#include <cstring>
#include <cfloat>

enum class ModDataType { Integer, Real, Boolean, Text, Type };

struct ModDataField
{
	const char* mKey;
	ModDataType mType;
	bool mRequired = true;
	double mMin = -DBL_MAX;          // 整数、实数值域，或文本的字节长度
	double mMax = DBL_MAX;
	ModType mKind = ModType::Count;  // Type 使用完整 ModId:TypeId，读入后取得本次运行的编号
};

struct ModDecodedValue
{
	const char* mKey = nullptr;
	ModDataType mType = ModDataType::Text;
	int mLine = 0;
	int mInt = 0;                    // Integer 或 Type
	float mReal = 0;
	bool mBool = false;
	const char* mText = nullptr;     // 指向原有输入，仅在本次读取时有效
};

struct ModDataRecord
{
	const char* mModId;
	const char* mName;
	const ModDecodedValue* mValues;
	int mCount;

	const ModDecodedValue* Get(const char* theKey) const
	{
		if (theKey)
			for (int i = 0; i < mCount; ++i)
				if (!strcmp(mValues[i].mKey, theKey)) return mValues + i;
		return nullptr;
	}
};
