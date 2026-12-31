#pragma once
#include <Windows.h>
#include <memory>
#include <string_view>
#include <set>
#include <string>
#include <vector>

namespace
{
	// 与启动器的 OrdinalIgnoreCase 一致。只有目录名忽略大小写，ModId 仍精确匹配。
	struct FolderLess
	{
		bool operator()(const std::wstring& a, const std::wstring& b) const
		{
			return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_LESS_THAN;
		}
	};
	using DisabledFolders = std::set<std::wstring, FolderLess>;

	// 无 BOM 时使用系统代码页，有 BOM 时与启动器一样识别 UTF-8 / UTF-16 / UTF-32。
	inline bool DecodeDisabledList(std::string_view bytes, std::wstring& text)
	{
		text.clear();
		bool utf32LE = bytes.starts_with(std::string_view("\xFF\xFE\0\0", 4));
		bool utf32BE = bytes.starts_with(std::string_view("\0\0\xFE\xFF", 4));
		bool utf16LE = bytes.starts_with("\xFF\xFE");
		bool utf16BE = bytes.starts_with("\xFE\xFF");
		if (utf32LE || utf32BE || utf16LE || utf16BE)
		{
			size_t width = utf32LE || utf32BE ? 4 : 2;
			if (bytes.size() % width) return false;
			for (size_t i = width; i < bytes.size(); i += width)
			{
				unsigned int code = 0;
				for (size_t j = 0; j < width; ++j)
					code = (code << 8) | (unsigned char)bytes[i + (utf16BE || utf32BE ? j : width - j - 1)];
				if (code > 0x10FFFF || (width == 4 && code >= 0xD800 && code <= 0xDFFF)) return false;
				if (code > 0xFFFF)
				{
					code -= 0x10000;
					text += (wchar_t)(0xD800 + (code >> 10));
					code = 0xDC00 + (code & 1023);
				}
				text += (wchar_t)code;
			}
			// 拒绝孤立的代理项，避免只生效前半份清单。
			return text.empty() || WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
				(int)text.size(), nullptr, 0, nullptr, nullptr) > 0;
		}

		bool utf8 = bytes.starts_with("\xEF\xBB\xBF");
		if (utf8) bytes.remove_prefix(3);
		if (bytes.empty()) return true;
		text.resize(bytes.size());
		int count = MultiByteToWideChar(utf8 ? CP_UTF8 : CP_ACP, MB_ERR_INVALID_CHARS, bytes.data(),
			(int)bytes.size(), text.data(), (int)text.size());
		if (!count) return false;
		text.resize(count);
		return true;
	}

	inline bool ParseDisabledFolders(std::string_view bytes, DisabledFolders& folders)
	{
		std::wstring text;
		if (!DecodeDisabledList(bytes, text) || text.find(L'\0') != std::wstring::npos) return false;
		constexpr auto spaces = L" \t\v\f\x85\xA0\u1680\u2000\u2001\u2002\u2003\u2004\u2005\u2006\u2007"
			L"\u2008\u2009\u200A\u2028\u2029\u202F\u205F\u3000";
		folders.clear();
		for (size_t i = 0; i < text.size();)
		{
			size_t end = text.find_first_of(L"\r\n", i);
			std::wstring_view line(text.data() + i, (end == std::wstring::npos ? text.size() : end) - i);
			size_t first = line.find_first_not_of(spaces);
			if (first != std::wstring::npos)
			{
				auto name = line.substr(first, line.find_last_not_of(spaces) - first + 1);
				// 引号内保留实际目录名。旧版直接写出首尾空白，兼顾原名和手工缩进。
				if (name.starts_with(L'"'))
				{
					if (name.size() < 3 || name.find(L'"', 1) != name.size() - 1) return false;
					folders.emplace(name.substr(1, name.size() - 2));
				}
				else
				{
					folders.emplace(name);
					if (line.size() != name.size()) folders.emplace(line);
				}
			}
			else if (!line.empty())
				folders.emplace(line);
			if (end == std::wstring::npos) break;
			i = end + 1;
		}
		return true;
	}

	inline bool ReadDisabledFolders(const wchar_t* path, DisabledFolders& folders)
	{
		HANDLE handle = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (handle == INVALID_HANDLE_VALUE)
		{
			// 初次启动允许没有清单。清单存在但未读完时不能按“全部启用”处理。
			if (GetLastError() != ERROR_FILE_NOT_FOUND) return false;
			folders.clear();
			return true;
		}
		std::unique_ptr<void, decltype(&CloseHandle)> file(handle, CloseHandle);
		LARGE_INTEGER size;
		if (!GetFileSizeEx(handle, &size) || size.QuadPart < 0 || size.QuadPart > 16 * 1024 * 1024) return false;
		std::string bytes(size.LowPart, 0);
		DWORD read = 0;
		return ReadFile(handle, bytes.data(), size.LowPart, &read, nullptr) && read == size.LowPart &&
			ParseDisabledFolders(bytes, folders);
	}

	// 下游游戏接口仍使用 ANSI 路径。禁止替换字符或近似映射把一个目录变成另一个目录。
	inline bool ModPathToAnsi(const wchar_t* path, std::string& result)
	{
		char ansi[MAX_PATH];
		wchar_t check[MAX_PATH];
		if (!WideCharToMultiByte(CP_ACP, 0, path, -1, ansi, MAX_PATH, nullptr, nullptr) ||
			!MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, ansi, -1, check, MAX_PATH) ||
			wcscmp(path, check)) return false;
		result = ansi;
		return true;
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
