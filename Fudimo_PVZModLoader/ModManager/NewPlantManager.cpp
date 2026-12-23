#include "NewPlantManager.h"
#include "BoardTypeSave.h"
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewPlant.h"

PlantDefinition* gNewPlantDefinition = nullptr;

std::vector<Sexy::MemoryImage*> NewPlantManager::gNewPlantImages;

void NewPlantManager::InitNewPlant()
{
	std::vector<INewPlant*>& aINewPlants = gModManager->getINewPlants();
	gNewPlantDefinition = new PlantDefinition[aINewPlants.size() + SEED_ZOMBIE_IMP + 1]();
	gNewPlantImages.resize(aINewPlants.size());
	memcpy(gNewPlantDefinition, gPlantDefs, sizeof(PlantDefinition) * NUM_SEED_TYPES);
	WriteMemoryType(0x4024C0, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x45DCBF, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x45FF73, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x463F4A, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x465AFB, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x467C29, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x467C89, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x467DD3, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x4681E6, (uintptr_t)gNewPlantDefinition);
	WriteMemoryType(0x46F5F2, (uintptr_t)gNewPlantDefinition);

	WriteMemoryType(0x4662F8, (uintptr_t)&gNewPlantDefinition[0].mPlantImage);

	WriteMemoryType(0x439D63, (uintptr_t)&gNewPlantDefinition[0].mReanimationType);
	WriteMemoryType(0x43A049, (uintptr_t)&gNewPlantDefinition[0].mReanimationType);
	WriteMemoryType(0x45FF69, (uintptr_t)&gNewPlantDefinition[0].mReanimationType);
	WriteMemoryType(0x466290, (uintptr_t)&gNewPlantDefinition[0].mReanimationType);

	WriteMemoryType(0x467B99, (uintptr_t)&gNewPlantDefinition[0].mSeedCost);
	WriteMemoryType(0x467BA4, (uintptr_t)&gNewPlantDefinition[0].mSeedCost);

	WriteMemoryType(0x467E4E, (uintptr_t)&gNewPlantDefinition[0].mRefreshTime);
	WriteMemoryType(0x467E59, (uintptr_t)&gNewPlantDefinition[0].mRefreshTime);
	WriteMemoryType(0x486DF6, (uintptr_t)&gNewPlantDefinition[0].mRefreshTime);
	WriteMemoryType(0x486E02, (uintptr_t)&gNewPlantDefinition[0].mRefreshTime);
	WriteMemoryType(0x488F68, (uintptr_t)&gNewPlantDefinition[0].mRefreshTime);
	WriteMemoryType(0x488F79, (uintptr_t)&gNewPlantDefinition[0].mRefreshTime);

	WriteMemoryType(0x467C82, (uintptr_t)&gNewPlantDefinition[0].mPlantName);

	gPlantDefs = gNewPlantDefinition;
	for (size_t i = 0; i < aINewPlants.size(); i++)
	{
		gNewPlantDefinition[SEED_ZOMBIE_IMP + 1 + i] = aINewPlants[i]->GetPlantDef();
		gNewPlantDefinition[SEED_ZOMBIE_IMP + 1 + i].mSeedType = (SeedType)((SEED_ZOMBIE_IMP + 1) + i);
	}

	//PlayerInfo::SyncDetails 的两条写出路径分别调用 memcpy 和 fwrite。
	HookBegin((LPVOID)0x4693AC, [](Register& reg) {
		auto& aSource = *(const PottedPlant**)(reg.esp + 4);
		aSource = BoardTypeSave::PreparePottedPlant(aSource);
		});
	HookBegin((LPVOID)0x4693C5, [](Register& reg) {
		auto& aSource = *(const PottedPlant**)reg.esp;
		aSource = BoardTypeSave::PreparePottedPlant(aSource);
		});
	HookBegin((LPVOID)0x469349, [](Register& reg) {
		BoardTypeSave::RestorePottedPlant((PottedPlant*)reg.ebp);
		}, OriginalCodeLocation_Front);
}
