#include "NewImageSaveHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../PtrAPI.h"
#include <tchar.h>
#include "ExtraClassSyncFuncs.h"
#include <string>
#include <vector>
#include "HasWarning.h"

namespace
{
	constexpr int IMAGE_NONE_ID = 626;
	constexpr int FIRST_MOD_IMAGE = IMAGE_NONE_ID + 1;

	// 原有格式每张覆盖贴图都带一份映射表，空贴图同样有表。只在当前记录内查找。
	bool SyncImageString(SaveGameContext* theSave, std::string& theText, int theLimit)
	{
		int aSize = (int)theText.size();
		theSave->SyncInt(aSize);
		if (theSave->mFailed || aSize < 0 || aSize > theLimit) return false;
		if (theSave->mReading) theText.resize(aSize);
		theSave->SyncBytes(theText.data(), aSize);
		return !theSave->mFailed;
	}

	// 返回 true 时，图片已经恢复或读取失败，无须再查原版资源表。
	bool SyncModImage(SaveGameContext* theSave, Sexy::Image*& theImage, const std::vector<NewImage>& theImages)
	{
		int aCount = (int)theImages.size();
		theSave->SyncInt(aCount);
		if (aCount < 0 || aCount > DATA_ARRAY_MAX_SIZE) theSave->mFailed = true;
		std::vector<NewImage> aSaved;
		for (int i = 0; i < aCount && !theSave->mFailed; i++)
		{
			NewImage aRecord = theSave->mReading ? NewImage() : theImages[i];
			uint8_t aFilename = aRecord.mIsUseFilename;
			int aId = FIRST_MOD_IMAGE + i;
			if (!SyncImageString(theSave, aRecord.mModId, MAX_SYNCED_MOD_ID_SIZE)) theSave->mFailed = true;
			theSave->SyncBytes(&aFilename, sizeof(aFilename));
			if (aFilename > 1 || !SyncImageString(theSave, aRecord.mImageIdOrFilename, 32768)) theSave->mFailed = true;
			theSave->SyncInt(aId);
			if (aId != FIRST_MOD_IMAGE + i) theSave->mFailed = true;
			if (theSave->mReading)
			{
				aRecord.mIsUseFilename = aFilename != 0;
				aSaved.push_back(aRecord);
			}
		}
		if (!theSave->mReading) return theSave->mFailed;

		theImage = nullptr;
		int aPosition = theSave->mBuffer.mReadBitPos;
		int aId = IMAGE_NONE_ID;
		theSave->SyncInt(aId);
		if (theSave->mFailed || aId < 0 || aId >= FIRST_MOD_IMAGE + (int)aSaved.size())
		{
			theSave->mFailed = true;
			return true;
		}
		if (aId < IMAGE_NONE_ID)
		{
			// 原版图片仍由原版 SyncImage 处理。
			theSave->mBuffer.mReadBitPos = aPosition;
			return false;
		}
		if (aId == IMAGE_NONE_ID) return true;

		const auto& aKey = aSaved[aId - FIRST_MOD_IMAGE];
		for (const auto& aCurrent : theImages)
		{
			if (aCurrent.mIsUseFilename == aKey.mIsUseFilename &&
				aCurrent.mImageIdOrFilename == aKey.mImageIdOrFilename && aCurrent.mModId == aKey.mModId &&
				aCurrent.mReturnNewImage && *aCurrent.mReturnNewImage)
			{
				theImage = *aCurrent.mReturnNewImage;
				return true;
			}
		}
		HasWarning::ConfirmCleanup();
		return true;
	}
}

void NewImageSaveHook::SkipImage(SaveGameContext* theSave)
{
	Sexy::Image* aDiscard = nullptr;
	if (!SyncModImage(theSave, aDiscard, gModManager->getNewImages()))
	{
		int aId = 0;
		theSave->SyncInt(aId);
	}
}

void NewImageSaveHook::Init()
{
	HookBegin((LPVOID)0x0047FC91, [](Register& reg) {
		if (reg.esi != IMAGE_NONE_ID) return;
		const auto& aImages = gModManager->getNewImages();
		for (size_t i = 0; i < aImages.size(); i++)
		{
			auto aImage = aImages[i].mReturnNewImage;
			if (aImage && *aImage)
			{
				int aKey = (int)*aImage;
				*res_map_int_int::op_find(aKey) = FIRST_MOD_IMAGE + (int)i;
			}
		}
		});
	HookBegin((LPVOID)0x481690, [](Register& reg) {
		if (SyncModImage((SaveGameContext*)reg.ebx, *(Sexy::Image**)reg.edi, gModManager->getNewImages()))
		{
			reg.eip = Asm_Ret(0);
		}
		});
}
