#pragma once
#include "../PVZForward.h"
#include "../std_string_PVZ.h"
float RandRangeFloat(float theMin, float theMax);

class std_string_PVZ;
typedef std_string_PVZ SexyString;
typedef char SexyChar;

namespace Sexy
{
class StringEqualNoCase
{
public:
	bool operator()(const std_string_PVZ& s1, const std_string_PVZ& s2) const;
};
}

namespace Sexy
{
class StringGreaterNoCase
{
public:
	bool operator()(const std_string_PVZ& s1, const std_string_PVZ& s2) const;
};
}

namespace Sexy
{
class StringLessNoCase
{
public:
	bool operator()(const std_string_PVZ& s1, const std_string_PVZ& s2) const;
};
}

namespace Sexy
{
class WStringLessNoCase
{
public:
	unsigned char mReserved0[0x1];

};
}

namespace Sexy { int Rand(); }  // 0x5AF3F0

namespace Sexy { void SRand(unsigned long theSeed); }  // 0x5AF420

namespace Sexy { bool CheckFor98Mill(); }  // 0x5AF430

namespace Sexy { bool CheckForVista(); }  // 0x5AF4E0

namespace Sexy { std_string_PVZ GetAppDataFolder(); }  // 0x5AF590

namespace Sexy { void SetAppDataFolder(const std_string_PVZ& thePath); }  // 0x5AF5C0

namespace Sexy { std_string_PVZ URLEncode(const std_string_PVZ& theString); }  // 0x5AF6C0

namespace Sexy { std_string_PVZ StringToUpper(const std_string_PVZ& theString); }  // 0x5AF980

namespace Sexy { std_string_PVZ StringToLower(const std_string_PVZ& theString); }  // 0x5AFA30

namespace Sexy { std_wstring_PVZ StringToWString(const std_string_PVZ& theString); }  // 0x5AFAE0

namespace Sexy { std_string_PVZ WStringToString(const std_wstring_PVZ& theWString); }  // 0x5AFBB0

namespace Sexy { std_string_PVZ&& SexyStringToString(std_string_PVZ& aString, const std_string_PVZ& theSString); }  // 0x5AFC50

namespace Sexy { std_string_PVZ&& ToSexyString(std_string_PVZ& aSString, const std_wstring_PVZ& theWString); }  // 0x5AFC80

namespace Sexy { std_wstring_PVZ&& ToWString(std_wstring_PVZ& aWString, const std_string_PVZ& theSString); }  // 0x5AFCA0

namespace Sexy { std_string_PVZ&& ToSexyString(std_string_PVZ& aSString, const std_string_PVZ& theString); }  // 0x5AFCC0

namespace Sexy { std_string_PVZ Trim(const std_string_PVZ& theString); }  // 0x5AFCE0

namespace Sexy { void SetNumberLocale(const std_string_PVZ& theLocaleString); }  // 0x5B01B0

namespace Sexy { std_string_PVZ CommaSeperate(int theVal); }  // 0x5B0280

namespace Sexy { std_string_PVZ GetCurDir(); }  // 0x5B0430

namespace Sexy { std_string_PVZ GetFullPath(const std_string_PVZ& theRelPath); }  // 0x5B04B0

namespace Sexy { std_string_PVZ GetPathFrom(const std_string_PVZ& theRelPath, const std_string_PVZ& theDir); }  // 0x5B0520

namespace Sexy { bool Deltree(const std_string_PVZ& thePath); }  // 0x5B0540

namespace Sexy { bool FileExists(const std_string_PVZ& theFileName); }  // 0x5B0820

namespace Sexy { void MkDir(const std_string_PVZ& thePath); }  // 0x5B0890

namespace Sexy { std_string_PVZ GetFileName(const std_string_PVZ& thePath); }  // 0x5B09B0

namespace Sexy { std_string_PVZ GetFileDir(const std_string_PVZ& thePath); }  // 0x5B09D0

namespace Sexy { std_string_PVZ RemoveTrailingSlash(const std_string_PVZ& theDirectory); }  // 0x5B09F0

namespace Sexy { std_string_PVZ AddTrailingSlash(const std_string_PVZ& theDirectory); }  // 0x5B0A80

namespace Sexy { std_string_PVZ XMLDecodeString(const std_string_PVZ& theString); }  // 0x5B11A0

namespace Sexy { std_wstring_PVZ XMLDecodeString(const std_wstring_PVZ& theString); }  // 0x5B1460

namespace Sexy { std_string_PVZ Upper(const std_string_PVZ& _data); }  // 0x5B1710

namespace Sexy { int StrFindNoCase(const char* theStr, const char* theFind); }  // 0x5B1800

namespace Sexy { void SMemW(void*& _Dst, void* _Src, unsigned int _Size); }  // 0x5BAF90

namespace Sexy { void SMemWStr(void*& _Dst, const std_string_PVZ& theString); }  // 0x5BAFA0

namespace Sexy { void SMemR(void*& _Src, void* _Dst, unsigned int _Size); }  // 0x5BAFE0

namespace Sexy { void SMemRStr(void*& _Src, const std_string_PVZ& theString); }  // 0x5BAFF0
