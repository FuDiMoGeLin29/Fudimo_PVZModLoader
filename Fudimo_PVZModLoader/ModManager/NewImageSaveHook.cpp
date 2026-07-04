#include "NewImageSaveHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../PtrAPI.h"
#include <tchar.h>
#include <map>
#include <string>
#include <vector>
#include "HasWarning.h"

std::map<int, NewImage> gResourceIdToNewImage;

void NewImageSaveHook::Init()
{
	HookBegin((LPVOID)0x0047FC91, [](Register& reg) {
		if (reg.esi == 626)
		{
			std::vector<NewImage>& aNewImages = gModManager->getNewImages();
			for (size_t i = 0; i < aNewImages.size(); i++)
			{
				*res_map_int_int::op_find(*(int*)aNewImages[i].mReturnNewImage) = 626 + 1 + i;
			}
		}
		});
	//Hook SyncImage
	HookBegin((LPVOID)0x481690, [](Register& reg) {
		SaveGameContext* aSaveGameContext = (SaveGameContext*)reg.ebx;
		Sexy::Image*& aImage = *(Sexy::Image**)reg.edi;
		std::vector<NewImage>& aNewImages = gModManager->getNewImages();
		if (!aSaveGameContext->mReading)
		{
			int aImageCount = aNewImages.size();
			aSaveGameContext->SyncInt(aImageCount);
			for (int i = 0; i < aImageCount; i++)
			{
				int aModIdSize = aNewImages[i].mModId.size();
				aSaveGameContext->SyncInt(aModIdSize);
				char* aModId = new char[aModIdSize];
				memcpy(aModId, aNewImages[i].mModId.c_str(), aModIdSize);
				aSaveGameContext->SyncBytes(aModId, aModIdSize);
				delete[] aModId;
				aSaveGameContext->SyncBytes(&aNewImages[i].mIsUseFilename, sizeof(bool));
				int aImageIdOrFilenameSize = aNewImages[i].mImageIdOrFilename.size();
				aSaveGameContext->SyncInt(aImageIdOrFilenameSize);
				char* aImageIdOrFilename = new char[aImageIdOrFilenameSize];
				memcpy(aImageIdOrFilename, aNewImages[i].mImageIdOrFilename.c_str(), aImageIdOrFilenameSize);
				aSaveGameContext->SyncBytes(aImageIdOrFilename, aImageIdOrFilenameSize);
				delete[] aImageIdOrFilename;
				int aResourceId = 626 + 1 + i;
				aSaveGameContext->SyncInt(aResourceId);
			}
		}
		else
		{ 
			int aImageCount;
			aSaveGameContext->SyncInt(aImageCount);
			for (int i = 0; i < aImageCount; i++)
			{
				int aModIdSize;
				aSaveGameContext->SyncInt(aModIdSize);
				char* aModId = new char[aModIdSize + 1];
				aSaveGameContext->SyncBytes(aModId, aModIdSize);
				aModId[aModIdSize] = '\0';
				bool aIsUseFilename;
				aSaveGameContext->SyncBytes(&aIsUseFilename, sizeof(bool));
				int aImageIdOrFilenameSize;
				aSaveGameContext->SyncInt(aImageIdOrFilenameSize);
				char* aImageIdOrFilename = new char[aImageIdOrFilenameSize + 1];
				aSaveGameContext->SyncBytes(aImageIdOrFilename, aImageIdOrFilenameSize);
				aImageIdOrFilename[aImageIdOrFilenameSize] = '\0';
				int aResourceId;
				aSaveGameContext->SyncInt(aResourceId);
				ModInformation* aModInfo = gModManager->getModInformation(aModId);
				if (aModInfo)
				{
					gResourceIdToNewImage[aResourceId] = NewImage(aIsUseFilename, aModId, aImageIdOrFilename, nullptr);
				}
				else
				{
					if (!gHasWarning)
					{
						gHasWarning = true;
						MessageBox(0, _T("存在未知Mod的数据，已丢弃该数据的加载，若想保留数据，请在原版的\"继续游戏\"窗口点\"取消\""), _T("警告！"), MB_ICONWARNING);
					}
				}
				delete[] aImageIdOrFilename;
				delete[] aModId;
			}
		}
		});
	//Hook SyncImage Reading
	HookBegin((LPVOID)0x004816BB,[](Register& reg) { 
		Sexy::Image*& aImage = *(Sexy::Image**)reg.edi;
		int aResourceId = (int)reg.eax;
		std::vector<NewImage>& aNewImages = gModManager->getNewImages();
		if (aResourceId > 626)
		{
			bool aIsAssignImage = false;
			for (size_t i = 0; i < aNewImages.size(); i++)
			{
				if (gResourceIdToNewImage[aResourceId].mIsUseFilename == aNewImages[i].mIsUseFilename &&
					gResourceIdToNewImage[aResourceId].mImageIdOrFilename == aNewImages[i].mImageIdOrFilename &&
					gResourceIdToNewImage[aResourceId].mModId == aNewImages[i].mModId)
				{
					aImage = *aNewImages[i].mReturnNewImage;
					aIsAssignImage = true;
					break;
				}
			}
			if (!aIsAssignImage)
			{
				aImage = nullptr;
				if (!gHasWarning)
				{
					gHasWarning = true;
					MessageBox(0, _T("存在未知Mod的数据，已丢弃该数据的加载，若想保留数据，请在原版的\"继续游戏\"窗口点\"取消\""), _T("警告！"), MB_ICONWARNING);
				}
			}
			reg.eip = 0x004816C6;
		}
		gResourceIdToNewImage.clear();
		});
}
