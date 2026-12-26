#pragma once
#include "Color.h"
#include "DescParser.h"
#include "Font.h"
#include "../PVZForward.h"
#include "Point.h"
#include "Rect.h"
#include "SharedImage.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class ActiveFontLayer
{
public:
	Sexy::FontLayer* mBaseFontLayer;	// +0x4
	Sexy::Image* mScaledImage;	// +0x8
	bool mOwnsImage;	// +0xC
	UnknownClass<0xC> mScaledCharImageRects;	// +0x10

	ActiveFontLayer();  // 0x58CEA0
	ActiveFontLayer(const Sexy::ActiveFontLayer& theActiveFontLayer);  // 0x58CF10
	virtual ~ActiveFontLayer();  // 0x58CFA0
};
}

namespace Sexy
{
class CharData
{
public:
	Sexy::Rect mImageRect;	// +0x0
	Sexy::Point mOffset;	// +0x10
	UnknownClass<0xC> mKerningOffsets;	// +0x18
	int mWidth;	// +0x24
	int mOrder;	// +0x28

	CharData();  // 0x588F20
	~CharData();  // 0x589400
};
}

namespace Sexy
{
class FontData : public Sexy::DescParser
{
public:
	bool mInitialized;	// +0x6C
	int mRefCount;	// +0x70
	Sexy::SexyAppBase* mApp;	// +0x74
	int mDefaultPointSize;	// +0x78
	UnknownClass<0xC> mCharMap;	// +0x7C
	UnknownClass<0xC> mFontLayerList;	// +0x88
	UnknownClass<0xC> mFontLayerMap;	// +0x94
	std_string_PVZ mSourceFile;	// +0xA0
	std_string_PVZ mFontErrorHeader;	// +0xBC

	FontData();  // 0x589420
	virtual ~FontData();  // 0x589560
	virtual bool Error(const std_string_PVZ& theError) override;  // 0x589760
	virtual bool HandleCommand(const Sexy::ListDataElement& theParams) override;  // 0x589C60
	void Ref();  // 0x589740
	void DeRef();  // 0x589750
	bool DataToLayer(Sexy::DataElement* theSource, Sexy::FontLayer** theFontLayer);  // 0x589930
	bool GetColorFromDataElement(Sexy::DataElement* theElement, const Sexy::Color& theColor);  // 0x589A80
	bool Load(Sexy::SexyAppBase* theSexyApp, const std_string_PVZ& theFontDescFileName);  // 0x58C980
	bool LoadLegacy(Sexy::Image* theFontImage, const std_string_PVZ& theFontDescFileName);  // 0x58CAB0
};
}

namespace Sexy
{
class FontLayer
{
public:
	Sexy::FontData* mFontData;	// +0x0
	UnknownClass<0xC> mExtendedInfo;	// +0x4
	std_string_PVZ mLayerName;	// +0x10
	UnknownClass<0x10> mRequiredTags;	// +0x2C
	UnknownClass<0x10> mExcludedTags;	// +0x3C
	UnknownClass<0xC> mCharDataMap;	// +0x4C
	Sexy::Color mColorMult;	// +0x58
	Sexy::Color mColorAdd;	// +0x68
	Sexy::SharedImageRef mImage;	// +0x78
	std_string_PVZ mImageFileName;	// +0x84
	int mDrawMode;	// +0xA0
	Sexy::Point mOffset;	// +0xA4
	int mSpacing;	// +0xAC
	int mMinPointSize;	// +0xB0
	int mMaxPointSize;	// +0xB4
	int mPointSize;	// +0xB8
	int mAscent;	// +0xBC
	int mAscentPadding;	// +0xC0
	int mHeight;	// +0xC4
	int mDefaultHeight;	// +0xC8
	int mLineSpacingOffset;	// +0xCC
	int mBaseOrder;	// +0xD0
	bool mUseAlphaCorrection;	// +0xD4

	FontLayer(Sexy::FontData* theFontData);  // 0x588F60
	FontLayer(const Sexy::FontLayer& theFontLayer);  // 0x589100
	Sexy::CharData* GetCharData(char theChar);  // 0x5892A0
	~FontLayer();  // 0x58C860
};
}

namespace Sexy
{
class ImageFont : public Sexy::Font
{
public:
	Sexy::FontData* mFontData;	// +0x14
	int mPointSize;	// +0x18
	UnknownClass<0x10> mTagVector;	// +0x1C
	bool mActivateAllLayers;	// +0x2C
	bool mActiveListValid;	// +0x2D
	UnknownClass<0xC> mActiveLayerList;	// +0x30
	unsigned char mReserved3C[0x4];
	double mScale;	// +0x40
	bool mForceScaledImagesWhite;	// +0x48
	unsigned char mReserved49[0x7];

	ImageFont();  // 0x58D010
	ImageFont(Sexy::SexyAppBase* theSexyApp, const std_string_PVZ& theFontDescFileName);  // 0x58D0E0
	ImageFont(const Sexy::ImageFont& theImageFont);  // 0x58D1C0
	ImageFont(Sexy::Image* theFontImage, const std_string_PVZ& theFontDescFileName);  // 0x58D280
	virtual void GenerateActiveFontLayers();  // 0x58D410
	[[deprecated("Use DrawStringExFix")]]
	virtual void DrawStringEx(Sexy::Graphics* theArg1, int theArg2, int theArg3, const std_string_PVZ& theArg4, const Sexy::Color& theArg5, const Sexy::Rect* theArg6, PVZList<Sexy::Rect>* theArg7, int* theArg8);  // vftable + 0x34
	void DrawStringExFix(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect* theClipRect = nullptr, PVZList<Rect>* theDrawnAreas = nullptr, int* theWidth = nullptr);
	virtual void SetPointSize(int thePointSize);  // 0x58EB50
	virtual int GetPointSize();  // 0x58EB70
	virtual void SetScale(double theScale);  // 0x58EB60
	virtual int GetDefaultPointSize();  // 0x58EB80
	virtual bool AddTag(const std_string_PVZ& theTagName);  // 0x58EB90
	virtual bool RemoveTag(const std_string_PVZ& theTagName);  // 0x58EC30
	virtual bool HasTag(const std_string_PVZ& theTagName);  // 0x58ED40
	virtual std_string_PVZ GetDefine(const std_string_PVZ& theName);  // 0x58EDB0
	virtual void Prepare();  // 0x58EE10
	virtual void WriteToCache(const std_string_PVZ& theFilePath, const std_string_PVZ& theCacheName);  // 0x58F730
	virtual ~ImageFont();  // 0x58D360
	[[deprecated("Use StringWidthFix")]]
	virtual int StringWidth(const std_string_PVZ& theString) override;  // 0x58DF70
	virtual int CharWidth(char theChar) override;  // 0x58E270
	virtual int CharWidthKern(char theChar, char thePrevChar) override;  // 0x58DFF0
	[[deprecated("Use DrawStringFix")]]
	virtual void DrawString(Sexy::Graphics* g, int theX, int theY, const std_string_PVZ& theString, const Sexy::Color& theColor, const Sexy::Rect& theClipRect) override;  // 0x58EAB0
	virtual Sexy::ImageFont* Duplicate() override;  // 0x58EAE0
	char GetMappedChar(char theChar);  // 0x58DF00
	static Sexy::ImageFont* ReadFromCache(const std_string_PVZ& theFilePath, const std_string_PVZ& theCacheName);  // 0x58EE30
};
}

namespace Sexy
{
class RenderCommand
{
public:
	Sexy::Image* mImage;	// +0x0
	int mDest[2];	// +0x4
	int mSrc[4];	// +0xC
	int mMode;	// +0x1C
	Sexy::Color mColor;	// +0x20
	bool mUseAlphaCorrection;	// +0x30
	Sexy::RenderCommand* mNext;	// +0x34

};
}
