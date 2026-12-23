#include "BoardTypeSave.h"
#include "ExtraClassSyncFuncs.h"
#include "../PVZ/CursorObject.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include "../ModInterface/INewProjectile.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/INewCoin.h"
#include "../ModInterface/INewGridItem.h"
#include <map>
#include <string>

namespace BoardTypeSave
{
	//一次 SyncBoard 中各对象数组共用。进入下一份存档前清空，旧档仍按原有区间换算。
	static bool gHasTypeIds = false;
	static std::vector<ObjectTypeRange> gRanges[NumGroups];

	static constexpr int FIRST_TYPE[NumGroups] = {
		SEED_ZOMBIE_IMP + 1, NUM_PROJECTILES, NUM_ZOMBIE_TYPES, NUM_MOWER_TYPES,
		COIN_PRESENT_SURVIVAL_MODE + 1, GRIDITEM_IZOMBIE_BRAIN + 1
	};

	using TypeKey = std::pair<std::string, std::string>;
	struct TypeTable
	{
		std::map<int, TypeKey> mKeys;
		std::map<TypeKey, int> mTypes;
		std::map<int, bool> mUsed;

		template<typename T>
		bool Register(const ModInformation& theMod, int theStart, int theCount, int theFirst,
			const std::vector<T*>& theObjects, int theVersion, bool theSpecial = false)
		{
			for (int i = 0; i < theCount; i++)
			{
				int aType = theStart + i;
				int aIndex = aType - theFirst;
				if ((size_t)aIndex >= theObjects.size() || !theObjects[aIndex]) return false;
				T* aNew = theObjects[aIndex];
				const char* aId = aNew->GetVTableVersion() >= theVersion ? aNew->GetTypeId() : nullptr;
				//植物和特殊卡共用 SeedType，标识空间分开。数字标识也不能和旧版序号混淆。
				std::string aName = theSpecial ? "card:" : "";
				if (aId && *aId) aName += std::string("id:") + aId;
				else aName += "index:" + std::to_string(i);
				TypeKey aKey(theMod.mModId, aName);
				if (!mKeys.emplace(aType, aKey).second) return false;
				if (!mTypes.emplace(aKey, aType).second) mTypes[aKey] = -1;
			}
			return true;
		}
	};

	//PlayerInfo 单独保存花园数据。1051 以 0x58 字节整块读写盆栽，末尾 8 字节预留。
	static_assert(sizeof(PottedPlant) == 0x58 && offsetof(PottedPlant, mFutureAttribute) == 0x50);
	static_assert(offsetof(Plant, mImitaterType) == 0x138 && offsetof(GridItem, mZombieType) == 0x3C);
	static_assert(offsetof(Coin, mUsableSeedType) == 0x68 && offsetof(Coin, mPottedPlantSpec) == 0x70);
	static constexpr uint64_t GARDEN_MARK = 0x4655000000000000ULL;
	static constexpr uint64_t GARDEN_MASK = 0x0000FFFFFFFFFFFFULL;

	static uint64_t GardenKey(const TypeKey& theKey)
	{
		uint64_t aHash = 14695981039346656037ULL;
		for (auto aText : { &theKey.first, &theKey.second })
		{
			for (unsigned char c : *aText) aHash = (aHash ^ c) * 1099511628211ULL;
			aHash *= 1099511628211ULL;
		}
		return GARDEN_MARK | (aHash & GARDEN_MASK);
	}

	static bool GetGardenTypes(TypeTable& theTable)
	{
		for (const auto& m : gModManager->getMods())
		{
			if (!theTable.Register(m, m.mNewPlantStartType, m.mNewPlantCount,
				FIRST_TYPE[Seeds], gModManager->getINewPlants(), 3)) return false;
		}
		return true;
	}

	const PottedPlant* PreparePottedPlant(const PottedPlant* thePlant)
	{
		//只替换写入缓冲区的副本。保留其他 Mod 已经占用的预留字段。
		if (thePlant->mSeedType < FIRST_TYPE[Seeds] || thePlant->mFutureAttribute[0]) return thePlant;
		TypeTable aPlants;
		if (!GetGardenTypes(aPlants)) return thePlant;
		auto aFound = aPlants.mKeys.find(thePlant->mSeedType);
		if (aFound == aPlants.mKeys.end()) return thePlant;
		static thread_local PottedPlant aCopy;
		memcpy(&aCopy, thePlant, sizeof(aCopy));
		aCopy.mSeedType = SEED_MARIGOLD;
		aCopy.mFutureAttribute[0] = GardenKey(aFound->second);
		return &aCopy;
	}

	void RestorePottedPlant(PottedPlant* thePlant)
	{
		uint64_t aKey = thePlant->mFutureAttribute[0];
		if (thePlant->mSeedType != SEED_MARIGOLD || (aKey & ~GARDEN_MASK) != GARDEN_MARK) return;
		TypeTable aPlants;
		if (!GetGardenTypes(aPlants)) return;
		int aType = -1;
		for (const auto& aPair : aPlants.mKeys)
		{
			if (GardenKey(aPair.second) != aKey) continue;
			if (aType != -1) return;
			aType = aPair.first;
		}
		//暂时缺少 Mod 时保留标识，恢复 Mod 后再读取仍能认出原植物。
		if (aType >= FIRST_TYPE[Seeds])
		{
			thePlant->mSeedType = (SeedType)aType;
			thePlant->mFutureAttribute[0] = 0;
		}
	}

	static bool GetTypes(TypeTable* theTables)
	{
		auto& aPlants = gModManager->getINewPlants();
		for (const auto& m : gModManager->getMods())
		{
			if (!theTables[Seeds].Register(m, m.mNewPlantStartType, m.mNewPlantCount,
				FIRST_TYPE[Seeds], aPlants, 3) ||
				!theTables[Seeds].Register(m, m.mNewSpecialSeedCardStartType, m.mNewSpecialSeedCardCount,
					FIRST_TYPE[Seeds] + (int)aPlants.size(), gModManager->getINewSpecialSeedCards(), 2, true) ||
				!theTables[Projectiles].Register(m, m.mNewProjectileStartType, m.mNewProjectileCount,
					FIRST_TYPE[Projectiles], gModManager->getINewProjectiles(), 3) ||
				!theTables[Zombies].Register(m, m.mNewZombieStartType, m.mNewZombieCount,
					FIRST_TYPE[Zombies], gModManager->getINewZombies(), 3) ||
				!theTables[Mowers].Register(m, m.mNewLawnMowerStartType, m.mNewLawnMowerCount,
					FIRST_TYPE[Mowers], gModManager->getINewLawnMowers(), 2) ||
				!theTables[Coins].Register(m, m.mNewCoinStartType, m.mNewCoinCount,
					FIRST_TYPE[Coins], gModManager->getINewCoins(), 2) ||
				!theTables[GridItems].Register(m, m.mNewGridItemStartType, m.mNewGridItemCount,
					FIRST_TYPE[GridItems], gModManager->getINewGridItems(), 2))
			{
				return false;
			}
		}
		return true;
	}

	template<typename Func>
	static bool ForEachCard(Board* theBoard, Func theFunc)
	{
		SeedBank* aBank = theBoard->mSeedBank;
		if (aBank)
		{
			if (aBank->mNumPackets < 0 || aBank->mNumPackets > SEEDBANK_MAX) return false;
			for (int i = 0; i < aBank->mNumPackets; i++)
			{
				auto& aPacket = aBank->mSeedPackets[i];
				theFunc(aPacket.mPacketType);
				theFunc(aPacket.mImitaterType);
				theFunc(aPacket.mSlotMachiningNextSeed);
			}
		}
		if (theBoard->mCursorObject)
		{
			theFunc(theBoard->mCursorObject->mType);
			theFunc(theBoard->mCursorObject->mImitaterType);
		}
		if (theBoard->mChallenge) theFunc(theBoard->mChallenge->mLastConveyorSeedType);
		return true;
	}

	static bool CollectTypes(Board* theBoard, TypeTable* theTables)
	{
		auto Add = [&](Group theGroup, int theType) {
			if (theType >= FIRST_TYPE[theGroup]) theTables[theGroup].mUsed[theType] = true;
		};
		if (!ForEachCard(theBoard, [&](SeedType aType) { Add(Seeds, aType); })) return false;
		Plant* aPlant = nullptr;
		while (theBoard->mPlants.IterateNext(aPlant))
		{
			Add(Seeds, aPlant->mSeedType);
			Add(Seeds, aPlant->mImitaterType);
		}
		Projectile* aProjectile = nullptr;
		while (theBoard->mProjectiles.IterateNext(aProjectile)) Add(Projectiles, aProjectile->mProjectileType);
		LawnMower* aMower = nullptr;
		while (theBoard->mLawnMowers.IterateNext(aMower)) Add(Mowers, aMower->mMowerType);
		Coin* aCoin = nullptr;
		while (theBoard->mCoins.IterateNext(aCoin))
		{
			Add(Coins, aCoin->mType);
			Add(Seeds, aCoin->mUsableSeedType);
			Add(Seeds, aCoin->mPottedPlantSpec.mSeedType);
		}
		GridItem* aItem = nullptr;
		while (theBoard->mGridItems.IterateNext(aItem))
		{
			Add(GridItems, aItem->mGridItemType);
			Add(Seeds, aItem->mSeedType);
			Add(Zombies, aItem->mZombieType);
		}
		Zombie* aZombie = nullptr;
		while (theBoard->mZombies.IterateNext(aZombie)) Add(Zombies, aZombie->mZombieType);
		if (theBoard->mNumWaves < 0 || theBoard->mNumWaves > MAX_ZOMBIE_WAVES) return false;
		for (int i = 0; i < theBoard->mNumWaves; i++)
		{
			for (ZombieType aType : theBoard->mZombiesInWave[i])
			{
				if (aType == ZOMBIE_INVALID) break;
				Add(Zombies, aType);
			}
		}
		//仅列在出怪许可表里的种类可以移除，正在场上或波次中的种类不可缺失。
		constexpr int aLimit = sizeof(Board::mZombieAllowed);
		int aCount = NUM_ZOMBIE_TYPES + (int)gModManager->getINewZombies().size();
		for (int i = NUM_ZOMBIE_TYPES; i < (std::min)(aLimit, aCount); i++)
		{
			if (theBoard->mZombieAllowed[i]) theTables[Zombies].mUsed.emplace(i, false);
		}
		if (aCount > aLimit)
		{
			auto& aExtra = NewZombieManager::GetExtraZombieAllowed(theBoard);
			for (int i = 0; i < (int)aExtra.size(); i++)
			{
				if (aExtra[i]) theTables[Zombies].mUsed.emplace(aLimit + i, false);
			}
		}
		return true;
	}

	static bool SyncName(SaveGameContext* theSave, std::string& theName)
	{
		if (theSave->mReading) return SyncReadModId(theSave, theName) && !theSave->mFailed;
		if (theName.size() > MAX_SYNCED_MOD_ID_SIZE) return false;
		int aLength = (int)theName.size();
		theSave->SyncInt(aLength);
		if (aLength) theSave->SyncBytes(theName.data(), aLength);
		return !theSave->mFailed;
	}

	bool SyncTypes(SaveGameContext* theSave, Board* theBoard)
	{
		gHasTypeIds = false;
		for (auto& aRanges : gRanges) aRanges.clear();
		TypeTable aTables[NumGroups];
		bool aWrite = false;
		if (!theSave->mReading)
		{
			if (!CollectTypes(theBoard, aTables)) return false;
			for (const auto& aTable : aTables) aWrite |= !aTable.mUsed.empty();
		}
		if (!SyncOptionalHeader(theSave, 0x31444954, aWrite)) return !theSave->mFailed; // TID1
		if (!GetTypes(aTables)) return false;
		for (int i = 0; i < NumGroups; i++)
		{
			auto& aTable = aTables[i];
			int aCount = (int)aTable.mUsed.size();
			theSave->SyncInt(aCount);
			if (aCount < 0 || aCount > DATA_ARRAY_MAX_SIZE * 4) return false;
			auto aNext = aTable.mUsed.begin();
			int aPrevious = FIRST_TYPE[i] - 1;
			for (int j = 0; j < aCount; j++)
			{
				int aOld = 0;
				int aRequired = 1;
				TypeKey aKey;
				if (!theSave->mReading)
				{
					aOld = aNext->first;
					aRequired = aNext->second;
					++aNext;
					auto aFound = aTable.mKeys.find(aOld);
					if (aFound == aTable.mKeys.end()) return false;
					aKey = aFound->second;
				}
				theSave->SyncInt(aOld);
				theSave->SyncInt(aRequired);
				if (aOld <= aPrevious || (aRequired != 1 && (i != Zombies || aRequired != 0)) ||
					!SyncName(theSave, aKey.first) || !SyncName(theSave, aKey.second)) return false;
				aPrevious = aOld;
				auto aFound = aTable.mTypes.find(aKey);
				if (aFound == aTable.mTypes.end() && !aRequired) continue;
				if (aFound == aTable.mTypes.end() || aFound->second < FIRST_TYPE[i]) return false;
				if (!theSave->mReading) continue;
				auto& aRanges = gRanges[i];
				//整体移动时把连续编号合并，避免每只僵尸都遍历完整的类型表。
				if (!aRanges.empty() && aOld - aRanges.back().mOldStart == aRanges.back().mCount &&
					aFound->second - aRanges.back().mNewStart == aRanges.back().mCount)
				{
					aRanges.back().mCount++;
				}
				else aRanges.push_back({ aOld, aFound->second, 1 });
			}
		}
		gHasTypeIds = theSave->mReading;
		return !theSave->mFailed;
	}

	void SetLegacySeeds(const std::vector<ObjectTypeRange>& theRanges)
	{
		if (!gHasTypeIds) gRanges[Seeds] = theRanges;
	}

	void ResolveRanges(Group theGroup, std::vector<ObjectTypeRange>& theRanges)
	{
		if (gHasTypeIds) theRanges = gRanges[theGroup];
		else if (theGroup == Zombies || (theGroup == Seeds && gRanges[Seeds].empty())) gRanges[theGroup] = theRanges;
	}

	int Resolve(Group theGroup, int theType)
	{
		if (theType < FIRST_TYPE[theGroup]) return theType;
		return GetNewObjectType(gRanges[theGroup], theType);
	}

	void RestoreCards(SaveGameContext* theSave, Board* theBoard)
	{
		if (!theSave->mReading || theSave->mFailed) return;
		bool aValid = ForEachCard(theBoard, [&](SeedType& aType) {
			if (aType <= SEED_ZOMBIE_IMP) return;
			int aNewType = Resolve(Seeds, aType);
			if (aNewType < 0) theSave->mFailed = true;
			aType = (SeedType)aNewType;
		});
		if (!aValid) theSave->mFailed = true;
	}
}
