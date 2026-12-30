#pragma once
#include "ModInformation.h"

namespace ModArtwork
{
	// 这里只保留列表显示需要的缩略图。像素布局与 1051 的 MemoryImage 相同。
	struct Picture
	{
		int mWidth = 0;
		int mHeight = 0;
		std::vector<unsigned long> mPixels;
	};

	bool Load(const ModInformation& theMod, const std::string& theName, int theWidth, int theHeight, Picture& theImage);
	bool LoadDefaultIcon(Picture& theImage);
}
