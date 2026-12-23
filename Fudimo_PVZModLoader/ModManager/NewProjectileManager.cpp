#include "NewProjectileManager.h"
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../ModInterface/INewProjectile.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"

ProjectileDefinition* gNewProjectileDefinition = nullptr;

void NewProjectileManager::InitNewProjectile()
{
	std::vector<INewProjectile*>& aINewProjectiles = gModManager->getINewProjectiles();
	gNewProjectileDefinition = new ProjectileDefinition[aINewProjectiles.size() + NUM_PROJECTILES];
	memcpy(gNewProjectileDefinition, gProjectileDefinition, sizeof(ProjectileDefinition) * NUM_PROJECTILES);
	WriteMemoryType(0x0046D3AB, (uintptr_t)gNewProjectileDefinition);
	WriteMemoryType(0x0046E578, (uintptr_t)gNewProjectileDefinition);
	WriteMemoryType(0x0046CFE1, (uintptr_t)&gNewProjectileDefinition[0].mDamage);
	WriteMemoryType(0x0046D79C, (uintptr_t)&gNewProjectileDefinition[0].mDamage);
	WriteMemoryType(0x0046E076, (uintptr_t)&gNewProjectileDefinition[0].mDamage);
	gProjectileDefinition = gNewProjectileDefinition;
	for (size_t i = 0; i < aINewProjectiles.size(); i++)
	{
		gNewProjectileDefinition[NUM_PROJECTILES + i] = aINewProjectiles[i]->GetProjectileDef();
		gNewProjectileDefinition[NUM_PROJECTILES + i].mProjectileType = (ProjectileType)(NUM_PROJECTILES + i);
	}

}
