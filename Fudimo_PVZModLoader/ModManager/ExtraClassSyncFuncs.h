#pragma once
#include "../PVZ/PVZ.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModInterface/IObjectSave.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "ModInformation.h"
#include <functional>


template<typename T>
void SyncObjectExtraClassData(SaveGameContext* theSaveGameContext, DataArray<T>* theObjects,
	std::function<size_t(const char* theModId)> getModObjectExtraClassSize,
	std::function<void* (int theObjectIndex, const char* theModId)> getObjectExtraClassPointer,
	std::function<std::vector<IObjectSave<T>*>& (const char* theModId)> getObjectSaves,
	std::function<void(size_t theSize, const char* theModId)> setModObjectExtraClassSize,
	std::function<void(int theObjectIndex, const void* theData, size_t theSize, const char* theModId)> setObjectExtraClassData
);

template<typename T>
void SyncNewObjectStartType(SaveGameContext* theSaveGameContext, LawnApp* theApp,
	std::function<int(ModInformation& theMod)> getNewObjectStartType,
	std::function<bool(T*&)> IterateObjects,
	std::function<int(T*)> getObjectType,
	int theNumObjectType,
	std::function<void(T*)> ObjectDie,
	std::function<void(T*, int)> setObjectType
);

#include "ExtraClassSyncFuncs.cpp"