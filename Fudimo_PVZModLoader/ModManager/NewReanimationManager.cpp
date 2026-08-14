#include "NewReanimationManager.h"
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../ModInterface/INewReanimation.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"

ReanimationParams* gNewLawnReanimationParams = nullptr;

void NewReanimationManager::InitNewReanimation()
{
	auto aINewReanimations = gModManager->getINewReanimations();
	gNewLawnReanimationParams = new ReanimationParams[NUM_REANIMS + aINewReanimations.size()];
	memcpy(gNewLawnReanimationParams, gLawnReanimationArray, NUM_REANIMS * sizeof(ReanimationParams));
	WriteMemoryType(0x0047377E, (int)(NUM_REANIMS + aINewReanimations.size()));
	WriteMemoryType(0x4737A5, (uintptr_t)gNewLawnReanimationParams);
	WriteMemoryType(0x004737F5, (uintptr_t)&gNewLawnReanimationParams[0].mReanimFileName);
	WriteMemoryType(0x004814F3, (int)(NUM_REANIMS + aINewReanimations.size() - 1));
	WriteMemoryType(0x0048153C, (int)(NUM_REANIMS + aINewReanimations.size()));
	for (size_t i = 0; i < aINewReanimations.size(); i++)
	{
		gNewLawnReanimationParams[i + NUM_REANIMS] = aINewReanimations[i]->GetReanimationParams();
	}
}
