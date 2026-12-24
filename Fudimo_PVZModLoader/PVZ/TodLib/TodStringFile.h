#pragma once
#include "../PVZForward.h"
#ifndef __TODSTRINGFILE_H__
#define __TODSTRINGFILE_H__

#include "../SexyAppFramework/Rect.h"
#include "../SexyAppFramework/Color.h"
#include "../SexyAppFramework/Common.h"
#include "TodCommon.h"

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
};

//extern int gTodStringFormatCount;				//[0x69DE4C]
//extern TodStringListFormat* gTodStringFormats;	//[0x69DA34]
//extern TodStringListFormat gTodDefaultStringFormats[2];  //0x6A5190

//void						TodStringListSetColors(TodStringListFormat* theFormats, int theCount);
//void						TodWriteStringSetFormat(const SexyChar* theFormat, TodStringListFormat& theCurrentFormat);
//bool						TodStringListReadName(const SexyChar*& thePtr, std::string& theName);
//bool						TodStringListReadValue(const SexyChar*& thePtr, SexyString& theValue);
bool						TodStringListReadItems(const SexyChar* theFileText);
//bool						TodStringListReadFile(const char* theFileName);
//void						TodStringListLoad(const char* theFileName);
//SexyString					TodStringListFind(const SexyString& theName);
SexyString					TodStringTranslate(const SexyString& theString);
//SexyString					TodStringTranslate(const SexyChar* theString);
//bool						TodStringListExists(const SexyString& theString);
//void						TodStringRemoveReturnChars(SexyString& theString);
//bool						CharIsSpaceInFormat(SexyChar theChar, const TodStringListFormat& theCurrentFormat);
//int							TodWriteString(Sexy::Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength);
//int							TodWriteWordWrappedHelper(Sexy::Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength, int theMaxChars);
//int							TodDrawStringWrappedHelper(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification, bool drawString);
void						TodDrawStringWrapped(Sexy::Graphics* g, const SexyString& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification);

#endif  //__TODSTRINGFILE_H__

PakInterfaceBase* GetPakPtr_TodStringFile();  // 0x518D60

PFILE* p_fopen_TodStringFile();  // 0x518DD0

bool TodStringListReadName(const char*& thePtr, std_string_PVZ& theName);  // 0x518E40

void TodStringRemoveReturnChars(std_string_PVZ& theString);  // 0x518F60

bool TodStringListReadValue(const char*& thePtr, std_string_PVZ& theValue);  // 0x518FB0

bool TodStringListReadFile();  // 0x519240

void TodStringListLoad();  // 0x519390

std_string_PVZ TodStringListFind(const std_string_PVZ& theName);  // 0x519410

bool TodStringListExists(const std_string_PVZ& theName);  // 0x5196C0

void TodWriteStringSetFormat(const char* theFormat, TodStringListFormat& theCurrentFormat);  // 0x5197B0

int TodWriteString(Sexy::Graphics* g, const std_string_PVZ& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength);  // 0x519870

int TodDrawStringWrappedHelper(Sexy::Graphics* g, const std_string_PVZ& theText, const Sexy::Rect& theRect, Sexy::Font* theFont, DrawStringJustification theJustification, bool drawString, Sexy::Color theColor);  // 0x519B50
