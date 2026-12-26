#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewStoreItem.h"

namespace NewStoreManager
{
	StorePages Register(INewStorePage* thePage, ModInformation* theMod);
	StoreItem Register(INewStoreItem* theItem, ModInformation* theMod, StorePages thePage, int theSpot);
	int* PurchaseCount(PlayerInfo* thePlayer, int theType);
	bool Init();
}
