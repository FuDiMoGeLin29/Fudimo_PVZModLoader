#pragma once
#include <stdio.h>
#include <stddef.h>

// ---------------------------------------------------------------------------
// UI strings that contain Chinese characters.
//
// ENCODING: the project is compiled with code page 936 (there is no /utf-8
// switch, which would break the GBK PVZ sources), so Chinese text must be GBK.
// A source file that only contains ASCII can still carry GBK text by using
// byte escapes, which is what this header does. Do NOT paste UTF-8 Chinese into
// a plain ASCII source file: MSVC reads the file as GBK and the string becomes
// garbage (or eats the following characters).
//
// If a file has to contain literal Chinese, save that file as GBK/cp936 without
// BOM (see ARCHITECTURE.md section 2.3); never save it as UTF-8.
//
// All helpers write into a caller supplied buffer instead of returning
// std_string_PVZ by value: std_string_PVZ mirrors the VS2008 std::string layout
// and has no safe copy constructor.
// ---------------------------------------------------------------------------
namespace ModUiStrings
{
	// GBK bytes: page character 1 = B5 DA, page character 2 = D2 B3
	static const char* const PAGE_CHAR_1 = "\xB5\xDA";
	static const char* const PAGE_CHAR_2 = "\xD2\xB3";

	// GBK bytes for the mod mini game title
	static const char* const MOD_MINI_GAME_TITLE = "\xC3\xD4\xC4\xE3\xD3\xCE\xCF\xB7\xA3\xA8Mod\xA3\xA9";

	// GBK bytes for "page X / Y"
	inline void FormatPageOf(char* theBuffer, size_t theBufferSize, int thePage, int thePageCount)
	{
		sprintf_s(theBuffer, theBufferSize, "%s %d / %d %s", PAGE_CHAR_1, thePage, thePageCount, PAGE_CHAR_2);
	}

	// GBK bytes for "page N"
	inline void FormatPageTab(char* theBuffer, size_t theBufferSize, int thePageNumber)
	{
		sprintf_s(theBuffer, theBufferSize, "%s %d %s", PAGE_CHAR_1, thePageNumber, PAGE_CHAR_2);
	}

	// "N/M"
	inline void FormatCount(char* theBuffer, size_t theBufferSize, int theValue, int theTotal)
	{
		sprintf_s(theBuffer, theBufferSize, "%d/%d", theValue, theTotal);
	}
}
