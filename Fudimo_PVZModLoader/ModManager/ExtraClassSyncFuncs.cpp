//#include "ExtraClassSyncFuncs.h"
#include "ModManager.h"
#include <tchar.h>
#include "HasWarning.h"
#include <Windows.h>
#include "../PVZ/PVZ.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModInterface/IObjectSave.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "ModInformation.h"
#include <functional>

template<typename T>
void SyncObjectExtraClassData(SaveGameContext* theSaveGameContext, DataArray<T>* theObjects,
	std::function<size_t(const char* theModId)> getModObjectExtraClassSize,
	std::function<void*(int theObjectIndex, const char* theModId)> getObjectExtraClassPointer,
	std::function<std::vector<IObjectSave<T>*>&(const char* theModId)> getObjectSaves,
	std::function<void(size_t theSize, const char* theModId)> setModObjectExtraClassSize,
	std::function<void(int theObjectIndex, const void* theData, size_t theSize, const char* theModId)> setObjectExtraClassData
)
{
	//bool theReadingHasWarning = false;
	if (!theSaveGameContext->mReading)
	{
		//ExtraClass
		int aModCount = gModManager->getMods().size();
		theSaveGameContext->SyncInt(aModCount);
		for (size_t j = 0; j < theObjects->mMaxUsedCount; j++)
		{
			for (int i = 0; i < aModCount; i++)
			{
				ModInformation& aCurrentMod = gModManager->getMods()[i];

				int aModIdSize = aCurrentMod.mModId.size();
				theSaveGameContext->SyncInt(aModIdSize);

				char* aModId = new char[aModIdSize];
				memcpy(aModId, aCurrentMod.mModId.c_str(), aModIdSize);
				theSaveGameContext->SyncBytes(aModId, aModIdSize);
				delete[] aModId;

				int aModExtraClassSize = getModObjectExtraClassSize(aCurrentMod.mModId.c_str());
				void* aExtraClassData = getObjectExtraClassPointer(j, aCurrentMod.mModId.c_str());
				theSaveGameContext->SyncInt(aModExtraClassSize);
				theSaveGameContext->SyncBytes(aExtraClassData, aModExtraClassSize);
				std::vector<IObjectSave<T>*>& aObjectSaves = getObjectSaves(aCurrentMod.mModId.c_str());
				int aObjectSaveCount = aObjectSaves.size();
				theSaveGameContext->SyncInt(aObjectSaveCount);
				for (int k = 0; k < aObjectSaveCount; k++)
				{
					uint8_t* aSaveData = nullptr;
					int aSaveSize = 0;
					aObjectSaves[k]->SavingData(aSaveData, aSaveSize, &theObjects->mBlock[j].mItem, gModManager->getIExtraClass());
					if (aSaveData && aSaveSize > 0)
					{
						theSaveGameContext->SyncInt(aSaveSize);
						theSaveGameContext->SyncBytes(aSaveData, aSaveSize);
					}
					else
					{
						int aZero = 0;
						theSaveGameContext->SyncInt(aZero);
					}
					aObjectSaves[k]->SavingDataFree(aSaveData);
				}
			}
		}
	}
	else
	{
		//ExtraClass
		int aModCount;
		theSaveGameContext->SyncInt(aModCount);
		for (size_t j = 0; j < theObjects->mMaxUsedCount; j++)
		{
			for (int i = 0; i < aModCount; i++)
			{
				int aModIdSize;
				theSaveGameContext->SyncInt(aModIdSize);

				char* aModId = new char[aModIdSize + 1];
				theSaveGameContext->SyncBytes(aModId, aModIdSize);
				aModId[aModIdSize] = '\0';

				int aModExtraClassSize;
				theSaveGameContext->SyncInt(aModExtraClassSize);
				uint8_t* aExtraClassData = new uint8_t[aModExtraClassSize];
				theSaveGameContext->SyncBytes(aExtraClassData, aModExtraClassSize);
				int aObjectSaveCount;
				theSaveGameContext->SyncInt(aObjectSaveCount);
				std::vector<std::vector<uint8_t>> aReadingDatas;
				std::vector<int> aReadingSizes;
				for (int k = 0; k < aObjectSaveCount; k++)
				{
					int aReadingSize;
					theSaveGameContext->SyncInt(aReadingSize);
					std::vector<uint8_t> aReadingData;
					if (aReadingSize > 0)
					{
						aReadingData.resize(aReadingSize);
						theSaveGameContext->SyncBytes(aReadingData.data(), aReadingSize);
					}
					aReadingDatas.push_back(aReadingData);
					aReadingSizes.push_back(aReadingSize);
				}

				ModInformation* aCurrentMod = gModManager->getModInformation(aModId);
				if (aCurrentMod == nullptr)
				{
					if (!gHasWarning)
					{
						MessageBox(0, _T("存在未知Mod的数据，已丢弃该数据的加载，若想保留数据，请在原版的\"继续游戏\"窗口点\"取消\""), _T("警告！"), MB_ICONWARNING);
						gHasWarning = true;
					}
				}
				else
				{
					setModObjectExtraClassSize(aModExtraClassSize, aModId);
					setObjectExtraClassData(j, aExtraClassData, aModExtraClassSize, aModId);
					std::vector<IObjectSave<T>*>& aObjectSaves = getObjectSaves(aModId);
					for (int k = 0; k < min(aObjectSaveCount, aObjectSaves.size()); k++)
					{
						aObjectSaves[k]->ReadingData(aReadingDatas[k].data(), aReadingSizes[k], &theObjects->mBlock[j].mItem, gModManager->getIExtraClass());
					}
				}
				delete[] aExtraClassData;
				delete[] aModId;
			}
		}
	}
}

template<typename T>
void SyncNewObjectStartType(SaveGameContext* theSaveGameContext, LawnApp* theApp,
	std::function<int(ModInformation& theMod)> getNewObjectStartType,
	std::function<bool(T*&)> IterateObjects,
	std::function<int(T*)> getObjectType,
	int theNumObjectType,
	std::function<void(T*)> ObjectDie,
	std::function<void(T*,int)> setObjectType
)
{
	//bool theReadingHasWarning = false;
	if (!theSaveGameContext->mReading)
	{
		int aModCount = gModManager->getMods().size();
		theSaveGameContext->SyncInt(aModCount);
		for (size_t i = 0; i < aModCount; i++)
		{
			ModInformation& aCurrentMod = gModManager->getMods()[i];

			int aModIdSize = aCurrentMod.mModId.size();
			theSaveGameContext->SyncInt(aModIdSize);

			char* aModId = new char[aModIdSize];
			memcpy(aModId, aCurrentMod.mModId.c_str(), aModIdSize);
			theSaveGameContext->SyncBytes(aModId, aModIdSize);
			delete[] aModId;

			int aNewObjectStartType = getNewObjectStartType(aCurrentMod);
			theSaveGameContext->SyncInt(aNewObjectStartType);
		}
	}
	else
	{
		std::vector<std::string> aModIds;
		std::vector<int> aNewObjectStartTypes;
		std::vector<bool> aIsHasThisMods;
		int aModCount;
		theSaveGameContext->SyncInt(aModCount);
		for (size_t i = 0; i < aModCount; i++)
		{
			int aModIdSize;
			theSaveGameContext->SyncInt(aModIdSize);

			char* aModId = new char[aModIdSize + 1];
			theSaveGameContext->SyncBytes(aModId, aModIdSize);
			aModId[aModIdSize] = '\0';
			aModIds.push_back(aModId);

			int aNewObjectStartType;
			theSaveGameContext->SyncInt(aNewObjectStartType);
			aNewObjectStartTypes.push_back(aNewObjectStartType);

			ModInformation* aCurrentMod = gModManager->getModInformation(aModId);
			if (aCurrentMod == nullptr)
			{
				if (!gHasWarning)
				{
					MessageBox(0, _T("存在未知Mod的数据，已丢弃该数据的加载，若想保留数据，请在原版的\"继续游戏\"窗口点\"取消\""), _T("警告！"), MB_ICONWARNING);
					gHasWarning = true;
				}
				aIsHasThisMods.push_back(false);
			}
			else
			{
				aIsHasThisMods.push_back(true);
			}
			delete[] aModId;
		}
		Board* aBoard = theApp->mBoard;
		T* aObject = nullptr;
		while (IterateObjects(aObject))
		{
			if (getObjectType(aObject) >= theNumObjectType)
			{
				for (size_t i = 0; i < aModCount; i++)
				{
					if (getObjectType(aObject) >= aNewObjectStartTypes[i] && ((i < aModCount - 1) ? getObjectType(aObject) < aNewObjectStartTypes[i + 1] : true))
					{
						if (!aIsHasThisMods[i])
						{
							ObjectDie(aObject);
						}
						else
						{
							ModInformation* aCurrentMod = gModManager->getModInformation(aModIds[i].c_str());
							int aStartIdOffset = (int)getObjectType(aObject) - aNewObjectStartTypes[i];
							setObjectType(aObject, (aCurrentMod->mNewProjectileStartType + aStartIdOffset));
						}
					}
				}
			}
		}
	}
}
