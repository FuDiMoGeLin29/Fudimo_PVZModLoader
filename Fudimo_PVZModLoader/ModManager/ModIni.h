#pragma once
#include <string>
#include <vector>

namespace ModIni
{
	enum class Result { Missing, Invalid, Ok };

	struct Entry
	{
		std::string mSection;
		std::string mKey;
		std::string mValue;
		int mLine;
	};

	// 文件统一为 UTF-8。解析后转换到游戏使用的字符串编码。
	Result Read(const std::string& thePath, std::vector<Entry>& theEntries, int theLimit = 65536, bool theManifest = false);
	bool Create(const std::string& thePath, const std::string& theText);
	std::string Trim(const std::string& theText);
	bool ParseInt(const std::string& theText, int& theValue);
	bool ParseFloat(const std::string& theText, float& theValue);
	bool ParseBool(const std::string& theText, bool& theValue);
	bool ValidKey(const char* theName);
}
