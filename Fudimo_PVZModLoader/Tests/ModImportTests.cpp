// Link this file against the Mod SDK only. These functions execute inside 1051.
#include "PVZ/PVZ.h"
#include "PVZ/AlmanacDialog.h"

extern "C" __declspec(dllexport) void CheckImports(AlmanacDialog* dialog, Challenge* challenge, GridItem* item, LawnMower* mower)
{
	int x = 0, y = 0;
	ZombieType z = AlmanacDialog::GetZombieType(0);
	dialog->ShowPlant(SEED_PEASHOOTER);
	dialog->ShowZombie(z);
	dialog->GetZombiePosition(z, x, y);
	challenge->InitZombieWavesFromList(&z, 1);
	item->GridItemInitialize(x, y, GRIDITEM_GRAVESTONE);
	mower->LawnMowerInitialize(y, LAWNMOWER_LAWN);
}

