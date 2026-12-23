#include "ModManager.h"
#include "NewZombieManager.h"
#include "BoardTypeSave.h"
#include <tchar.h>
#include "HasWarning.h"
#include <Windows.h>
#include "../PVZ/PVZ.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModInterface/IObjectSave.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "ModInformation.h"
#include <algorithm>
#include <type_traits>
#include <string>
#include <vector>

// 存档里读出的尺寸都要先做上限检查：只要有一项离谱就说明数据流已经对不上了，
// 继续解析只会越界/分配巨量内存，所以直接标记失败并退出。
constexpr int MAX_SYNCED_MOD_COUNT = 4096;
constexpr int MAX_SYNCED_MOD_ID_SIZE = 512;
constexpr int MAX_SYNCED_EXTRA_CLASS_SIZE = 1 << 20;
constexpr int MAX_SYNCED_OBJECT_SAVE_SIZE = 1 << 22;

// 读取一个 Mod id 字符串（存档中只存长度 + 字节，不存结尾的 '\0'）
static bool SyncReadModId(SaveGameContext* theSaveGameContext, std::string& theModId)
{
	int aModIdSize = 0;
	theSaveGameContext->SyncInt(aModIdSize);
	if (theSaveGameContext->mFailed || aModIdSize < 0 || aModIdSize > MAX_SYNCED_MOD_ID_SIZE)
	{
		theSaveGameContext->mFailed = true;
		return false;
	}
	theModId.resize((size_t)aModIdSize);
	if (aModIdSize > 0)
	{
		theSaveGameContext->SyncBytes(&theModId[0], aModIdSize);
	}
	return !theSaveGameContext->mFailed;
}

//可选块不存在时退回原读位置，旧档的下一项仍由原版读取。
static bool SyncOptionalHeader(SaveGameContext* theSave, int theMagic, bool theWrite)
{
	if (!theSave->mReading)
	{
		if (theWrite)
		{
			theSave->SyncInt(theMagic);
		}
		return theWrite && !theSave->mFailed;
	}
	auto& aBuffer = theSave->mBuffer;
	int aPosition = aBuffer.mReadBitPos;
	if (aPosition < 0 || aPosition > aBuffer.mDataBitSize - 32)
	{
		return false;
	}
	int aMagic = 0;
	theSave->SyncInt(aMagic);
	if (aMagic != theMagic || theSave->mFailed)
	{
		aBuffer.mReadBitPos = aPosition;
		return false;
	}
	return true;
}

// 动画的扩展数据先于原版定义和轨道写入。保留对象 ID，等原版还原指针后再回调。
template<typename T>
struct PendingObjectRead
{
	unsigned int mId;
	IObjectSave<T>* mSave;
	std::vector<uint8_t> mData;
};

template<typename T>
void SyncObjectExtraClassData(SaveGameContext* theSaveGameContext, DataArray<T>* theObjects,
	ExtraClassManager& theExtraClass,
	const std::map<std::string, std::vector<IObjectSave<T>*>>& theSaves,
	ObjectSaveFormat theFormat, std::vector<PendingObjectRead<T>>* thePending
)
{
	if (theSaveGameContext == nullptr || theSaveGameContext->mFailed || theObjects == nullptr || theObjects->mBlock == nullptr)
	{
		return;
	}

	const bool aUseObjectHeader = theFormat == ObjectSaveFormat::OBJ1;
	const std::vector<IObjectSave<T>*> aNoSaves;
	auto getObjectSaves = [&](const std::string& theModId) -> const std::vector<IObjectSave<T>*>& {
		auto aSave = theSaves.find(theModId);
		return aSave == theSaves.end() ? aNoSaves : aSave->second;
	};

	//场地物品、小推车和掉落物只保存注册过的 Mod，未注册时不占用存档空间。
	std::vector<ModInformation*> aMods;
	for (ModInformation& aMod : gModManager->getMods())
	{
		const char* aModId = aMod.mModId.c_str();
		if (!aUseObjectHeader || theExtraClass.getSize(aModId) != 0 || !getObjectSaves(aMod.mModId).empty())
		{
			aMods.push_back(&aMod);
		}
	}
	unsigned int aObjectCount = theObjects->mMaxUsedCount;
	if (aObjectCount > theObjects->mMaxSize)
	{
		theSaveGameContext->mFailed = true;
		return;
	}
	if (aUseObjectHeader && !SyncOptionalHeader(theSaveGameContext, 0x314A424F, !aMods.empty())) // OBJ1
	{
		return;
	}

	if (!theSaveGameContext->mReading)
	{
		//ExtraClass
		int aModCount = (int)aMods.size();
		theSaveGameContext->SyncInt(aModCount);
		for (unsigned int j = 0; j < aObjectCount; j++)
		{
			for (int i = 0; i < aModCount; i++)
			{
				ModInformation& aCurrentMod = *aMods[i];
				const char* aModId = aCurrentMod.mModId.c_str();

				int aModIdSize = (int)aCurrentMod.mModId.size();
				theSaveGameContext->SyncInt(aModIdSize);
				if (aModIdSize > 0)
				{
					theSaveGameContext->SyncBytes(const_cast<char*>(aModId), aModIdSize);
				}

				int aModExtraClassSize = (int)theExtraClass.getSize(aModId);
				void* aExtraClassData = theExtraClass.getPointer((int)j, aModId);
				theSaveGameContext->SyncInt(aModExtraClassSize);
				if (aModExtraClassSize > 0)
				{
					if (aExtraClassData == nullptr)
					{
						theSaveGameContext->mFailed = true;
						return;
					}
					theSaveGameContext->SyncBytes(aExtraClassData, aModExtraClassSize);
				}
				const std::vector<IObjectSave<T>*>& aObjectSaves = getObjectSaves(aCurrentMod.mModId);
				// 空槽仍保留原有的记录头，不能把已释放的对象交给 Mod。
				int aObjectSaveCount = (theObjects->mBlock[j].mID >> DATA_ARRAY_KEY_SHIFT) ? (int)aObjectSaves.size() : 0;
				theSaveGameContext->SyncInt(aObjectSaveCount);
				for (int k = 0; k < aObjectSaveCount; k++)
				{
					uint8_t* aSaveData = nullptr;
					int aSaveSize = 0;
					aObjectSaves[k]->SavingData(aSaveData, aSaveSize, &theObjects->mBlock[j].mItem, gModManager->getIExtraClass());
					if (aSaveSize < 0 || aSaveSize > MAX_SYNCED_OBJECT_SAVE_SIZE || (aSaveSize > 0 && !aSaveData))
					{
						aObjectSaves[k]->SavingDataFree(aSaveData);
						theSaveGameContext->mFailed = true;
						return;
					}
					if (aSaveData != nullptr && aSaveSize > 0)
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
		int aModCount = 0;
		theSaveGameContext->SyncInt(aModCount);
		if (aModCount < 0 || aModCount > MAX_SYNCED_MOD_COUNT)
		{
			theSaveGameContext->mFailed = true;
			return;
		}
		for (unsigned int j = 0; j < aObjectCount; j++)
		{
			theExtraClass.Clear((int)j);
			for (int i = 0; i < aModCount; i++)
			{
				std::string aModId;
				if (!SyncReadModId(theSaveGameContext, aModId))
				{
					return;
				}

				int aModExtraClassSize = 0;
				theSaveGameContext->SyncInt(aModExtraClassSize);
				if (aModExtraClassSize < 0 || aModExtraClassSize > MAX_SYNCED_EXTRA_CLASS_SIZE)
				{
					theSaveGameContext->mFailed = true;
					return;
				}
				std::vector<uint8_t> aExtraClassData((size_t)aModExtraClassSize);
				if (aModExtraClassSize > 0)
				{
					theSaveGameContext->SyncBytes(aExtraClassData.data(), aModExtraClassSize);
				}

				int aObjectSaveCount = 0;
				theSaveGameContext->SyncInt(aObjectSaveCount);
				if (aObjectSaveCount < 0 || aObjectSaveCount > MAX_SYNCED_MOD_COUNT)
				{
					theSaveGameContext->mFailed = true;
					return;
				}
				std::vector<std::vector<uint8_t>> aReadingDatas((size_t)aObjectSaveCount);
				std::vector<int> aReadingSizes((size_t)aObjectSaveCount, 0);
				for (int k = 0; k < aObjectSaveCount; k++)
				{
					int aReadingSize = 0;
					theSaveGameContext->SyncInt(aReadingSize);
					if (aReadingSize < 0 || aReadingSize > MAX_SYNCED_OBJECT_SAVE_SIZE)
					{
						theSaveGameContext->mFailed = true;
						return;
					}
					aReadingSizes[k] = aReadingSize;
					if (aReadingSize > 0)
					{
						aReadingDatas[k].resize((size_t)aReadingSize);
						theSaveGameContext->SyncBytes(aReadingDatas[k].data(), aReadingSize);
					}
				}

				if (theSaveGameContext->mFailed)
				{
					return;
				}
				auto& aSlot = theObjects->mBlock[j];
				if ((aSlot.mID >> DATA_ARRAY_KEY_SHIFT) == 0) continue;
				ModInformation* aCurrentMod = gModManager->getModInformation(aModId.c_str());
				if (aCurrentMod == nullptr)
				{
					// 旧格式也为没有注册扩展的 Mod 写空记录，不因此弹窗。
					if (aModExtraClassSize || aObjectSaveCount) HasWarning::ConfirmCleanup();
					continue;
				}

				// 只恢复当前 Mod 注册大小以内的部分：存档比当前额外类大时截断，
				// 否则会踩到同一槽位里下一个 Mod 的数据。
				size_t aRegisteredSize = theExtraClass.getSize(aModId.c_str());
				size_t aCopySize = (size_t)aModExtraClassSize < aRegisteredSize ? (size_t)aModExtraClassSize : aRegisteredSize;
				//OBJ1 只恢复大小完全相同的额外类，自定义存档仍按顺序分发。
				// 取消后仍按格式读完后续记录，但不再写入额外数据或调用 Mod 的读档接口。
				if (HasWarning::Cancelled()) continue;
				if (aCopySize > 0 && (!aUseObjectHeader || aRegisteredSize == (size_t)aModExtraClassSize))
				{
					theExtraClass.setData((int)j, aExtraClassData.data(), aCopySize, aModId.c_str());
				}

				const std::vector<IObjectSave<T>*>& aObjectSaves = getObjectSaves(aModId);
				size_t aSaveCount = aObjectSaves.size() < (size_t)aObjectSaveCount ? aObjectSaves.size() : (size_t)aObjectSaveCount;
				for (size_t k = 0; k < aSaveCount; k++)
				{
					if (thePending)
					{
						thePending->push_back({ aSlot.mID, aObjectSaves[k], std::move(aReadingDatas[k]) });
					}
					else
					{
						aObjectSaves[k]->ReadingData(aReadingDatas[k].data(), aReadingSizes[k], &aSlot.mItem, gModManager->getIExtraClass());
					}
				}
			}
		}
	}
}


template<typename T, typename Type>
void SyncBoardObjectTypes(SaveGameContext* theSave, Board* theBoard, DataArray<T>& theObjects,
	Type T::*theField, int ModInformation::*theStart, int ModInformation::*theCount, int theFirstType,
	std::vector<ObjectTypeRange>* theDefinitionTypes = nullptr)
{
	if (theSave->mFailed)
	{
		return;
	}
	constexpr bool aOriginal = std::is_same_v<T, Plant> || std::is_same_v<T, Projectile> || std::is_same_v<T, Reanimation>;
	std::vector<ModInformation*> aMods;
	for (auto& aMod : gModManager->getMods())
	{
		if (aMod.*theCount > 0)
		{
			aMods.push_back(&aMod);
		}
	}
	std::sort(aMods.begin(), aMods.end(), [theStart](auto a, auto b) {
		return a->*theStart < b->*theStart;
		});

	//子弹、植物、动画保留原来的格式。新加的四种对象只在有注册时写入类型表。
	bool aHasTable = aOriginal || SyncOptionalHeader(theSave, 0x31505954, !aMods.empty()); // TYP1
	int aSize = (int)aMods.size();
	if (!theSave->mReading)
	{
		if (!aHasTable)
		{
			return;
		}
		theSave->SyncInt(aSize);
		for (auto aMod : aMods)
		{
			int aLength = (int)aMod->mModId.size();
			theSave->SyncInt(aLength);
			if (aLength > 0)
			{
				theSave->SyncBytes(aMod->mModId.data(), aLength);
			}
			theSave->SyncInt(aMod->*theStart);
			if (!aOriginal)
			{
				theSave->SyncInt(aMod->*theCount);
			}
		}
		if constexpr (std::is_same_v<T, Zombie>)
		{
			//前 100 个许可已随 Board 写入。超出部分的长度由上面的类型区间决定。
			if (NUM_ZOMBIE_TYPES + gModManager->getINewZombies().size() > sizeof(Board::mZombieAllowed))
			{
				auto& aExtra = NewZombieManager::GetExtraZombieAllowed(theBoard);
				if (!aExtra.empty()) theSave->SyncBytes(aExtra.data(), (int)aExtra.size());
			}
		}
		return;
	}

	int aSavedEnd = theFirstType;
	std::vector<ObjectTypeRange> aRanges;
	if (aHasTable)
	{
		theSave->SyncInt(aSize);
		if (aSize < 0 || aSize > MAX_SYNCED_MOD_COUNT)
		{
			theSave->mFailed = true;
			return;
		}
		for (int i = 0; i < aSize; i++)
		{
			std::string aModId;
			if (!SyncReadModId(theSave, aModId))
			{
				return;
			}
			int aStart = 0;
			theSave->SyncInt(aStart);
			auto aMod = gModManager->getModInformation(aModId.c_str());
			int aCount = aMod ? aMod->*theCount : 0;
			if (!aOriginal)
			{
				int aSavedCount = 0;
				theSave->SyncInt(aSavedCount);
				if (aStart < theFirstType || aSavedCount < 0 || aSavedCount > INT_MAX - aStart)
				{
					theSave->mFailed = true;
					return;
				}
				if (aStart + aSavedCount > aSavedEnd)
				{
					aSavedEnd = aStart + aSavedCount;
				}
				if (aSavedCount < aCount)
				{
					aCount = aSavedCount;
				}
			}
			if (theSave->mFailed || aStart < theFirstType || aCount < 0)
			{
				theSave->mFailed = true;
				return;
			}
			aRanges.push_back({ aStart, aMod ? aMod->*theStart : 0, aCount });
		}
	}
	if constexpr (std::is_same_v<T, Plant>) BoardTypeSave::ResolveRanges(BoardTypeSave::Seeds, aRanges);
	if constexpr (std::is_same_v<T, Projectile>) BoardTypeSave::ResolveRanges(BoardTypeSave::Projectiles, aRanges);
	if constexpr (std::is_same_v<T, Zombie>) BoardTypeSave::ResolveRanges(BoardTypeSave::Zombies, aRanges);
	if constexpr (std::is_same_v<T, LawnMower>) BoardTypeSave::ResolveRanges(BoardTypeSave::Mowers, aRanges);
	if constexpr (std::is_same_v<T, Coin>) BoardTypeSave::ResolveRanges(BoardTypeSave::Coins, aRanges);
	if constexpr (std::is_same_v<T, GridItem>) BoardTypeSave::ResolveRanges(BoardTypeSave::GridItems, aRanges);
	if (theDefinitionTypes)
	{
		//有 RAN2 时按动画自身的标识换算。旧档沿用 Mod 内相对编号。
		if (theDefinitionTypes->empty()) *theDefinitionTypes = aRanges;
		else aRanges = *theDefinitionTypes;
	}
	if (!theObjects.mBlock || theObjects.mMaxUsedCount > theObjects.mMaxSize)
	{
		theSave->mFailed = true;
		return;
	}

	// 植物和子弹的存档入口仅提供对象数组，不能依赖 Board 指针。
	if constexpr (!std::is_same_v<T, Reanimation>) BoardTypeSave::RemoveMissingObjects(theObjects);

	//此时对象仍含旧进程的指针，不能调用 Die 或访问其 mBoard。
	auto Remap = [&](Type& theType) {
		if (theType >= theFirstType)
		{
			int aType = GetNewObjectType(aRanges, theType);
			if (aType < 0)
			{
				theSave->mFailed = true;
				aType = 0;
			}
			theType = (Type)aType;
		}
	};
	T* aObject = nullptr;
	while (theObjects.IterateNext(aObject))
	{
		Remap(aObject->*theField);
		//必须在调用 Mod 的 ReadingData 之前还原对象里引用的其他类型。
		auto RemapReference = [&](auto& theValue, BoardTypeSave::Group theGroup, int theFirst) {
			if (theValue < theFirst) return;
			int aType = BoardTypeSave::Resolve(theGroup, theValue);
			if (aType < 0) theSave->mFailed = true;
			theValue = (std::remove_reference_t<decltype(theValue)>)aType;
		};
		if constexpr (std::is_same_v<T, Plant>)
		{
			RemapReference(aObject->mImitaterType, BoardTypeSave::Seeds, SEED_ZOMBIE_IMP + 1);
		}
		if constexpr (std::is_same_v<T, Coin>)
		{
			RemapReference(aObject->mUsableSeedType, BoardTypeSave::Seeds, SEED_ZOMBIE_IMP + 1);
			RemapReference(aObject->mPottedPlantSpec.mSeedType, BoardTypeSave::Seeds, SEED_ZOMBIE_IMP + 1);
		}
		if constexpr (std::is_same_v<T, GridItem>)
		{
			RemapReference(aObject->mSeedType, BoardTypeSave::Seeds, SEED_ZOMBIE_IMP + 1);
			RemapReference(aObject->mZombieType, BoardTypeSave::Zombies, NUM_ZOMBIE_TYPES);
		}
	}
	if constexpr (std::is_same_v<T, Zombie>)
	{
		if (theBoard->mNumWaves < 0 || theBoard->mNumWaves > MAX_ZOMBIE_WAVES)
		{
			theSave->mFailed = true;
			return;
		}
		for (int i = 0; i < theBoard->mNumWaves; i++)
		{
			auto& aWave = theBoard->mZombiesInWave[i];
			int aKept = 0;
			for (ZombieType aType : aWave)
			{
				if (aType == ZOMBIE_INVALID) break;
				if (BoardTypeSave::IsMissing(BoardTypeSave::Zombies, aType)) continue;
				Remap(aType);
				aWave[aKept++] = aType;
			}
			if (aKept < (int)std::size(aWave)) aWave[aKept] = ZOMBIE_INVALID;
		}
		constexpr int aBoardCount = sizeof(Board::mZombieAllowed);
		int aExtraSize = aSavedEnd > aBoardCount ? aSavedEnd - aBoardCount : 0;
		auto& aBuffer = theSave->mBuffer;
		if (theSave->mFailed || (aExtraSize > 0 && (aBuffer.mReadBitPos < 0 ||
			aBuffer.mDataBitSize < aBuffer.mReadBitPos || aExtraSize > (aBuffer.mDataBitSize - aBuffer.mReadBitPos) / 8)))
		{
			theSave->mFailed = true;
			return;
		}
		std::vector<unsigned char> aSavedAllowed(aBoardCount + aExtraSize);
		memcpy(aSavedAllowed.data(), theBoard->mZombieAllowed, aBoardCount);
		if (aExtraSize > 0)
		{
			theSave->SyncBytes(aSavedAllowed.data() + aBoardCount, aExtraSize);
			if (theSave->mFailed)
			{
				return;
			}
		}

		//注册顺序变化后，同一种僵尸可能从场地内移到扩展表，或反过来。
		memset(theBoard->mZombieAllowed + NUM_ZOMBIE_TYPES, 0, aBoardCount - NUM_ZOMBIE_TYPES);
		NewZombieManager::FreeExtraZombieAllowed(theBoard);
		std::vector<unsigned char> aEmpty;
		auto& aExtra = NUM_ZOMBIE_TYPES + gModManager->getINewZombies().size() > aBoardCount ?
			NewZombieManager::GetExtraZombieAllowed(theBoard) : aEmpty;
		for (const auto& aRange : aRanges)
		{
			for (int i = 0; i < aRange.mCount; i++)
			{
				int aType = aRange.mNewStart + i;
				if ((size_t)(aRange.mOldStart + i) >= aSavedAllowed.size() ||
					(size_t)aType >= aBoardCount + aExtra.size())
				{
					theSave->mFailed = true;
					return;
				}
				unsigned char aAllowed = aSavedAllowed[aRange.mOldStart + i];
				if (aType < aBoardCount)
				{
					theBoard->mZombieAllowed[aType] = aAllowed != 0;
				}
				else
				{
					aExtra[aType - aBoardCount] = aAllowed;
				}
			}
		}
	}
}
