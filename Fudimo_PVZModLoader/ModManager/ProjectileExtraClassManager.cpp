#include "ProjectileExtraClassManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../PtrAPI.h"
#include <tchar.h>

ProjectileExtraClassManager* gProjectileExtraClassManager = nullptr;

void ProjectileExtraClassManager::Init()
{
	gProjectileExtraClassManager = new ProjectileExtraClassManager();
	HookBegin((LPVOID)0x00407D40, [](Register& reg) {
		Board* board = (Board*)reg.ebp;
		gProjectileExtraClassManager->mProjectileExtraClassData = new uint8_t[gModManager->getProjectileExtraClassAllSize() * board->mProjectiles.mMaxSize];
		}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x004087FA, [](Register& reg) {
		Board* board = (Board*)reg.ebp;
		if (gProjectileExtraClassManager->mProjectileExtraClassData)
		{
			delete[] gProjectileExtraClassManager->mProjectileExtraClassData;
		}
		});
}

uint8_t* ProjectileExtraClassManager::getProjectileExtraClassData()
{
	return mProjectileExtraClassData;
}
