#include "ExtraClassManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../PtrAPI.h"
#include <tchar.h>

ExtraClassManager* gExtraClassManager = nullptr;

void ExtraClassManager::Init()
{
	gExtraClassManager = new ExtraClassManager();
	HookBegin((LPVOID)0x00407D40, [](Register& reg) {
		Board* board = (Board*)reg.ebp;
		gExtraClassManager->mProjectileExtraClassData = new uint8_t[gModManager->getProjectileExtraClassAllSize() * board->mProjectiles.mMaxSize];
		}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x004087FA, [](Register& reg) {
		Board* board = (Board*)reg.ebp;
		if (gExtraClassManager->mProjectileExtraClassData)
		{
			delete[] gExtraClassManager->mProjectileExtraClassData;
		}
		});
	HookBegin((LPVOID)0x0044545E, [](Register& reg) {
		ReanimationHolder* theReanimationHolder = (ReanimationHolder*)reg.esi;
		gExtraClassManager->mReanimationExtraClassData = new uint8_t[gModManager->getReanimationExtraClassAllSize() * theReanimationHolder->mReanimations.mMaxSize];
		});
	HookBegin((LPVOID)0x00473573, [](Register& reg) {
		ReanimationHolder* theReanimationHolder = (ReanimationHolder*)reg.ebx;
		if (gExtraClassManager->mReanimationExtraClassData)
		{
            delete[] gExtraClassManager->mReanimationExtraClassData;
		}
		});

}

uint8_t* ExtraClassManager::getProjectileExtraClassData()
{
	return mProjectileExtraClassData;
}

uint8_t* ExtraClassManager::getReanimationExtraClassData()
{
	return mReanimationExtraClassData;
}

