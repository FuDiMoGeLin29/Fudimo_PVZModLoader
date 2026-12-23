#pragma once
#include "../PVZ/PVZ.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModInterface/IObjectSave.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "ModInformation.h"
#include "ExtraClassManager.h"
#include <functional>


template<typename T>
void SyncObjectExtraClassData(SaveGameContext* theSaveGameContext, DataArray<T>* theObjects,
	ExtraClassManager& theExtraClass,
	const std::map<std::string, std::vector<IObjectSave<T>*>>& theSaves,
	ObjectSaveFormat theFormat
);

#include "ExtraClassSyncFuncs.cpp"
