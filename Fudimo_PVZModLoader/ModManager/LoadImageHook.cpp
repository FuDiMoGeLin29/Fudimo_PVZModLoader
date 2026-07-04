#include "LoadImageHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../PtrAPI.h"
#include <direct.h>

void LoadImageHook::Init()
{
	HookBegin((LPVOID)0x47D963, [](Register& reg) {
		Sexy::ResourceManager* resources = (Sexy::ResourceManager*)reg.edi;
		LawnApp* aApp = ReadPtr(LawnApp*, 0x6A9EC0);
		Sexy::SharedImageRef sharedImageRef;
		std::vector<NewImage>& aNewImages = gModManager->getNewImages();
		char theDefault[MAX_PATH];
		_getcwd(theDefault, MAX_PATH);
		for (size_t i = 0; i < aNewImages.size(); i++)
		{
			ModInformation* aMod = gModManager->getModInformation(aNewImages[i].mModId.c_str());
			_chdir(aMod->mDllDirectory.c_str());
			if (aNewImages[i].mIsUseFilename)
			{
				*aNewImages[i].mReturnNewImage = (Sexy::Image*)aApp->GetImage(aNewImages[i].mImageIdOrFilename.c_str(), true);
			}
			else
			{
				*aNewImages[i].mReturnNewImage = (Sexy::Image*)resources->GetImageThrow(aNewImages[i].mImageIdOrFilename.c_str());
			}
		}
		_chdir(theDefault);
		});
}
