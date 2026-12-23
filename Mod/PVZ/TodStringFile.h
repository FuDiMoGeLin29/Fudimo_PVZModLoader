#ifndef __TODSTRINGFILE_H__
#define __TODSTRINGFILE_H__

#include "Rect.h"
#include "Color.h"
#include "Common.h"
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