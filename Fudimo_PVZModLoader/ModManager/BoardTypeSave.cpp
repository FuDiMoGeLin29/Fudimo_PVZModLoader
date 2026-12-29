#include "BoardTypeSave.h"
#include "NewGardenManager.h"
#include "NewVariationManager.h"
#include "NewPlantNeedManager.h"
#include "SeedBankPages.h"
#include "ModTypeManager.h"
#include "NewCursorManager.h"
#include "ExtraClassSyncFuncs.h"
#include "../PVZ/Lawn/CursorObject.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include "../ModInterface/INewProjectile.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/INewCoin.h"
#include "../ModInterface/INewGridItem.h"
#include "../ModInterface/INewBackground.h"
#include <map>
#include <set>
#include <string>

namespace BoardTypeSave
{
	//一次 SyncBoard 中各对象数组共用。进入下一份存档前清空，旧档仍按原有区间换算。
	static std::set<int> gMissing[NumGroups];
	static std::set<unsigned int> gRemoved[NumGroups];
	static std::set<unsigned int> gRemovedAnimations;
	static std::set<unsigned int> gOrphanAttachments;
	static bool gHasTypeIds = false;
	static bool gHasBackgroundId = false;
	static std::vector<ObjectTypeRange> gRanges[NumGroups];

	static constexpr int FIRST_TYPE[NumGroups] = {
		SEED_ZOMBIE_IMP + 1, NUM_PROJECTILES, NUM_ZOMBIE_TYPES, NUM_MOWER_TYPES,
		COIN_PRESENT_SURVIVAL_MODE + 1, GRIDITEM_IZOMBIE_BRAIN + 1, NUM_BACKGROUND_TYPES, NUM_CURSOR_TYPES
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
		// 只转换写入缓冲区的副本。盆栽品种与所属花园独立转换，互不占用对方的字段。
		auto garden = NewGardenManager::SavedType(thePlant->mWhichZenGarden);
		auto variation = NewVariationManager::SavedType(thePlant->mDrawVariation);
		auto need = NewPlantNeedManager::SavedType(thePlant->mPlantNeed);
		bool seed = thePlant->mSeedType >= FIRST_TYPE[Seeds] && !thePlant->mFutureAttribute[0];
		if (garden == thePlant->mWhichZenGarden && variation == thePlant->mDrawVariation && need == thePlant->mPlantNeed && !seed) return thePlant;
		static thread_local PottedPlant aCopy;
		memcpy(&aCopy, thePlant, sizeof(aCopy));
		aCopy.mWhichZenGarden = garden;
		aCopy.mDrawVariation = variation;
		aCopy.mPlantNeed = need;
		if (!seed) return &aCopy;
		TypeTable aPlants;
		if (!GetGardenTypes(aPlants)) return &aCopy;
		auto aFound = aPlants.mKeys.find(thePlant->mSeedType);
		if (aFound == aPlants.mKeys.end()) return &aCopy;
		aCopy.mSeedType = SEED_MARIGOLD;
		aCopy.mFutureAttribute[0] = GardenKey(aFound->second);
		return &aCopy;
	}

	void RestorePottedPlant(PottedPlant* thePlant)
	{
		thePlant->mWhichZenGarden = NewGardenManager::RestoreType(thePlant->mWhichZenGarden);
		thePlant->mDrawVariation = NewVariationManager::RestoreType(thePlant->mDrawVariation);
		thePlant->mPlantNeed = NewPlantNeedManager::RestoreType(thePlant->mPlantNeed);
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
		for (const auto& aPair : ModTypeManager::gAliases)
		{
			if (aPair.first.first != ModType::Plant) continue;
			const std::string& aName = aPair.first.second;
			auto aSep = aName.find(':');
			auto aModId = aName.substr(0, aSep);
			if (GardenKey({ aModId, "id:" + aName.substr(aSep + 1) }) != aKey) continue;
			auto aFound = aPlants.mTypes.find({ aModId, "id:" + aPair.second });
			if (aFound == aPlants.mTypes.end() || aType != -1) return;
			aType = aFound->second;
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
					FIRST_TYPE[GridItems], gModManager->getINewGridItems(), 2) ||
				!theTables[Backgrounds].Register(m, m.mNewBackgroundStartType, m.mNewBackgroundCount,
					FIRST_TYPE[Backgrounds], gModManager->getINewBackgrounds(), 1))
			{
				return false;
			}
		}
		int type = NUM_CURSOR_TYPES;
		for (const auto& cursor : NewCursorManager::GetRegistrations())
		{
			TypeKey key(cursor.mMod->mModId, cursor.mId);
			theTables[Cursors].mKeys.emplace(type, key);
			if (!theTables[Cursors].mTypes.emplace(key, type).second) return false;
			++type;
		}
		return true;
	}

	template<typename Func>
	static bool ForEachCard(Board* theBoard, Func theFunc)
	{
		SeedBank* aBank = theBoard->mSeedBank;
		if (aBank)
		{
			if (!SeedBankPages::Valid(aBank)) return false;
			for (int i = 0; i < aBank->mNumPackets; i++)
			{
				auto& aPacket = *SeedBankPages::Packet(aBank, i);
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
		// 运行中才传入的临时图片没有稳定标识，续关时沿用关卡定义。
		if (theBoard->mBackground < NUM_BACKGROUND_TYPES + (int)gModManager->getINewBackgrounds().size())
			Add(Backgrounds, theBoard->mBackground);
		if (theBoard->mCursorObject) Add(Cursors, theBoard->mCursorObject->mCursorType);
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
		for (auto& aTypes : gMissing) aTypes.clear();
		for (auto& aIds : gRemoved) aIds.clear();
		gRemovedAnimations.clear();
		gOrphanAttachments.clear();
		for (auto& aRanges : gRanges) aRanges.clear();
		TypeTable aTables[NumGroups];
		bool aWrite = false;
		if (!theSave->mReading)
		{
			if (!CollectTypes(theBoard, aTables)) return false;
			for (const auto& aTable : aTables) aWrite |= !aTable.mUsed.empty();
		}
		// 仅持有新增工具时写 TID3。TID2 的背景组必有一项，TID1 仍然只有前六组。
		const bool hasCursor = SyncOptionalHeader(theSave, 0x33444954, !aTables[Cursors].mUsed.empty());
		if (theSave->mFailed) return false;
		gHasBackgroundId = !hasCursor && SyncOptionalHeader(theSave, 0x32444954, !aTables[Backgrounds].mUsed.empty());
		if (theSave->mFailed) return false;
		if (!hasCursor && !gHasBackgroundId && !SyncOptionalHeader(theSave, 0x31444954, aWrite))
			return !theSave->mFailed;
		if (!GetTypes(aTables)) return false;
		int aGroups = hasCursor ? NumGroups : gHasBackgroundId ? Cursors : Backgrounds;
		for (int i = 0; i < aGroups; i++)
		{
			auto& aTable = aTables[i];
			int aCount = (int)aTable.mUsed.size();
			theSave->SyncInt(aCount);
			if (aCount < 0 || aCount > DATA_ARRAY_MAX_SIZE * 4) return false;
			if (i == Cursors && aCount != 1) return false;
			if (i == Backgrounds)
			{
				if (aCount > 1 || (!hasCursor && aCount != 1)) return false;
				gHasBackgroundId = aCount == 1;
			}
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
				if (theSave->mReading && !ModTypeManager::gAliases.empty())
				{
					static constexpr ModType aKinds[NumGroups] = {
						ModType::Plant, ModType::Projectile, ModType::Zombie, ModType::LawnMower,
						ModType::Coin, ModType::GridItem, ModType::Background, ModType::Cursor
					};
					bool aCard = i == Seeds && aKey.second.compare(0, 8, "card:id:") == 0;
					size_t aPrefix = i == Cursors ? 0 : aCard ? 8 : 3;
					if (aCard || i == Cursors || aKey.second.compare(0, 3, "id:") == 0)
					{
						ModType aKind = aCard ? ModType::SpecialSeedCard : aKinds[i];
						auto anId = ModTypeManager::GetAlias(aKind, aKey.first, aKey.second.substr(aPrefix));
						if (anId) aKey.second = aKey.second.substr(0, aPrefix) + *anId;
					}
				}
				auto aFound = aTable.mTypes.find(aKey);
				// Mod 仍在但新版本移除了某个类型时，也能按旧编号清理该类型及其引用。
				if (aFound == aTable.mTypes.end() && theSave->mReading && aRequired)
				{
					if (!HasWarning::ConfirmCleanup()) return false;
					gMissing[i].insert(aOld);
					continue;
				}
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

	bool IsMissing(Group theGroup, int theType)
	{
		return gMissing[theGroup].count(theType) != 0;
	}

	void RemoveAttachment(unsigned int theId)
	{
		if (theId) gOrphanAttachments.insert(theId);
	}

	void RemoveAnimation(unsigned int theId)
	{
		if (theId) gRemovedAnimations.insert(theId);
	}

	bool DiscardAnimation(unsigned int theId)
	{
		return gRemovedAnimations.count(theId) != 0;
	}

	template<typename Action>
	static void VisitAnimations(Plant& p, Action visit)
	{
		visit(p.mBodyReanimID);
		visit(p.mHeadReanimID);
		visit(p.mHeadReanimID2);
		visit(p.mHeadReanimID3);
		visit(p.mBlinkReanimID);
		visit(p.mLightReanimID);
		visit(p.mSleepingReanimID);
	}

	template<typename Action>
	static void VisitAnimations(Zombie& z, Action visit)
	{
		visit(z.mBodyReanimID);
		visit(z.mBossFireBallReanimID);
		visit(z.mSpecialHeadReanimID);
		visit(z.mMoweredReanimID);
	}

	// 此时场地指针尚未恢复。只回收数组槽位，不能调用依赖 mBoard 的游戏逻辑。
	template<typename T, typename Predicate>
	static void RemoveObjects(DataArray<T>& objects, Group group, Predicate missing)
	{
		T* p = nullptr;
		while (objects.IterateNext(p))
		{
			if (!missing(*p)) continue;
			if constexpr (std::is_same_v<T, Plant> || std::is_same_v<T, Zombie>) VisitAnimations(*p, RemoveAnimation);
			if constexpr (std::is_same_v<T, GridItem>) RemoveAnimation(p->mGridItemReanimID);
			if constexpr (std::is_same_v<T, LawnMower>) RemoveAnimation(p->mReanimID);
			if constexpr (std::is_same_v<T, Zombie> || std::is_same_v<T, Projectile> || std::is_same_v<T, Coin>)
			{
				RemoveAttachment(p->mAttachmentID);
			}
			gRemoved[group].insert(objects.DataArrayGetID(p));
			objects.DataArrayFree(p);
		}
	}

	void RemoveMissingObjects(DataArray<Plant>& objects)
	{
		if (gMissing[Seeds].empty()) return;
		RemoveObjects(objects, Seeds, [](Plant& p) {
			return IsMissing(Seeds, p.mSeedType) || IsMissing(Seeds, p.mImitaterType);
		});
	}

	void RemoveMissingObjects(DataArray<Projectile>& objects)
	{
		if (gMissing[Projectiles].empty()) return;
		RemoveObjects(objects, Projectiles, [](Projectile& p) { return IsMissing(Projectiles, p.mProjectileType); });
	}

	void RemoveMissingObjects(DataArray<Zombie>& objects)
	{
		if (gMissing[Zombies].empty()) return;
		RemoveObjects(objects, Zombies, [](Zombie& z) { return IsMissing(Zombies, z.mZombieType); });
	}

	void RemoveMissingObjects(DataArray<Coin>& objects)
	{
		if (gMissing[Coins].empty() && gMissing[Seeds].empty()) return;
		RemoveObjects(objects, Coins, [](Coin& c) {
			return IsMissing(Coins, c.mType) || IsMissing(Seeds, c.mUsableSeedType) || IsMissing(Seeds, c.mPottedPlantSpec.mSeedType);
		});
	}

	void RemoveMissingObjects(DataArray<LawnMower>& objects)
	{
		if (gMissing[Mowers].empty()) return;
		RemoveObjects(objects, Mowers, [](LawnMower& m) { return IsMissing(Mowers, m.mMowerType); });
	}

	void RemoveMissingObjects(DataArray<GridItem>& objects)
	{
		if (gMissing[GridItems].empty() && gMissing[Seeds].empty() && gMissing[Zombies].empty()) return;
		RemoveObjects(objects, GridItems, [](GridItem& g) {
			return IsMissing(GridItems, g.mGridItemType) || IsMissing(Seeds, g.mSeedType) || IsMissing(Zombies, g.mZombieType);
		});
	}

	// 等各对象数组都读完，才能按已移除的 ID 清理其他对象和附件中的引用。
	static void ClearRemovedReferences(Board* b)
	{
		if (b->mApp && b->mApp->mEffectSystem && b->mApp->mEffectSystem->mAttachmentHolder)
		{
			auto& aAttachments = b->mApp->mEffectSystem->mAttachmentHolder->mAttachments;
			Attachment* a = nullptr;
			while (aAttachments.IterateNext(a))
			{
				int aKept = 0;
				for (int i = 0; i < a->mNumEffects && i < MAX_EFFECTS_PER_ATTACHMENT; i++)
				{
					auto& effect = a->mEffectArray[i];
					if (effect.mEffectType == EFFECT_REANIM && DiscardAnimation(effect.mEffectID)) continue;
					a->mEffectArray[aKept++] = effect;
				}
				if (!aKept && a->mNumEffects) a->mDead = true;
				a->mNumEffects = aKept;
			}
			for (auto id : gOrphanAttachments)
			{
				AttachmentID aId = (AttachmentID)id;
				AttachmentDie(aId);
			}
		}
		auto clear = [](ReanimationID& id) { if (DiscardAnimation(id)) id = REANIMATIONID_NULL; };
		Plant* p = nullptr;
		while (b->mPlants.IterateNext(p))
		{
			VisitAnimations(*p, clear);
			if (gRemoved[Zombies].count(p->mTargetZombieID)) p->mTargetZombieID = (ZombieID)0;
		}
		Zombie* z = nullptr;
		while (b->mZombies.IterateNext(z))
		{
			VisitAnimations(*z, clear);
			if (gRemoved[Seeds].count(z->mTargetPlantID)) z->mTargetPlantID = (PlantID)0;
			if (gRemoved[Zombies].count(z->mRelatedZombieID)) z->mRelatedZombieID = (ZombieID)0;
			for (auto& id : z->mFollowerZombieID) if (gRemoved[Zombies].count(id)) id = (ZombieID)0;
		}
		Projectile* shot = nullptr;
		while (b->mProjectiles.IterateNext(shot))
			if (gRemoved[Zombies].count(shot->mTargetZombieID)) shot->mTargetZombieID = (ZombieID)0;
		GridItem* item = nullptr;
		while (b->mGridItems.IterateNext(item)) clear(item->mGridItemReanimID);
		LawnMower* mower = nullptr;
		while (b->mLawnMowers.IterateNext(mower)) clear(mower->mReanimID);
		for (auto& row : b->mFwooshID) for (auto& id : row) clear(id);
		if (b->mChallenge)
		{
			clear(b->mChallenge->mReanimChallenge);
			for (auto& id : b->mChallenge->mReanimClouds) clear(id);
		}
		if (auto* c = b->mCursorObject)
		{
			clear(c->mReanimCursorID);
			if (gRemoved[Coins].count(c->mCoinID) || gRemoved[Seeds].count(c->mGlovePlantID) ||
				gRemoved[Seeds].count(c->mDuplicatorPlantID) || gRemoved[Seeds].count(c->mCobCannonPlantID))
			{
				c->mCoinID = (CoinID)0;
				c->mGlovePlantID = c->mDuplicatorPlantID = c->mCobCannonPlantID = (PlantID)0;
				c->mCursorType = CURSOR_TYPE_NORMAL;
			}
		}
	}

	void RestoreBackground(SaveGameContext* theSave, Board* theBoard)
	{
		if (!theSave->mReading || theSave->mFailed) return;
		int aType = theBoard->mBackground;
		if (!gHasBackgroundId)
		{
			// 旧版临时图片编号没有所属 Mod 信息，不能直接当成本次注册的类型。
			if ((unsigned)aType >= NUM_BACKGROUND_TYPES) theBoard->mBackground = BACKGROUND_1_DAY;
			return;
		}
		if (IsMissing(Backgrounds, aType))
		{
			theBoard->mBackground = BACKGROUND_1_DAY;
			return;
		}
		int aNewType = Resolve(Backgrounds, aType);
		if (aNewType < NUM_BACKGROUND_TYPES) theSave->mFailed = true;
		else theBoard->mBackground = (BackgroundType)aNewType;
	}

	void RestoreCards(SaveGameContext* theSave, Board* theBoard)
	{
		if (!theSave->mReading || theSave->mFailed) return;
		auto* bank = theBoard->mSeedBank;
		if (!SeedBankPages::Valid(bank))
		{
			// 原版卡槽块与扩展块不一致。失败回退期间也不能让原版拿异常数量遍历内嵌数组。
			if (bank) bank->mNumPackets = 0;
			SeedBankPages::Clear(theBoard);
			theSave->mFailed = true;
			return;
		}
		if (bank)
		{
			for (int i = 0; i < bank->mNumPackets; i++)
			{
				auto& packet = *SeedBankPages::Packet(bank, i);
				if (!IsMissing(Seeds, packet.mPacketType) && !IsMissing(Seeds, packet.mImitaterType)) continue;
				packet.mPacketType = packet.mImitaterType = SEED_NONE;
				packet.mRefreshing = packet.mActive = false;
			}
		}
		auto* cursor = theBoard->mCursorObject;
		if (cursor && cursor->mCursorType >= NUM_CURSOR_TYPES)
		{
			int type = Resolve(Cursors, cursor->mCursorType);
			if (type < NUM_CURSOR_TYPES)
			{
				if (!IsMissing(Cursors, cursor->mCursorType)) theSave->mFailed = true;
				cursor->mCursorType = CURSOR_TYPE_NORMAL;
				cursor->mType = cursor->mImitaterType = SEED_NONE;
				cursor->mSeedBankIndex = -1;
			}
			else cursor->mCursorType = (CursorType)type;
			if (theBoard->mCursorPreview) theBoard->mCursorPreview->mVisible = false;
		}
		if (cursor && (IsMissing(Seeds, cursor->mType) || IsMissing(Seeds, cursor->mImitaterType)))
		{
			cursor->mCursorType = CURSOR_TYPE_NORMAL;
			cursor->mType = cursor->mImitaterType = SEED_NONE;
			cursor->mSeedBankIndex = -1;
		}
		bool aValid = ForEachCard(theBoard, [&](SeedType& aType) {
			if (aType <= SEED_ZOMBIE_IMP) return;
			if (IsMissing(Seeds, aType))
			{
				aType = SEED_NONE;
				return;
			}
			int aNewType = Resolve(Seeds, aType);
			if (aNewType < 0) theSave->mFailed = true;
			aType = (SeedType)aNewType;
		});
		if (!aValid) theSave->mFailed = true;
		if (!theSave->mFailed && HasWarning::Cleaning()) ClearRemovedReferences(theBoard);
		if (!theSave->mFailed && cursor && cursor->mCursorType >= NUM_CURSOR_TYPES)
			NewCursorManager::MarkRestored(cursor);
	}
}
