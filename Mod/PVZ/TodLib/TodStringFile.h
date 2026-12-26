#pragma once
#include "../PVZForward.h"
#ifndef __TODSTRINGFILE_H__
#define __TODSTRINGFILE_H__

#include "../SexyAppFramework/Rect.h"
#include "../SexyAppFramework/Color.h"
#include "../SexyAppFramework/Common.h"
#include "TodCommon.h"
#include <memory>

namespace Sexy
{
	class Font;
	class Graphics;
}

enum TodStringFormatFlag
{
	TOD_FORMAT_IGNORE_NEWLINES,
	TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM
};

class TodStringListFormat
{
public:
	const SexyChar*		mFormatName;			//+0x00
	Sexy::Font**		mNewFont;				//+0x04
	Sexy::Color			mNewColor;				//+0x08
	int					mLineSpacingOffset;		//+0x18
	unsigned int		mFormatFlags;			//+0x1C

	TodStringListFormat() : mFormatName(""), mNewFont(nullptr), mLineSpacingOffset(0), mFormatFlags(0) {}
	TodStringListFormat(const SexyChar* theFormatName, Sexy::Font** theFont = nullptr, const Sexy::Color& theColor = Sexy::Color(),
		int theLineSpacingOffset = 0, unsigned int theFormatFlags = 0)
		: mFormatName(theFormatName), mNewFont(theFont), mNewColor(theColor),
		  mLineSpacingOffset(theLineSpacingOffset), mFormatFlags(theFormatFlags) {}
};

// References to the live 1051 table. SetColors borrows the table and its names/fonts.
extern int& gTodStringFormatCount;                           // [0x69DE4C]
extern TodStringListFormat*& gTodStringFormats;              // [0x69DA34]
extern TodStringListFormat (&gTodDefaultStringFormats)[2];   // 0x6A5190

void TodStringListSetColors(TodStringListFormat* theFormats, int theCount);
void TodWriteStringSetFormat(const SexyChar* theFormat, TodStringListFormat& theCurrentFormat);  // 0x5197B0
bool CharIsSpaceInFormat(SexyChar theChar, const TodStringListFormat& theCurrentFormat);

// Only SexyString has the game's string layout. The std::string overload copies the result.
bool TodStringListReadName(const SexyChar*& thePtr, SexyString& theName);  // 0x518E40
bool TodStringListReadName(const SexyChar*& thePtr, std::string& theName);
void TodStringRemoveReturnChars(SexyString& theString);  // 0x518F60
bool TodStringListReadValue(const SexyChar*& thePtr, SexyString& theValue);  // 0x518FB0
bool TodStringListReadItems(const SexyChar* theFileText);  // 0x519080

// The parameterless 1051 entries always open Properties\LawnStrings.txt.
PakInterfaceBase* GetPakPtr_TodStringFile();  // 0x518D60
PFILE* p_fopen_TodStringFile();  // 0x518DD0
bool TodStringListReadFile();  // 0x519240
bool TodStringListReadFile(const char* theFileName);
void TodStringListLoad();  // 0x519390
void TodStringListLoad(const char* theFileName);

SexyString TodStringListFind(const SexyString& theName);  // 0x519410
bool TodStringListExists(const SexyString& theString);  // 0x5196C0
[[deprecated("Use TodStringTranslateFix")]]
SexyString TodStringTranslate(const SexyString& theString);  // 0x519520
[[deprecated("Use TodStringTranslateFix")]]
SexyString TodStringTranslate(const SexyChar* theString);  // 0x5195D0

[[deprecated("Use TodWriteStringFix")]]
int TodWriteString(Sexy::Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength);  // 0x519870
[[deprecated("Use TodWriteWordWrappedHelperFix")]]
int TodWriteWordWrappedHelper(Sexy::Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength, int theMaxChars);

// Keep both LawnProject's parameter order and the original SDK order.
[[deprecated("Use TodDrawStringWrappedHelperFix")]]
int TodDrawStringWrappedHelper(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification, bool drawString);
[[deprecated("Use TodDrawStringWrappedHelperFix")]]
int TodDrawStringWrappedHelper(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, DrawStringJustification theJustification, bool drawString, Sexy::Color theColor);  // 0x519B50
[[deprecated("Use TodGetStringWrappedHeightFix")]]
int TodGetStringWrappedHeight(int theWidth, const SexyString& theText, Sexy::Font* theFont);

// Preserve the 1051 entry point. For multibyte text use TodDrawStringWarppedFix.
#if !defined(_MSC_VER) || defined(__clang__) || defined(__INTELLISENSE__)
[[deprecated("Use TodDrawStringWarppedFix for multibyte text")]]
#endif
void TodDrawStringWrapped(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification);  // 0x51A040
#if defined(_MSC_VER) && !defined(__clang__) && !defined(__INTELLISENSE__)
// /sdl turns C4996 into an error, including CRT safety diagnostics. Keep those enabled.
#pragma warning(3: 4995)
#pragma deprecated(TodDrawStringWrapped)
#endif

SexyString TodStringTranslateFix(const SexyString& theString);
SexyString TodStringTranslateFix(const SexyChar* theString);
// Use the same width, font and string for measuring and drawing. The height
// includes every line even if the drawing rectangle clips part of the text.
void TodDrawStringWarppedFix(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification);
int TodDrawStringWrappedHelperFix(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification, bool drawString);
int TodDrawStringWrappedHelperFix(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, DrawStringJustification theJustification, bool drawString, Sexy::Color theColor);
int TodGetStringWrappedHeightFix(int theWidth, const SexyString& theText, Sexy::Font* theFont);
int TodWriteStringFix(Sexy::Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString = true, int theOffset = 0, int theLength = -1);
int TodWriteWordWrappedHelperFix(Sexy::Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength, int theMaxChars);

// For text shown on many frames, prepare once and reuse the same wrapped
// drawing code. The layout borrows its fonts. Reset it when the fonts change.
class TodWrappedText
{
public:
	TodWrappedText();
	~TodWrappedText();
	TodWrappedText(const TodWrappedText&) = delete;
	TodWrappedText& operator=(const TodWrappedText&) = delete;

	int SetText(const SexyString& theText, int theWidth, Sexy::Font* theFont, const Sexy::Color& theColor);

private:
	class Data;
	std::unique_ptr<Data> mData;
	friend void TodDrawStringWarppedFix(Sexy::Graphics*, const TodWrappedText&, const Sexy::Rect&, DrawStringJustification);
};

void TodDrawStringWarppedFix(Sexy::Graphics* g, const TodWrappedText& theText, const Sexy::Rect& theRect, DrawStringJustification theJustification);

#endif  //__TODSTRINGFILE_H__
