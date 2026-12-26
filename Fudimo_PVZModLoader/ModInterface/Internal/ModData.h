#pragma once

struct ModDataValue
{
	const char* mKey;
	const char* mValue;
	int mLine;
};

// 同一个 data\Fudimo.ini 内同名段合并，保留原来的键值顺序和行号。
struct ModDataSection
{
	const char* mModId;    // 文件来源，可能与读取器所属的 Mod 不同
	const char* mName;     // 完整段名，例如 ExampleMod:ShotStats
	const ModDataValue* mValues;
	int mCount;
};
