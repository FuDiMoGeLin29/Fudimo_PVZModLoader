#pragma once
#include "../PVZForward.h"

class ReanimAtlasImage
{
public:
	int mX;	// +0x0
	int mY;	// +0x4
	int mWidth;	// +0x8
	int mHeight;	// +0xC
	Sexy::Image* mOriginalImage;	// +0x10

};

class ReanimAtlas
{
public:
	ReanimAtlasImage mImageArray[64];	// +0x0
	int mImageCount;	// +0x500
	Sexy::MemoryImage* mMemoryImage;	// +0x504

	ReanimAtlas();  // 0x470250
	int PickAtlasWidth();  // 0x470370
	bool ImageFits(int theImageCount, const Sexy::Rect& rectTest, int theMaxWidth);  // 0x470420
	bool ImageFindPlaceOnSide(ReanimAtlasImage* theAtlasImageToPlace, int theImageCount, int theMaxWidth, bool theToRight);  // 0x4704C0
	void ArrangeImages(int& theAtlasWidth, int& theAtlasHeight);  // 0x470580
	void ReanimAtlasCreate(ReanimatorDefinition* theReanimDef);  // 0x470680
};

Sexy::MemoryImage* ReanimAtlasMakeBlankMemoryImage(int theWidth, int theHeight);  // 0x470290

bool sSortByNonIncreasingHeight(const ReanimAtlasImage& image1, const ReanimAtlasImage& image2);  // 0x470340
