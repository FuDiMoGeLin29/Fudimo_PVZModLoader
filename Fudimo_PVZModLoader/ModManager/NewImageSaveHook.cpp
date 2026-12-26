#include "NewImageSaveHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "FudimoIModResource.h"
#include "../PtrAPI.h"
#include <tchar.h>
#include "ExtraClassSyncFuncs.h"
#include <string>
#include <vector>
#include "HasWarning.h"

namespace
{
	constexpr int IMAGE_NONE_ID = Sexy::RESOURCE_ID_MAX;
	constexpr int FIRST_MOD_IMAGE = IMAGE_NONE_ID + 1;

	// 原有格式每张覆盖贴图都带一份映射表，空贴图同样有表。只在当前记录内查找。
	// 图片编号沿用原存档顺序。图片和字体注册关闭后，运行时加载的音效只会追加在末尾。
	struct ResourceVariables
	{
		const std::vector<NewImage>& mImages;
		const std::vector<ModFont::Registration>& mFonts;
		std::deque<ModAudio::Sample>& mSounds;

		void* Resolve(Sexy::ResourceId theId, Sexy::ResType theType) const
		{
			if (theId < FIRST_MOD_IMAGE) return nullptr;
			size_t i = theId - FIRST_MOD_IMAGE;
			if (i < mImages.size())
				return theType == Sexy::ResType_Image ? mImages[i].mReturnNewImage : nullptr;
			i -= mImages.size();
			if (i < mFonts.size())
				return theType == Sexy::ResType_Font ? mFonts[i].mOutput : nullptr;
			i -= mFonts.size();
			if (i < mSounds.size() && theType == Sexy::ResType_Sound)
				return &mSounds[i].Variable();
			return nullptr;
		}

		int Find(void* theValue) const
		{
			int anId = FIRST_MOD_IMAGE;
			for (auto& anImage : mImages)
			{
				auto aVariable = anImage.mReturnNewImage;
				if (aVariable && *aVariable && *aVariable == theValue) return anId;
				++anId;
			}
			for (auto& aFont : mFonts)
			{
				if (aFont.mOutput && *aFont.mOutput && *aFont.mOutput == theValue) return anId;
				++anId;
			}
			for (auto& aSound : mSounds)
			{
				if (aSound.Variable() >= 0 && aSound.Variable() == (int)theValue) return anId;
				++anId;
			}
			return IMAGE_NONE_ID;
		}
	};

	ResourceVariables GetVariables()
	{
		auto aResource = gModManager->getIModResource();
		return { gModManager->getNewImages(), aResource->GetFonts().GetRegistrations(), aResource->GetCatalog().mSounds };
	}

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

void* Sexy::ResolveModResource(ResourceId theId, ResType theType)
{
	if (!gModManager || !gModManager->getIModResource()) return nullptr;
	return GetVariables().Resolve(theId, theType);
}

void NewImageSaveHook::Init()
{
	// 1051 GetIdByVariable 查表未命中才会执行 mov eax, RESOURCE_ID_MAX。
	// 直接读取当前回填值，避免把已经释放或重新加载的资源缓存进原版静态表。
	HookBegin((LPVOID)0x47FCD0, [](Register& reg) {
		reg.eax = GetVariables().Find(*(void**)(reg.ebp + 8));
		}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x481690, [](Register& reg) {
		if (SyncModImage((SaveGameContext*)reg.ebx, *(Sexy::Image**)reg.edi, gModManager->getNewImages()))
		{
			reg.eip = Asm_Ret(0);
		}
		});
}
