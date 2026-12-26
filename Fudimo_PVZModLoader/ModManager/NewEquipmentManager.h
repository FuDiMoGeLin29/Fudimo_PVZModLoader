#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewZombieEquipment.h"
#include "../ModInterface/INewMagnetItem.h"

namespace NewEquipmentManager
{
	HelmType Register(INewHelm* theHelm, ModInformation* theMod);
	ShieldType Register(INewShield* theShield, ModInformation* theMod);
	MagnetItemType Register(INewMagnetItem* theItem, ModInformation* theMod);
	void Update(Zombie* theZombie);
	void Update(Plant* thePlant);
	bool Init();
}
