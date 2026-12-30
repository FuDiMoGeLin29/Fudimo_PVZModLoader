#include "ModIni.h"
#include "ModLoaderLogger.h"
#include <Windows.h>
#include <charconv>
#include <cmath>
#include <memory>

namespace ModIni
{
	using File = std::unique_ptr<void, decltype(&CloseHandle)>;

	std::string Trim(const std::string& theText)
	{
		size_t aStart = theText.find_first_not_of(" \t\r");
		if (aStart == std::string::npos) return {};
		return theText.substr(aStart, theText.find_last_not_of(" \t\r") - aStart + 1);
	}

	static bool Convert(std::string& theText, UINT theFrom, UINT theTo)
	{
		if (theText.empty()) return true;
		int aLength = (int)theText.size();
		int aCount = MultiByteToWideChar(theFrom, MB_ERR_INVALID_CHARS, theText.data(), aLength, nullptr, 0);
		if (!aCount) return false;
		std::wstring aWide(aCount, 0);
		if (!MultiByteToWideChar(theFrom, MB_ERR_INVALID_CHARS, theText.data(), aLength, aWide.data(), aCount)) return false;
		bool aUtf8 = theTo == CP_UTF8 || (theTo == CP_ACP && GetACP() == CP_UTF8);
		BOOL aLoss = FALSE;
		DWORD aFlags = aUtf8 ? WC_ERR_INVALID_CHARS : WC_NO_BEST_FIT_CHARS;
		int aSize = WideCharToMultiByte(theTo, aFlags, aWide.data(), aCount, nullptr, 0, nullptr, nullptr);
		if (!aSize) return false;
		theText.resize(aSize);
		return WideCharToMultiByte(theTo, aFlags, aWide.data(), aCount, theText.data(), aSize,
			nullptr, aUtf8 ? nullptr : &aLoss) == aSize && !aLoss;
	}

	static std::string Unescape(const std::string& theText, bool theAllowNewLine)
	{
		std::string aResult;
		for (size_t i = 0; i < theText.size(); ++i)
		{
			if (theText[i] == '\\' && i + 1 < theText.size() && (theText[i + 1] == '\\' || (theAllowNewLine && theText[i + 1] == 'n')))
				aResult += theText[++i] == 'n' ? '\n' : '\\';
			else aResult += theText[i];
		}
		return aResult;
	}

	Result Read(const std::string& thePath, std::vector<Entry>& theEntries, int theLimit, bool theManifest)
	{
		theEntries.clear();
		HANDLE aHandle = CreateFileA(thePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL, nullptr);
		if (aHandle == INVALID_HANDLE_VALUE)
		{
			auto anError = GetLastError();
			return anError == ERROR_FILE_NOT_FOUND || anError == ERROR_PATH_NOT_FOUND ? Result::Missing : Result::Invalid;
		}
		File aFile(aHandle, CloseHandle);
		LARGE_INTEGER aSize;
		if (!GetFileSizeEx(aHandle, &aSize) || aSize.QuadPart < 0 || aSize.QuadPart > theLimit) return Result::Invalid;
		std::string aText(aSize.LowPart, 0);
		DWORD aRead = 0;
		if (!ReadFile(aHandle, aText.data(), aSize.LowPart, &aRead, nullptr) || aRead != aSize.LowPart ||
			aText.find('\0') != std::string::npos) return Result::Invalid;
		if (aText.starts_with("\xEF\xBB\xBF")) aText.erase(0, 3);
		if (!Convert(aText, CP_UTF8, CP_UTF8)) return Result::Invalid;

		int aNumber = 0;
		std::string aSection;
		for (size_t i = 0; i < aText.size();)
		{
			size_t anEnd = aText.find_first_of("\r\n", i);
			std::string aLine = Trim(aText.substr(i, anEnd - i));
			i = anEnd == std::string::npos ? aText.size() : anEnd + 1;
			if (i < aText.size() && aText[i - 1] == '\r' && aText[i] == '\n') ++i;
			++aNumber;
			if (aLine.empty() || aLine.front() == ';' ||
				(aLine.front() == '#' && (theManifest || aLine.find('=') == std::string::npos))) continue;
			if (!theManifest && aLine.front() == '[' && aLine.back() == ']')
			{
				aSection = Trim(aLine.substr(1, aLine.size() - 2));
				if (aSection.empty() || aSection.size() > 1024 || !Convert(aSection, CP_UTF8, CP_ACP)) return Result::Invalid;
				continue;
			}
			auto anEqual = aLine.find('=');
			if (anEqual == std::string::npos || anEqual == 0 || theEntries.size() >= 16384)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s(%d): invalid entry", thePath.c_str(), aNumber);
				return Result::Invalid;
			}
			Entry e{ aSection, Trim(aLine.substr(0, anEqual)), Trim(aLine.substr(anEqual + 1)), aNumber };
			// 图片路径中的 \new.png 不是换行。非本机编码的可选图片不影响数据包加载。
			bool aPicture = theManifest && (!_stricmp(e.mKey.c_str(), "ModIcon") || !_stricmp(e.mKey.c_str(), "ModCover"));
			if (theManifest) e.mValue = Unescape(e.mValue, !aPicture);
			if (e.mKey.empty() || e.mKey.size() > 2048 || !Convert(e.mKey, CP_UTF8, CP_ACP)) return Result::Invalid;
			if (!Convert(e.mValue, CP_UTF8, CP_ACP))
			{
				if (!aPicture) return Result::Invalid;
				e.mValue.clear();
			}
			theEntries.push_back(std::move(e));
		}
		return Result::Ok;
	}

	bool Create(const std::string& thePath, const std::string& theText)
	{
		std::string aText = theText;
		if (!Convert(aText, CP_ACP, CP_UTF8) || aText.size() > 65536) return false;
		HANDLE aHandle = CreateFileA(thePath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (aHandle == INVALID_HANDLE_VALUE) return false;
		File aFile(aHandle, CloseHandle);
		DWORD aWritten = 0;
		return WriteFile(aHandle, aText.data(), (DWORD)aText.size(), &aWritten, nullptr) && aWritten == aText.size();
	}

	bool ParseInt(const std::string& theText, int& theValue)
	{
		auto anEnd = theText.data() + theText.size();
		auto aResult = std::from_chars(theText.data(), anEnd, theValue);
		return aResult.ec == std::errc() && aResult.ptr == anEnd;
	}

	bool ParseFloat(const std::string& theText, float& theValue)
	{
		auto anEnd = theText.data() + theText.size();
		auto aResult = std::from_chars(theText.data(), anEnd, theValue);
		return aResult.ec == std::errc() && aResult.ptr == anEnd && std::isfinite(theValue);
	}

	bool ParseBool(const std::string& theText, bool& theValue)
	{
		if (theText == "1" || !_stricmp(theText.c_str(), "true")) theValue = true;
		else if (theText == "0" || !_stricmp(theText.c_str(), "false")) theValue = false;
		else return false;
		return true;
	}

	bool ValidKey(const char* theName)
	{
		if (!theName || !*theName) return false;
		for (int i = 0; theName[i]; ++i)
		{
			char c = theName[i];
			if (i >= 128 || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
				c == '.' || c == '_' || c == '-')) return false;
		}
		return true;
	}
}
