#include "TodDebug.h"
#include "TodCommon.h"
#include "TodStringFile.h"
#include "../PakLib/PakInterface.h"
#include <fstream>

using namespace Sexy;

static_assert(sizeof(TodStringListFormat) == 0x20, "1051 string format layout");
int& gTodStringFormatCount = *reinterpret_cast<int*>(0x69DE4C);
TodStringListFormat*& gTodStringFormats = *reinterpret_cast<TodStringListFormat**>(0x69DA34);
TodStringListFormat (&gTodDefaultStringFormats)[2] = *reinterpret_cast<TodStringListFormat (*)[2]>(0x6A5190);

void TodStringListSetColors(TodStringListFormat* theFormats, int theCount)
{
	// Inlined at 0x44E907 when LawnApp installs its own formats.
	gTodStringFormats = theFormats;
	gTodStringFormatCount = theFormats && theCount > 0 ? theCount : 0;
}

bool CharIsSpaceInFormat(SexyChar theChar, const TodStringListFormat& theCurrentFormat)
{
	return theChar == ' ' || (theChar == '\n' && TestBit(theCurrentFormat.mFormatFlags, TOD_FORMAT_IGNORE_NEWLINES));
}

bool TodStringListReadName(const SexyChar*& thePtr, std::string& theName)
{
	SexyString aName;
	if (!TodStringListReadName(thePtr, aName)) return false;
	theName.assign(aName.c_str(), aName._Mysize);
	return true;
}

bool TodStringListReadItems(const SexyChar* theFileText)
{
	uintptr_t func = 0x519080;
	bool result;
	_asm
	{
		push theFileText;
		call func;
		add esp, 4;
		mov result, al;
	}
	return result;
}

bool TodStringListReadFile(const char* theFileName)
{
	if (!theFileName || !*theFileName) return false;

	// 0x518DD0 has a hard-coded filename. Use the same pak interface for custom paths.
	std::string aText;
	if (auto aPak = GetPakPtr_TodStringFile())
	{
		auto aClose = [aPak](PFILE* theFile) { aPak->FClose(theFile); };
		std::unique_ptr<PFILE, decltype(aClose)> aFile(aPak->FOpen(theFileName, "rb"), aClose);
		if (!aFile || aPak->FSeek(aFile.get(), 0, SEEK_END) != 0) return false;
		int aSize = aPak->FTell(aFile.get());
		if (aSize <= 0 || aPak->FSeek(aFile.get(), 0, SEEK_SET) != 0) return false;
		aText.resize(aSize);
		if (aPak->FRead(&aText[0], 1, aSize, aFile.get()) != aText.size()) return false;
	}
	else
	{
		std::ifstream aFile(theFileName, std::ios::binary | std::ios::ate);
		std::streamoff aSize = aFile.tellg();
		if (aSize <= 0 || aSize > INT_MAX) return false;
		aText.resize(static_cast<size_t>(aSize));
		if (!aFile.seekg(0).read(&aText[0], aSize)) return false;
	}
	return TodStringListReadItems(aText.c_str());
}

void TodStringListLoad(const char* theFileName)
{
	if (TodStringListReadFile(theFileName)) return;
	std::string aMessage = "Failed to load string list file '";
	aMessage += theFileName ? theFileName : "";
	aMessage += '\'';
	TodErrorMessageBox(aMessage.c_str());
}

// These compatibility overloads deliberately forward to the original 1051 functions.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4995 4996)
#endif
int TodWriteWordWrappedHelper(Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat,
	int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength, int theMaxChars)
{
	if (theOffset < 0 || theOffset > theMaxChars) return -1;
	if (theLength > theMaxChars - theOffset)
	{
		theLength = theMaxChars - theOffset;
		if (theLength == 0) return -1;
	}
	return TodWriteString(g, theString, theX, theY, theCurrentFormat, theWidth, theJustification, drawString, theOffset, theLength);
}

int TodDrawStringWrappedHelper(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont,
	const Color& theColor, DrawStringJustification theJustification, bool drawString)
{
	return TodDrawStringWrappedHelper(g, theText, theRect, theFont, theJustification, drawString, theColor);
}

int TodGetStringWrappedHeight(int theWidth, const SexyString& theText, Font* theFont)
{
	if (!theFont || theWidth <= 0) return 0;
	return TodDrawStringWrappedHelper(nullptr, TodStringTranslate(theText), Rect(0, 0, theWidth, 0),
		theFont, DS_ALIGN_LEFT, false, Color::Black);
}

void TodDrawStringWrapped(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification)
{
	uintptr_t func = 0x51A040;

	_asm
	{
		push theJustification;
		mov esi,theColor;
		push theFont;
		mov ebx,theRect;
		mov edx,theText;
		push g;
		call func;
		add esp, 0xC;
	}
}
#ifdef _MSC_VER
#pragma warning(pop)
#endif
