#pragma once
#include "PVZ/PVZ.h"
#include "PVZ/Lawn/ReanimationLawn.h"
#include "PVZ/SexyAppFramework/Graphics.h"
#include "PVZ/SexyAppFramework/MemoryImage.h"
#include "PVZ/TodLib/ReanimAtlas.h"
#include "PVZ/TodLib/Reanimator.h"
#include <Windows.h>
#include <algorithm>
#include <memory>
#include <new>

namespace ReanimAtlasTests
{
	struct Images
	{
		Sexy::MemoryImage mSmall;
		Sexy::MemoryImage mWide;
	};

	static bool Draw(Images& theImages, Sexy::MemoryImage* theTarget)
	{
		auto aFill = [](Sexy::MemoryImage& theImage, int theWidth, int theHeight, DWORD theColor) {
			theImage.Create(theWidth, theHeight);
			auto aBits = theImage.GetBits();
			if (!aBits)
				return false;
			std::fill_n(aBits, theWidth * theHeight, theColor);
			theImage.BitsChanged();
			return true;
		};
		if (!aFill(theImages.mSmall, 18, 12, 0xFF537A13) || !aFill(theImages.mWide, 260, 24, 0xFF3280C1))
			return false;

		// 1051 的 GetCurrentTrackImage 固定查找投石车的这条轨道。
		ReanimatorTransform aKeys[2][2];
		ReanimatorTrack aTracks[2];
		for (int i = 0; i < 2; ++i)
		{
			aTracks[i].mName = i == 0 ? "Zombie_catapult_pole" : "Wide";
			aTracks[i].mTransforms = aKeys[i];
			aTracks[i].mTransformCount = 2;
			for (auto& aKey : aKeys[i])
			{
				aKey.mTransX = 0;
				aKey.mTransY = i * 20.0f;
				aKey.mSkewX = aKey.mSkewY = 0;
				aKey.mScaleX = aKey.mScaleY = aKey.mAlpha = 1;
				aKey.mFrame = 0;
				aKey.mImage = i == 0 ? &theImages.mSmall : &theImages.mWide;
			}
		}

		ReanimatorDefinition aDef;
		ReanimAtlas aAtlas;
		aDef.mTracks = aTracks;
		aDef.mTrackCount = 2;
		aDef.mReanimAtlas = &aAtlas;
		aAtlas.ReanimAtlasCreate(&aDef);
		std::unique_ptr<Sexy::MemoryImage> aSheet(aAtlas.mMemoryImage);
		if (!aSheet || aAtlas.mImageCount != 1 || aAtlas.mImageArray[0].mOriginalImage != &theImages.mSmall ||
			reinterpret_cast<uintptr_t>(aKeys[0][0].mImage) != 1 || aKeys[1][0].mImage != &theImages.mWide)
			return false;

		Reanimation aAnim;
		aAnim.mReanimationType = REANIM_SUNFLOWER;
		aAnim.ReanimationInitialize(0, 0, &aDef);
		if (aAnim.GetCurrentTrackImage() != &theImages.mSmall)
			return false;
		Sexy::SexyTransform2D aMatrix;
		aAnim.GetTrackMatrix(0, aMatrix);
		if (aMatrix.m02 != 8.5f || aMatrix.m12 != 5.5f)
			return false;
		aAnim.GetTrackMatrix(1, aMatrix);
		if (aMatrix.m02 != 129.5f || aMatrix.m12 != 31.5f)
			return false;

		{
			Sexy::Graphics g(theTarget);
			aAnim.Draw(&g);
		}

		for (auto& aKey : aKeys[0])
			aKey.mImage = &theImages.mWide;
		if (aAnim.GetCurrentTrackImage() != &theImages.mWide)
			return false;
		for (auto& aKey : aKeys[0])
			aKey.mImage = nullptr;
		aAnim.GetTrackMatrix(0, aMatrix);
		return !aAnim.GetCurrentTrackImage() && aMatrix.m02 == -0.5f && aMatrix.m12 == -0.5f;
	}
}

// 只在开启大地址的 1051 测试副本中，从 LoadingCompleted 的游戏线程调用。
// 两个 Image 对象都必须落在高地址。像素缓冲区的位置不影响图集编号的判断。
static bool TestReanimAtlasHighImages(LawnApp* theApp)
{
	using namespace ReanimAtlasTests;
	auto aFree = [](void* theBlock) { VirtualFree(theBlock, 0, MEM_RELEASE); };
	std::unique_ptr<void, decltype(aFree)> aBlock(
		VirtualAlloc(nullptr, sizeof(Images), MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE), aFree);
	if (reinterpret_cast<uintptr_t>(aBlock.get()) < 0x80000000u)
		return false;

	auto aDestroy = [](Images* theImages) { std::destroy_at(theImages); };
	std::unique_ptr<Images, decltype(aDestroy)> aImages(
		::new (aBlock.get()) Images{ Sexy::MemoryImage(theApp), Sexy::MemoryImage(theApp) }, aDestroy);
	// 原版图集的三角形绘制会对颜色取整。把高地址结果与相同输入的低地址结果逐像素比较。
	Images aNormal{ Sexy::MemoryImage(theApp), Sexy::MemoryImage(theApp) };
	if (reinterpret_cast<uintptr_t>(&aNormal) >= 0x80000000u)
		return false;
	std::unique_ptr<Sexy::MemoryImage> aReference(ReanimatorCache::MakeBlankMemoryImage(320, 64));
	std::unique_ptr<Sexy::MemoryImage> aResult(ReanimatorCache::MakeBlankMemoryImage(320, 64));
	if (!aReference || !aResult || !Draw(aNormal, aReference.get()) || !Draw(*aImages, aResult.get()))
		return false;

	auto aPixels = aReference->GetBits();
	auto aHighPixels = aResult->GetBits();
	return aPixels && aHighPixels && (aPixels[5 * 320 + 5] >> 24) == 255 &&
		(aPixels[25 * 320 + 240] >> 24) == 255 && aPixels[5 * 320 + 5] != aPixels[25 * 320 + 240] &&
		std::equal(aPixels, aPixels + 320 * 64, aHighPixels);
}
