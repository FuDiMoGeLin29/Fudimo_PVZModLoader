#include "../PVZ/PVZ.h"
#include "../ModInterface/ModInterfaceIncludes.h"
#include "ModTypeManager.h"
#include "../ModInterface/Internal/ModTypeQueries.inl"
#include "NativeTypeNames.inl"
#include "ModManager.h"
#include "ModResourceManager.h"
#include "ModResourceFiles.h"
#include "NewCursorManager.h"
#include "ModLoaderLogger.h"
#undef ERROR
#include <set>
#include <type_traits>

namespace ModTypeManager
{
	static std::map<TypeName, int> gTypes;
	static std::map<TypeName, int> gFirst;
	// The audio catalogue owns these stable deque elements. A released source becomes -1.
	static std::map<std::string, const int*> gSoundIds;
	static std::vector<SoundKey> gSoundKeys;
	static std::map<const int*, int> gSoundIndex;
	static std::map<ModType, std::vector<int>> gTypeList;
	static std::map<std::pair<ModType, int>, std::string> gNames;
	static std::map<TypeName, std::string> gOldNames;
	struct Binding
	{
		TypeName mName;
		ModTypeReference* mOutput;
		bool mRequired;
		std::string mOwner;
	};
	static std::vector<Binding> gBindings;
	static std::map<std::string, std::vector<std::pair<ModInformation*, IMissingMappingEvent*>>> gMissingEvents;
	static bool gDuplicateId = false;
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

	const ModInformation* Caller(void* theReturnAddress)
	{
		auto mod = gModManager->getCurrentMod(theReturnAddress);
		return mod ? mod : ModResourceFiles::gOwner;
	}

	ScopedName::ScopedName(const char* theName, void* theReturnAddress, bool theTagEntry)
		: mOriginal(theName)
	{
		if (!theName || strchr(theName, ':')) return;
		const char* id = theName;
		if (theTagEntry)
		{
			if (*id == '?') ++id;
			if (*id == '#') ++id;
		}
		mOriginal = nullptr;
		if (!LocalName(id)) return;
		auto mod = Caller(theReturnAddress);
		if (!mod || !LocalName(mod->mModId.c_str())) return;
		mFullName.assign(theName, id);
		mFullName += mod->mModId;
		mFullName += ':';
		mFullName += id;
	}

	bool ValidName(const char* theName)
	{
		if (!theName) return false;
		const char* aColon = strchr(theName, ':');
		return aColon && LocalName(aColon + 1) && LocalName(std::string(theName, aColon).c_str());
	}

	static void Add(ModType theKind, const std::string& theName, int theType)
	{
		auto owner = theName.substr(0, theName.find(':'));
		auto first = gFirst.try_emplace({ theKind, owner }, theType).first;
		if (theType < first->second) first->second = theType;
		auto aResult = gTypes.emplace(TypeName(theKind, theName), theType);
		if (!aResult.second && aResult.first->second != theType)
		{
			// 不用注册顺序猜测重复标识的归属。
			gDuplicateId = true;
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

	template<typename T, class Visitor>
	static void VisitTypes(const ModInformation& theMod, ModType theKind, int theStart, int theCount, int theFirst,
		const std::vector<T*>& theObjects, int theVersion, Visitor visit)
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
			if (LocalName(aName.c_str())) visit(theKind, theMod.mModId + ":" + aName, aType);
		}
	}

	template<class Visitor>
	static void VisitMod(const ModInformation& m, ModType kind, bool initializing, Visitor visit)
	{
		bool current = initializing && gModManager->getCurrentMod(nullptr) == &m;
		auto each = [&](ModType table, int start, int count, int first, const auto& objects, int version) {
			if ((kind != ModType::Count && kind != table) || start < first) return;
			if (current) count = (int)objects.size() - (start - first);
			VisitTypes(m, table, start, count, first, objects, version, visit);
		};
		auto& aPlants = gModManager->getINewPlants();
		each(ModType::Plant, m.mNewPlantStartType, m.mNewPlantCount, SEED_ZOMBIE_IMP + 1, aPlants, 3);
		if (!initializing) each(ModType::SpecialSeedCard, m.mNewSpecialSeedCardStartType, m.mNewSpecialSeedCardCount,
			SEED_ZOMBIE_IMP + 1 + (int)aPlants.size(), gModManager->getINewSpecialSeedCards(), 2);
		each(ModType::Projectile, m.mNewProjectileStartType, m.mNewProjectileCount,
			NUM_PROJECTILES, gModManager->getINewProjectiles(), 3);
		each(ModType::Zombie, m.mNewZombieStartType, m.mNewZombieCount,
			NUM_ZOMBIE_TYPES, gModManager->getINewZombies(), 3);
		each(ModType::Reanimation, m.mNewReanimationStartType, m.mNewReanimationCount,
			NUM_REANIMS, gModManager->getINewReanimations(), 2);
		each(ModType::LawnMower, m.mNewLawnMowerStartType, m.mNewLawnMowerCount,
			NUM_MOWER_TYPES, gModManager->getINewLawnMowers(), 2);
		each(ModType::Coin, m.mNewCoinStartType, m.mNewCoinCount,
			COIN_PRESENT_SURVIVAL_MODE + 1, gModManager->getINewCoins(), 2);
		each(ModType::GridItem, m.mNewGridItemStartType, m.mNewGridItemCount,
			GRIDITEM_IZOMBIE_BRAIN + 1, gModManager->getINewGridItems(), 2);
		each(ModType::Background, m.mNewBackgroundStartType, m.mNewBackgroundCount,
			NUM_BACKGROUND_TYPES, gModManager->getINewBackgrounds(), 1);
	}

	void AddGame(const std::string& theMod, const std::string& theId, int theType)
	{
		if (LocalName(theMod.c_str()) && theMod != "pvz" && LocalName(theId.c_str()))
			Add(ModType::GameMode, theMod + ":" + theId, theType);
	}

	bool RegisterAlias(ModInformation* theMod, ModType theKind, const char* theOldId, const char* theNewId)
	{
		if (!theMod || !ValidKind(theKind) ||
			!LocalName(theOldId) || !LocalName(theNewId) || !strcmp(theOldId, theNewId) ||
			!LocalName(theMod->mModId.c_str()) || theMod->mModId == "pvz") return false;
		return gOldNames.emplace(TypeName(theKind, theMod->mModId + ":" + theOldId), theNewId).second;
	}

	void BeginRegistration()
	{
		gDuplicateId = false;
		gTypes.clear();
		gFirst.clear();
		gNames.clear();
		gAliases.clear();
		gTypeList.clear();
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
		AddNative(ModType::CrazyDaveDialog, gCrazyDaveDialogNames);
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
		AddNative(ModType::Music, gMusicNames);
		AddNative(ModType::Foley, gFoleyNames);
	}

	static void FinishAliases(bool games)
	{
		// 只接受直接指向当前规范名的映射。不能组成别名链，也不能占用其他有效名称。
		for (const auto& [key, id] : gOldNames)
		{
			if ((key.first == ModType::GameMode) != games || gAliases.count(key)) continue;
			std::string name = key.second.substr(0, key.second.find(':') + 1) + id;
			bool sound = key.first == ModType::Sound;
			bool inUse = sound ? gSoundIds.count(key.second) != 0 : gTypes.count(key) != 0;
			if (inUse || gAliases.count({key.first, name}) ||
				(sound ? !gSoundIds.count(name) : Find(key.first, name.c_str()) < 0))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Invalid alias %s", key.second.c_str());
				continue;
			}
			gAliases.emplace(key, id);
			if (!sound) gTypes.emplace(key, Find(key.first, name.c_str()));
		}
	}

	void FinishRegistration()
	{
		gSoundKeys.clear();
		gSoundIndex.clear();
		for (const auto& [name, liveId] : gSoundIds)
			if (gSoundIndex.emplace(liveId, (int)gSoundKeys.size()).second)
				gSoundKeys.push_back({ name.c_str(), liveId });
		for (const auto& [key, type] : gRegisteredTypes) Add(key.first, key.second, type);

		for (const auto& m : gModManager->getMods())
		{
			if (!LocalName(m.mModId.c_str()) || m.mModId == "pvz") continue;
			VisitMod(m, ModType::Count, false, Add);
		}
		int aType = NUM_CURSOR_TYPES;
		for (const auto& aCursor : NewCursorManager::GetRegistrations())
		{
			if (aCursor.mMod->mModId != "pvz" && LocalName(aCursor.mMod->mModId.c_str()) && LocalName(aCursor.mId.c_str()))
				Add(ModType::Cursor, aCursor.mMod->mModId + ":" + aCursor.mId, aType);
			++aType;
		}
		for (const auto& aGame : ModResourceManager::GetMiniGames()) AddGame(aGame.mModId, aGame.mLevelId, aGame.mGameMode);

		// 数据包还会登记小游戏，等其编号最终确定后再处理 GameMode 旧名。
		FinishAliases(false);
	}

	static const int* SoundId(const std::string& name)
	{
		auto it = gSoundIds.find(name);
		if (it != gSoundIds.end()) return it->second;
		auto old = gAliases.find({ ModType::Sound, name });
		if (old == gAliases.end()) return nullptr;
		it = gSoundIds.find(name.substr(0, name.find(':') + 1) + old->second);
		return it == gSoundIds.end() ? nullptr : it->second;
	}

	bool Bind(ModInformation* mod, ModType kind, const char* name, ModTypeReference& output, bool required)
	{
		if (!mod || !ValidKind(kind) || !ValidName(name)) return false;
		for (const auto& binding : gBindings) if (binding.mOutput == &output) return false;
		output = {};
		gBindings.push_back({ { kind, name }, &output, required, mod->mModId });
		return true;
	}

	bool ResolveBindings()
	{
		bool valid = !gDuplicateId;
		for (const auto& binding : gBindings)
		{
			const auto& [kind, name] = binding.mName;
			auto& output = *binding.mOutput;
			if (kind == ModType::Sound) output.mSoundId = SoundId(name);
			else output.mType = Find(kind, name.c_str());
			if (!output.mSoundId && output.mType < 0 && binding.mRequired)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::ERROR, "%s: unresolved required type %d / %s",
					binding.mOwner.c_str(), (int)kind, name.c_str());
				valid = false;
			}
		}
		gBindings.clear();
		return valid;
	}

	bool OnMissing(ModInformation* mod, IMissingMappingEvent* event)
	{
		if (!mod || !event || event->GetVTableVersion() < 1 || !LocalName(mod->mModId.c_str()) || mod->mModId == "pvz")
			return false;
		auto& events = gMissingEvents[mod->mModId];
		for (auto& e : events) if (e.second == event) return false;
		events.emplace_back(mod, event);
		return true;
	}

	std::string ResolveSaveId(ModType kind, const std::string& owner, const std::string& id)
	{
		if (!ValidKind(kind) || !LocalName(owner.c_str()) || !LocalName(id.c_str()) || owner == "pvz") return id;
		if (auto alias = GetAlias(kind, owner, id)) return *alias;
		auto listeners = gMissingEvents.find(owner);
		if (listeners == gMissingEvents.end()) return id;
		auto prefix = owner + ":";
		auto full = prefix + id;
		auto exists = [&](const std::string& key) {
			if (kind == ModType::Sound) return gSoundIds.count(key) != 0;
			return gTypes.count({ kind, key }) != 0;
		};
		static thread_local bool resolving = false;
		if (resolving || exists(full)) return id;
		struct Reset { bool& mFlag; ~Reset() { mFlag = false; } } reset{ resolving };
		resolving = true;
		for (auto [mod, event] : listeners->second)
		{
			ModResourceFiles::Scope scope(*mod);
			const char* result = event->Remap({ kind, full.c_str() });
			if (!result) continue;
			std::string target(result);
			if (target.starts_with(prefix)) target.erase(0, prefix.size());
			if (LocalName(target.c_str()) && !gAliases.count({ kind, prefix + target }) && exists(prefix + target) &&
				(kind == ModType::Sound || Find(kind, (prefix + target).c_str()) >= 0)) return target;
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Invalid save mapping %s -> %s", full.c_str(), result);
		}
		return id;
	}

	int FindSaved(ModType kind, const char* name)
	{
		int current = Find(kind, name);
		if (current >= 0 || !ValidName(name) || gMissingEvents.empty()) return current;
		std::string key(name);
		auto sep = key.find(':');
		auto owner = key.substr(0, sep);
		auto target = ResolveSaveId(kind, owner, key.substr(sep + 1));
		return Find(kind, (owner + ":" + target).c_str());
	}

	std::string AudioName(ModType kind, const ModInformation* mod, const char* id)
	{
		if (!mod || !LocalName(mod->mModId.c_str()) || mod->mModId == "pvz" ||
			(id && !LocalName(id))) return {};
		auto prefix = mod->mModId + ":";
		auto taken = [&](const std::string& s) {
			return kind == ModType::Sound ? gSoundIds.count(s) : gRegisteredTypes.count({ kind, s });
		};
		if (id) return taken(prefix + id) ? std::string{} : prefix + id;
		std::string name;
		int index = 0;
		do name = prefix + "@" + std::to_string(index++); while (taken(name));
		return name;
	}

	void AddSound(const std::string& name, const int* liveId)
	{
		if (!name.empty() && liveId) gSoundIds.emplace(name, liveId);
	}

	const std::vector<SoundKey>& SoundKeys() { return gSoundKeys; }

	int FindSoundKey(const char* name)
	{
		if (!name) return -1;
		auto liveId = SoundId(name);
		if (!liveId && ValidName(name))
		{
			std::string full(name);
			auto sep = full.find(':');
			auto owner = full.substr(0, sep);
			liveId = SoundId(owner + ":" + ResolveSaveId(ModType::Sound, owner, full.substr(sep + 1)));
		}
		if (!liveId) return -1;
		auto entry = gSoundIndex.find(liveId);
		return entry == gSoundIndex.end() ? -1 : entry->second;
	}

	int Find(ModType theKind, const char* theName)
	{
		if (!theName) return -1;
		if (theKind == ModType::Sound)
		{
			auto sound = SoundId(theName);
			return sound ? *sound : -1;
		}
		auto it = gTypes.find({ theKind, theName });
		return it == gTypes.end() ? -1 : it->second;
	}

	int Query(ModType kind, const ModInformation* mod, const char* typeId, bool start)
	{
		if (!mod || !ValidKind(kind)) return -1;
		// Old cursor IDs have fewer restrictions than names in the shared type table.
		// Keep exact matches and resolve aliases through the same table as other types.
		if (kind == ModType::Cursor)
		{
			if (start) return mod->mNewCursorStartType;
			auto type = NewCursorManager::GetType(mod, typeId);
			if (type != CURSOR_TYPE_INVALID) return type;
		}
		if (!LocalName(mod->mModId.c_str()) || (!start && !LocalName(typeId))) return -1;
		const auto& owner = mod->mModId;
		auto prefix = owner + ":";
		if (kind == ModType::Sound)
		{
			if (!start) return Find(kind, (prefix + typeId).c_str());
			int first = -1;
			for (const auto& [name, id] : gSoundIds)
				if (name.starts_with(prefix) && *id >= 0 && (first < 0 || *id < first)) first = *id;
			return first;
		}
		const bool initializing = gModManager->IsInitializing();
		if (kind == ModType::SpecialSeedCard && initializing) return -1;
		if (start)
		{
			switch (kind)
			{
#define FUDIMO_EXISTING_START(Name) case ModType::Name: return mod->mNew##Name##StartType;
#define FUDIMO_SKIP_TYPE(Name)
				FUDIMO_FOR_EACH_MOD_TYPE(FUDIMO_EXISTING_START, FUDIMO_EXISTING_START, FUDIMO_SKIP_TYPE)
#undef FUDIMO_SKIP_TYPE
#undef FUDIMO_EXISTING_START
			case ModType::SpecialSeedCard: return mod->mNewSpecialSeedCardStartType;
			default: break;
			}
			if (!initializing)
			{
				auto first = gFirst.find({ kind, owner });
				return first == gFirst.end() ? -1 : first->second;
			}
		}
		else if (!initializing) return Find(kind, (prefix + typeId).c_str());

		// Registration is still open. Only consult the objects already allocated,
		// never predict a future ID from an unfinished table.
		int result = -1;
		bool duplicate = false;
		auto name = start ? prefix : prefix + typeId;
		auto check = [&](ModType table, const std::string& full, int type) {
			if (table != kind || (start ? !full.starts_with(prefix) : full != name)) return;
			if (!start && result >= 0 && type != result) duplicate = true;
			if (result < 0 || type < result) result = type;
		};
		if (kind == ModType::GameMode)
		{
			for (const auto& game : ModResourceManager::GetMiniGames())
				if (game.mModId == owner) check(kind, prefix + game.mLevelId, game.mGameMode);
		}
		else if (kind < ModType::Cursor) VisitMod(*mod, kind, true, check);
		else if (!start)
		{
			auto i = gRegisteredTypes.find({ kind, name });
			if (i != gRegisteredTypes.end()) return i->second;
		}
		else
		{
			for (auto i = gRegisteredTypes.lower_bound({ kind, prefix }); i != gRegisteredTypes.end() &&
				i->first.first == kind && i->first.second.starts_with(prefix); ++i)
				check(kind, i->first.second, i->second);
		}
		return duplicate ? -1 : result;
	}

	const char* GetName(ModType theKind, int theType)
	{
		if (theKind == ModType::Sound)
		{
			if (theType >= 0) for (const auto& [name, id] : gSoundIds)
				if (*id == theType) return name.c_str();
			return nullptr;
		}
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
		if (theKind == ModType::Sound)
		{
			static thread_local std::vector<int> ids;
			ids.clear();
			for (const auto& [name, id] : gSoundIds) if (*id >= 0) ids.push_back(*id);
			std::sort(ids.begin(), ids.end());
			ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
			return ids;
		}
		static const std::vector<int> aNone;
		auto it = gTypeList.find(theKind);
		return it == gTypeList.end() ? aNone : it->second;
	}

	void FinishTags(bool theGameModes)
	{
		if (!theGameModes) gTags.clear();
		else
		{
			FinishAliases(true);
			gTypeList.clear();
			for (const auto& [aKey, aName] : gNames) gTypeList[aKey.first].push_back(aKey.second);
		}
		std::set<TypeName> aPath, aFailed;
		for (const auto& aPair : gTagEntries)
			if ((aPair.first.first == ModType::GameMode) == theGameModes && !Resolve(aPair.first, aPath, aFailed))
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Unresolved or cyclic tag %s", aPair.first.second.c_str());
	}
}
