#include "ReanimatorCacheHook.h"
#include "../HookAsm/HookAsm.h"
#include "NewPlantManager.h"
#include "../PVZ/PVZ.h"
#include "../PtrAPI.h"

void ReanimatorCacheHook::InitHooks()
{
	//Hook ReanimatorCacheInitialize
	HookBegin((LPVOID)0x46FDC0, [](Register& reg) {
		ReanimatorCache* aReanimatorCache = (ReanimatorCache*)reg.edx;
		LawnApp* theApp = ReadPtr(LawnApp*, 0x6A9EC0);
		for (size_t i = 0; i < NewPlantManager::gNewPlantImages.size(); i++)
		{
			NewPlantManager::gNewPlantImages[i] = nullptr;
		}
		});
	//Hook ReanimatorCacheDispose
	HookBegin((LPVOID)0x46FED0, [](Register& reg) {
		ReanimatorCache* aReanimatorCache = (ReanimatorCache*)reg.eax;
		LawnApp* theApp = ReadPtr(LawnApp*, 0x6A9EC0);
		for (size_t i = 0; i < NewPlantManager::gNewPlantImages.size(); i++)
		{
			delete NewPlantManager::gNewPlantImages[i];
			NewPlantManager::gNewPlantImages[i] = nullptr;
		}
		});
	//Hook ReanimatorCache::DrawCachedPlant
	HookBegin((LPVOID)0x00470010, [](Register& reg) {
		int aSeedType = (int)reg.esi;
		if (aSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			if ((size_t)(aSeedType - (SEED_ZOMBIE_IMP + 1)) >= NewPlantManager::gNewPlantImages.size())
			{
				reg.eip = 0x4700A6;
				return;
			}
			Sexy::MemoryImage*& aImage = NewPlantManager::gNewPlantImages[aSeedType - (SEED_ZOMBIE_IMP + 1)];
			if (aImage == nullptr)
			{
				aImage = ReanimatorCache::MakeCachedPlantFrame((SeedType)aSeedType, DrawVariation::VARIATION_NORMAL);
			}
			reg.edi = (int32_t)aImage;
			reg.eip = aImage ? 0x470028 : 0x4700A6;
			return;
		}
		});
}
