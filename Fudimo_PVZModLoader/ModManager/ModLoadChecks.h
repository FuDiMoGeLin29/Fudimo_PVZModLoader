#pragma once
#include <Windows.h>
#include <istream>
#include <set>
#include <string>
#include <vector>

namespace
{
	// Windows 文件夹名不区分大小写。ModId 仍按原始字节精确匹配。
	inline void ReadDisabledFolders(std::istream& file, std::set<std::string>& folders)
	{
		bool first = true, utf8 = false;
		std::string line;
		while (std::getline(file, line))
		{
			if (first && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
			{
				utf8 = true;
				line.erase(0, 3);
			}
			first = false;
			auto start = line.find_first_not_of(" \t\r");
			if (start == std::string::npos) continue;
			line = line.substr(start, line.find_last_not_of(" \t\r") - start + 1);
			if (utf8)
			{
				wchar_t name[MAX_PATH];
				char ansi[MAX_PATH * 4];
				if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, line.c_str(), -1, name, MAX_PATH) ||
					!WideCharToMultiByte(CP_ACP, 0, name, -1, ansi, sizeof(ansi), nullptr, nullptr)) continue;
				line = ansi;
			}
			folders.insert(line);
		}
	}

	inline bool IsFolderDisabled(const std::set<std::string>& folders, const std::string& folder)
	{
		if (folders.count(folder)) return true;
		if (folders.empty()) return false;
		wchar_t target[MAX_PATH], candidate[MAX_PATH];
		if (!MultiByteToWideChar(CP_ACP, 0, folder.c_str(), -1, target, MAX_PATH)) return false;
		for (const auto& name : folders)
			if (MultiByteToWideChar(CP_ACP, 0, name.c_str(), -1, candidate, MAX_PATH) &&
				CompareStringOrdinal(candidate, -1, target, -1, TRUE) == CSTR_EQUAL)
				return true;
		return false;
	}

	inline bool CopyModDependencies(const char** ids, int count, std::vector<std::string>& dependencies)
	{
		if (count < 0 || count > 4096 || (count && !ids)) return false;
		for (int i = 0; i < count; ++i)
			if (!ids[i] || !*ids[i]) return false;
		for (int i = 0; i < count; ++i)
			dependencies.emplace_back(ids[i]);
		return true;
	}
}
