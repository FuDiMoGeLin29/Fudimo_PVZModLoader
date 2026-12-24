#pragma once
#include "Image.h"
#include "../PVZForward.h"
#include "SharedImage.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
enum ResType
{
	ResType_Image,
	ResType_Sound,
	ResType_Font,
};
}

namespace Sexy
{
class BaseRes
{
public:
	Sexy::ResType mType;	// +0x4
	std_string_PVZ mId;	// +0x8
	std_string_PVZ mResGroup;	// +0x24
	std_string_PVZ mPath;	// +0x40
	UnknownClass<0xC> mXMLAttributes;	// +0x5C
	bool mFromProgram;	// +0x68

	BaseRes();  // 0x511330
	virtual ~BaseRes();  // 0x5111A0
	virtual void DeleteResource() = 0;
};
}

namespace Sexy
{
class FontRes : public Sexy::BaseRes
{
public:
	Sexy::Font* mFont;	// +0x6C
	Sexy::Image* mImage;	// +0x70
	std_string_PVZ mImagePath;	// +0x74
	std_string_PVZ mTags;	// +0x90
	bool mSysFont;	// +0xAC
	bool mBold;	// +0xAD
	bool mItalic;	// +0xAE
	bool mUnderline;	// +0xAF
	bool mShadow;	// +0xB0
	int mSize;	// +0xB4

	virtual ~FontRes();  // 0x5B38B0
	virtual void DeleteResource() override;  // 0x5B39D0
};
}

namespace Sexy
{
class ImageRes : public Sexy::BaseRes
{
public:
	Sexy::SharedImageRef mImage;	// +0x6C
	std_string_PVZ mAlphaImage;	// +0x78
	std_string_PVZ mAlphaGridImage;	// +0x94
	std_string_PVZ mVariant;	// +0xB0
	bool mAutoFindAlpha;	// +0xCC
	bool mPalletize;	// +0xCD
	bool mA4R4G4B4;	// +0xCE
	bool mA8R8G8B8;	// +0xCF
	bool mDDSurface;	// +0xD0
	bool mPurgeBits;	// +0xD1
	bool mMinimizeSubdivisions;	// +0xD2
	int mRows;	// +0xD4
	int mCols;	// +0xD8
	unsigned long mAlphaColor;	// +0xDC
	Sexy::AnimInfo mAnimInfo;	// +0xE0

	ImageRes();  // 0x511250
	virtual ~ImageRes();  // 0x5113C0
	virtual void DeleteResource() override;  // 0x5B3990
};
}

namespace Sexy
{
class ResourceManager
{
public:
	UnknownClass<0xC> mLoadedGroups;	// +0x4
	PVZResourceMap mImageMap;	// +0x10
	PVZResourceMap mSoundMap;	// +0x1C
	PVZResourceMap mFontMap;	// +0x28
	Sexy::XMLParser* mXMLParser;	// +0x34
	std_string_PVZ mError;	// +0x38
	bool mHasFailed;	// +0x54
	Sexy::SexyAppBase* mApp;	// +0x58
	std_string_PVZ mCurResGroup;	// +0x5C
	std_string_PVZ mDefaultPath;	// +0x78
	std_string_PVZ mDefaultIdPrefix;	// +0x94
	bool mAllowMissingProgramResources;	// +0xB0
	bool mAllowAlreadyDefinedResources;	// +0xB1
	bool mHadAlreadyDefinedError;	// +0xB2
	UnknownClass<0xC> mResGroupMap;	// +0xB4
	void* mCurResGroupList;	// +0xC0
	UnknownClass<0x8> mCurResGroupListItr;	// +0xC4
	using ResMap = PVZResourceMap;
	using BaseRes = Sexy::BaseRes;
	using ImageRes = Sexy::ImageRes;
	using SoundRes = Sexy::SoundRes;
	using FontRes = Sexy::FontRes;
	using ResType = Sexy::ResType;
	bool ParseResourcesFile(const std_string_PVZ& theFilename);

	ResourceManager(Sexy::SexyAppBase* theApp);  // 0x5B3A10
	virtual bool ParseCommonResource(Sexy::XMLElement& theElement, Sexy::BaseRes* theRes, PVZResourceMap& theMap);  // 0x5B41C0
	virtual bool ParseSoundResource(Sexy::XMLElement& theElement);  // 0x5B4710
	virtual bool ParseImageResource(Sexy::XMLElement& theElement);  // 0x5B4A90
	virtual bool ParseFontResource(Sexy::XMLElement& theElement);  // 0x5B5A00
	virtual bool ParseSetDefaults(Sexy::XMLElement& theElement);  // 0x5B6000
	virtual bool ParseResources();  // 0x5B6280
	virtual void DeleteResources(PVZResourceMap& theMap, const std_string_PVZ& theGroup);  // 0x5B3E00
	virtual void DeleteResources(const std_string_PVZ& theGroup);  // 0x5B3ED0
	virtual bool DoLoadImage(Sexy::ImageRes* theRes);  // 0x5B7030
	virtual bool DoLoadFont(Sexy::FontRes* theRes);  // 0x5B76B0
	virtual bool DoLoadSound(Sexy::SoundRes* theRes);  // 0x5B7550
	virtual ~ResourceManager();  // 0x5B3BC0
	virtual bool LoadNextResource();  // 0x5B7C80
	virtual void ResourceLoadedHook(Sexy::BaseRes* theRes);  // vftable + 0x34
	virtual void StartLoadResources(const std_string_PVZ& theGroup);  // 0x5B7DA0
	virtual bool LoadResources(const std_string_PVZ& theGroup);  // 0x5B7E00
	virtual Sexy::SharedImageRef GetImageThrow(const std_string_PVZ& theId);  // vftable + 0x40
	virtual int GetSoundThrow(const std_string_PVZ& theId);  // 0x5B81F0
	virtual Sexy::Font* GetFontThrow(const std_string_PVZ& theId);  // 0x5B8330
	bool IsGroupLoaded(const std_string_PVZ& theGroup);  // 0x5B3D10
	static void DeleteMap(PVZResourceMap& theMap);  // 0x5B3D50
	std_string_PVZ GetErrorText();  // 0x5B3F20
	bool HadError();  // 0x5B3F50
	bool Fail(const std_string_PVZ& theErrorText);  // 0x5B3F60
	bool DoParseResources();  // 0x5B6700
	bool LoadAlphaGridImage(Sexy::ImageRes* theRes, Sexy::DDImage* theImage);  // 0x5B6C60
	bool LoadAlphaImage(Sexy::ImageRes* theRes, Sexy::DDImage* theImage);  // 0x5B6EA0
	void DeleteImage(const std_string_PVZ& theName);  // 0x5B7490
	Sexy::SharedImageRef LoadImageA(const std_string_PVZ& theName);  // 0x5B74A0
	Sexy::Font* LoadFont(const std_string_PVZ& theName);  // 0x5B7C00
	static int GetNumResources(const std_string_PVZ& theGroup, PVZResourceMap& theMap);  // 0x5B7E70
	int GetNumImages(const std_string_PVZ& theGroup);  // 0x5B7F30
	int GetNumSounds(const std_string_PVZ& theGroup);  // 0x5B7F40
	int GetNumFonts(const std_string_PVZ& theGroup);  // 0x5B7F50
	int GetNumResources(const std_string_PVZ& theGroup);  // 0x5B7F60
	Sexy::Font* GetFont(const std_string_PVZ& theId);  // 0x5B7F90
	bool ReplaceImage(const std_string_PVZ& theId);  // 0x5B8470
};
}

namespace Sexy
{
class ResourceManagerException
{
public:
	unsigned char mReserved4[0x8];
	std_string_PVZ what;	// +0xC

	ResourceManagerException(const std_string_PVZ& theWhat);  // 0x5B3920
	virtual ~ResourceManagerException();
};
}

namespace Sexy
{
class SoundRes : public Sexy::BaseRes
{
public:
	int mSoundId;	// +0x6C
	double mVolume;	// +0x70
	int mPanning;	// +0x78
	unsigned char mReserved7C[0x4];

	virtual ~SoundRes();
	virtual void DeleteResource() override;  // 0x5B39A0
};
}

void ReadIntVector(const std_string_PVZ& theVal, PVZVector<int>& theVector);  // 0x5B49C0
