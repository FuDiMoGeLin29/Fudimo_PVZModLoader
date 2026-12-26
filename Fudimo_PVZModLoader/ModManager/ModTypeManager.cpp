#include "../PVZ/PVZ.h"
#include "../ModInterface/ModInterfaceIncludes.h"
#include "ModTypeManager.h"
#include "ModManager.h"
#include "ModResourceManager.h"
#include "NewCursorManager.h"
#include "ModLoaderLogger.h"
#include <set>
#include <type_traits>

namespace ModTypeManager
{
	struct NativeType
	{
		int mType;
		const char* mName;
	};
#define PVZ_NAME(x) { (int)x, "pvz:" #x }
#include "NativeTypeNames.inl"
#undef PVZ_NAME

	static std::map<TypeName, int> gTypes;
	static std::map<ModType, std::vector<int>> gTypeList;
	static std::map<std::pair<ModType, int>, std::string> gNames;
	static std::map<TypeName, std::string> gOldNames;
	static std::map<TypeName, std::vector<std::string>> gTagEntries;
	static std::map<TypeName, std::vector<int>> gTags;

	static bool ValidKind(ModType theKind)
	{
		return theKind >= ModType::Plant && theKind < ModType::Count;
	}

	bool LocalName(const char* theName)
	{
		if (!theName || !*theName || *theName == '?' || *theName == '#' || *theName == ' ') return false;
		size_t n = 0;
		for (; theName[n]; ++n)
		{
			unsigned char c = theName[n];
			if (n >= MAX_SYNCED_MOD_ID_SIZE || c < 32 || c == 127 || c == ':' || c == ',' || c == '=') return false;
		}
		return theName[n - 1] != ' ';
	}

	bool ValidName(const char* theName)
	{
		if (!theName) return false;
		const char* aColon = strchr(theName, ':');
		return aColon && LocalName(aColon + 1) && LocalName(std::string(theName, aColon).c_str());
	}

	static void Add(ModType theKind, const std::string& theName, int theType)
	{
		auto aResult = gTypes.emplace(TypeName(theKind, theName), theType);
		if (!aResult.second && aResult.first->second != theType)
		{
			// 不用注册顺序猜测重复标识的归属。
			gNames.erase({ theKind, aResult.first->second });
			aResult.first->second = -1;
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Duplicate type id %s", theName.c_str());
			return;
		}
		gNames.emplace(std::make_pair(theKind, theType), theName);
	}

	template<size_t N>
	static void AddNative(ModType theKind, const NativeType (&theNames)[N])
	{
		for (const auto& aType : theNames) Add(theKind, aType.mName, aType.mType);
	}

	template<typename T>
	static void AddTypes(const ModInformation& theMod, ModType theKind, int theStart, int theCount, int theFirst,
		const std::vector<T*>& theObjects, int theVersion)
	{
		for (int i = 0; i < theCount; ++i)
		{
			int aType = theStart + i;
			int anIndex = aType - theFirst;
			if ((size_t)anIndex >= theObjects.size() || !theObjects[anIndex]) continue;
			auto aNew = theObjects[anIndex];
			const char* anId = nullptr;
			if (aNew->GetVTableVersion() >= theVersion)
			{
				if constexpr (std::is_same_v<T, INewReanimation>) anId = aNew->GetReanimationId();
				else anId = aNew->GetTypeId();
			}
			// 老接口没有提供稳定标识时只能使用本 Mod 内的注册顺序。
			std::string aName = anId && *anId ? anId : "@" + std::to_string(i);
			if (LocalName(aName.c_str())) Add(theKind, theMod.mModId + ":" + aName, aType);
		}
	}

	void AddGame(const std::string& theMod, const std::string& theId, int theType)
	{
		if (LocalName(theMod.c_str()) && theMod != "pvz" && LocalName(theId.c_str()))
			Add(ModType::GameMode, theMod + ":" + theId, theType);
	}

	bool RegisterAlias(ModInformation* theMod, ModType theKind, const char* theOldId, const char* theNewId)
	{
		if (!theMod || !ValidKind(theKind) || theKind == ModType::GameMode ||
			!LocalName(theOldId) || !LocalName(theNewId) || !strcmp(theOldId, theNewId) ||
			!LocalName(theMod->mModId.c_str()) || theMod->mModId == "pvz") return false;
		return gOldNames.emplace(TypeName(theKind, theMod->mModId + ":" + theOldId), theNewId).second;
	}

	void Init()
	{
		gTypes.clear();
		gNames.clear();
		gAliases.clear();
		for (const auto& [key, type] : gRegisteredTypes) Add(key.first, key.second, type);
		AddNative(ModType::Plant, gPlantNames);
		AddNative(ModType::Projectile, gProjectileNames);
		AddNative(ModType::Zombie, gZombieNames);
		AddNative(ModType::Reanimation, gReanimationNames);
		AddNative(ModType::LawnMower, gLawnMowerNames);
		AddNative(ModType::Coin, gCoinNames);
		AddNative(ModType::GridItem, gGridItemNames);
		AddNative(ModType::Background, gBackgroundNames);
		AddNative(ModType::Cursor, gCursorNames);
		AddNative(ModType::GameMode, gGameModeNames);
		AddNative(ModType::RenderItem, gRenderItemNames);
		AddNative(ModType::GameScene, gGameSceneNames);
		AddNative(ModType::CutScene, gCutSceneNames);
		AddNative(ModType::PoolEffect, gPoolEffectNames);
		AddNative(ModType::PlantingReason, gPlantingReasonNames);
		AddNative(ModType::ZenTool, gZenToolNames);
		AddNative(ModType::Curve, gCurveNames);
		AddNative(ModType::ParticleField, gParticleFieldNames);
		AddNative(ModType::Emitter, gEmitterNames);
		AddNative(ModType::ChallengePage, gChallengePageNames);
		AddNative(ModType::Dialog, gDialogNames);
		AddNative(ModType::Award, gAwardNames);
		AddNative(ModType::AlmanacPage, gAlmanacPageNames);
		AddNative(ModType::PottedPlantNeed, gPottedPlantNeedNames);
		AddNative(ModType::ScaryPot, gScaryPotNames);
		AddNative(ModType::DrawVariation, gDrawVariationNames);
		AddNative(ModType::FilterEffect, gFilterEffectNames);
		AddNative(ModType::AttachEffect, gAttachEffectNames);
		AddNative(ModType::CoinMotion, gCoinMotionNames);
		AddNative(ModType::ProjectileMotion, gProjectileMotionNames);
		AddNative(ModType::MagnetItem, gMagnetItemNames);
		AddNative(ModType::Shield, gShieldNames);
		AddNative(ModType::Helm, gHelmNames);
		AddNative(ModType::Advice, gAdviceNames);
		AddNative(ModType::MessageStyle, gMessageStyleNames);
		AddNative(ModType::Garden, gGardenNames);
		AddNative(ModType::GameObject, gGameObjectNames);
		AddNative(ModType::StoreItem, gStoreItemNames);
		AddNative(ModType::StorePage, gStorePageNames);
		AddNative(ModType::PlantRow, gPlantRowNames);
		AddNative(ModType::GridSquare, gGridSquareNames);
		AddNative(ModType::Trail, gTrailNames);
		AddNative(ModType::Particle, gParticleNames);

		auto& aPlants = gModManager->getINewPlants();
		for (const auto& m : gModManager->getMods())
		{
			if (!LocalName(m.mModId.c_str()) || m.mModId == "pvz") continue;
			AddTypes(m, ModType::Plant, m.mNewPlantStartType, m.mNewPlantCount, SEED_ZOMBIE_IMP + 1, aPlants, 3);
			AddTypes(m, ModType::SpecialSeedCard, m.mNewSpecialSeedCardStartType, m.mNewSpecialSeedCardCount,
				SEED_ZOMBIE_IMP + 1 + (int)aPlants.size(), gModManager->getINewSpecialSeedCards(), 2);
			AddTypes(m, ModType::Projectile, m.mNewProjectileStartType, m.mNewProjectileCount,
				NUM_PROJECTILES, gModManager->getINewProjectiles(), 3);
			AddTypes(m, ModType::Zombie, m.mNewZombieStartType, m.mNewZombieCount,
				NUM_ZOMBIE_TYPES, gModManager->getINewZombies(), 3);
			AddTypes(m, ModType::Reanimation, m.mNewReanimationStartType, m.mNewReanimationCount,
				NUM_REANIMS, gModManager->getINewReanimations(), 2);
			AddTypes(m, ModType::LawnMower, m.mNewLawnMowerStartType, m.mNewLawnMowerCount,
				NUM_MOWER_TYPES, gModManager->getINewLawnMowers(), 2);
			AddTypes(m, ModType::Coin, m.mNewCoinStartType, m.mNewCoinCount,
				COIN_PRESENT_SURVIVAL_MODE + 1, gModManager->getINewCoins(), 2);
			AddTypes(m, ModType::GridItem, m.mNewGridItemStartType, m.mNewGridItemCount,
				GRIDITEM_IZOMBIE_BRAIN + 1, gModManager->getINewGridItems(), 2);
			AddTypes(m, ModType::Background, m.mNewBackgroundStartType, m.mNewBackgroundCount,
				NUM_BACKGROUND_TYPES, gModManager->getINewBackgrounds(), 1);
		}
		int aType = NUM_CURSOR_TYPES;
		for (const auto& aCursor : NewCursorManager::GetRegistrations())
		{
			if (aCursor.mMod->mModId != "pvz" && LocalName(aCursor.mMod->mModId.c_str()) && LocalName(aCursor.mId.c_str()))
				Add(ModType::Cursor, aCursor.mMod->mModId + ":" + aCursor.mId, aType);
			++aType;
		}
		for (const auto& aGame : ModResourceManager::GetMiniGames()) AddGame(aGame.mModId, aGame.mLevelId, aGame.mGameMode);

		// 只映射到实际存在的标识，不允许别名链，也不覆盖有效类型。
		for (const auto& aPair : gOldNames)
		{
			const auto& aKey = aPair.first;
			std::string aPrefix = aKey.second.substr(0, aKey.second.find(':') + 1);
			int aTarget = Find(aKey.first, (aPrefix + aPair.second).c_str());
			if (aTarget < 0 || gTypes.count(aKey))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Invalid alias %s", aKey.second.c_str());
				continue;
			}
			gAliases.emplace(aPair);
		}
		for (const auto& aPair : gAliases)
		{
			const auto& aKey = aPair.first;
			std::string aPrefix = aKey.second.substr(0, aKey.second.find(':') + 1);
			gTypes.emplace(aKey, Find(aKey.first, (aPrefix + aPair.second).c_str()));
		}
	}

	int Find(ModType theKind, const char* theName)
	{
		if (!theName) return -1;
		auto it = gTypes.find({ theKind, theName });
		return it == gTypes.end() ? -1 : it->second;
	}

	const char* GetName(ModType theKind, int theType)
	{
		auto it = gNames.find({ theKind, theType });
		return it == gNames.end() ? nullptr : it->second.c_str();
	}

	const std::vector<int>* GetTag(ModType theKind, const char* theName)
	{
		if (!theName) return nullptr;
		auto it = gTags.find({ theKind, theName });
		return it == gTags.end() ? nullptr : &it->second;
	}

	bool RegisterTag(ModType theKind, const char* theTag, const char* theEntry)
	{
		if (!ValidKind(theKind) || !ValidName(theTag) || !theEntry) return false;
		const char* aName = theEntry;
		if (*aName == '?') ++aName;
		if (*aName == '#') ++aName;
		if (!ValidName(aName)) return false;
		gTagEntries[{ theKind, theTag }].emplace_back(theEntry);
		return true;
	}

	static bool Resolve(const TypeName& theKey, std::set<TypeName>& thePath, std::set<TypeName>& theFailed)
	{
		if (gTags.count(theKey)) return true;
		if (theFailed.count(theKey) || thePath.size() >= 64 || !thePath.insert(theKey).second) return false;
		auto it = gTagEntries.find(theKey);
		std::set<int> aSeen;
		std::vector<int> aTypes;
		bool aValid = it != gTagEntries.end();
		if (aValid) for (const auto& anEntry : it->second)
		{
			const char* aName = anEntry.c_str();
			bool anOptional = *aName == '?';
			if (anOptional) ++aName;
			if (*aName == '#')
			{
				TypeName aChild(theKey.first, aName + 1);
				if (anOptional && !gTagEntries.count(aChild)) continue;
				if (!Resolve(aChild, thePath, theFailed)) { aValid = false; break; }
				for (int aType : gTags.at(aChild))
					if (aSeen.insert(aType).second) aTypes.push_back(aType);
			}
			else
			{
				int aType = Find(theKey.first, aName);
				if (aType < 0 && !anOptional) { aValid = false; break; }
				if (aType >= 0 && aSeen.insert(aType).second) aTypes.push_back(aType);
			}
		}
		thePath.erase(theKey);
		if (aValid) gTags.emplace(theKey, std::move(aTypes));
		else theFailed.insert(theKey);
		return aValid;
	}

	const std::vector<int>& GetTypes(ModType theKind)
	{
		static const std::vector<int> aNone;
		auto it = gTypeList.find(theKind);
		return it == gTypeList.end() ? aNone : it->second;
	}

	void FinishTags(bool theGameModes)
	{
		if (!theGameModes) gTags.clear();
		else
		{
			gTypeList.clear();
			for (const auto& [aKey, aName] : gNames) gTypeList[aKey.first].push_back(aKey.second);
		}
		std::set<TypeName> aPath, aFailed;
		for (const auto& aPair : gTagEntries)
			if ((aPair.first.first == ModType::GameMode) == theGameModes && !Resolve(aPair.first, aPath, aFailed))
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Unresolved or cyclic tag %s", aPair.first.second.c_str());
	}
}
