#pragma once
#include "../PVZForward.h"

namespace Sexy
{
enum EncodingType
{
	ASCII,
	UTF_8,
	UTF_16,
	UTF_16_LE,
	UTF_16_BE,
};
}

namespace Sexy
{
enum GetCharReturnType
{
	SUCCESSFUL,
	INVALID_CHARACTER,
	END_OF_FILE,
	FAILURE,
};
}

namespace Sexy
{
class EncodingParser
{
public:
	PFILE* mFile;	// +0x4
	UnknownClass<0x10> mBufferedText;	// +0x8
	void* mGetCharFunc;	// +0x18
	bool mForcedEncodingType;	// +0x1C
	bool mFirstChar;	// +0x1D
	bool mByteSwap;	// +0x1E

	EncodingParser();  // 0x5BB050
	virtual ~EncodingParser();  // 0x5BB0A0
	virtual void SetEncodingType(Sexy::EncodingType theEncoding);  // 0x5BB110
	virtual bool OpenFile(const std_string_PVZ& theFileName);  // 0x5BB650
	virtual bool CloseFile();  // 0x5BB780
	virtual bool EndOfFile();  // 0x5BB7B0
	virtual void SetStringSource(const std_wstring_PVZ& theString);  // 0x5BB7F0
	virtual Sexy::GetCharReturnType GetChar(wchar_t* theChar);  // 0x5BB880
	virtual bool PutChar(const wchar_t& theChar);  // 0x5BB920
	virtual bool PutString(const std_wstring_PVZ& theString);  // 0x5BB940
	bool GetAsciiChar(wchar_t* theChar, bool* error);  // 0x5BB180
	bool GetUTF8Char(wchar_t* theChar, bool* error);  // 0x5BB1D0
	bool GetUTF16Char(wchar_t* theChar, bool* error);  // 0x5BB3D0
	bool GetUTF16LEChar(wchar_t* theChar, bool* error);  // 0x5BB4F0
	bool GetUTF16BEChar(wchar_t* theChar, bool* error);  // 0x5BB590
};
}

int GetUTF8Char(const char** theBuffer, int theLen, wchar_t* theChar);  // 0x5D5F20
