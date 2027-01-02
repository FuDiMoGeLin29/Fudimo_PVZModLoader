#include "../PVZ/PVZ.h"
#include "SeedBankPages.h"
#include "../PVZ/SexyAppFramework/SexyCommon.h"
#include "ModDataManager.h"
#include "ModDependencies.h"
#include <charconv>
#include <cmath>
#include "ModEventManager.h"
#include "ModManager.h"
#include "ModLoaderLogger.h"
#include "ModResourceManager.h"
#include "ModTypeManager.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include "../ModInterface/INewBackground.h"
#include "../ModInterface/IObjectRegistry.h"
#include "../ModInterface/IModDataReader.h"
#include "../ModInterface/INewProjectile.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/INewCoin.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/INewGridItem.h"
#include "../PVZ/Lawn/Resources.h"
#include <type_traits>
#include <deque>
#include <set>

#include "ModConditions.inl"

namespace ModDataManager
{
	ModIni::Result ReadManifest(ModInformation& theMod)
	{
		std::vector<ModIni::Entry> aLines;
		auto aPath = theMod.mDllDirectory + "\\" + PACK_NAME;
		auto aResult = ModIni::Read(aPath, aLines, 65536, true);
		if (aResult != ModIni::Result::Ok) return aResult;

		int aCount = -1;
		std::set<std::string> aSeen;
		for (auto& e : aLines)
		{
			auto& k = e.mKey;
			for (auto& c : k) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
			if (k != "dependmodid" && !aSeen.insert(k).second) return ModIni::Result::Invalid;
			if (k == "modid") theMod.mModId = e.mValue;
			else if (k == "modname") theMod.mModName = e.mValue;
			else if (k == "moddescription") theMod.mModDescription = e.mValue;
			else if (k == "modauthor") theMod.mModAuthor = e.mValue;
			else if (k == "modversion") theMod.mModVersion = e.mValue;
			else if (k == "modicon") theMod.mModIcon = e.mValue;
			else if (k == "modcover") theMod.mModCover = e.mValue;
			else if (k == "packtype")
			{
				if (!_stricmp(e.mValue.c_str(), "Resources")) theMod.mUseData = false;
				else if (!_stricmp(e.mValue.c_str(), "Data")) theMod.mUseResources = false;
				else if (_stricmp(e.mValue.c_str(), "Both")) return ModIni::Result::Invalid;
			}
			else if (k == "datapriority" || k == "resourcepriority")
			{
				auto& priority = k == "datapriority" ? theMod.mDataPriority : theMod.mResourcePriority;
				if (!ModIni::ParseInt(e.mValue, priority)) return ModIni::Result::Invalid;
			}
			else if (k == "updateurl")
			{
				// Only the launcher reads update information, after explicit confirmation.
				if (e.mValue.size() > 2048 || e.mValue.find_first_of("\r\n") != std::string::npos)
					return ModIni::Result::Invalid;
			}
			else if (k == "dependmodcount")
			{
				if (!ModIni::ParseInt(e.mValue, aCount) || aCount < 0 || aCount > 4096) return ModIni::Result::Invalid;
			}
			else if (k == "dependmodid")
			{
				if (e.mValue.empty() || e.mValue.find_first_of("\r\n") != std::string::npos || theMod.mDependModIds.size() >= 4096)
					return ModIni::Result::Invalid;
				theMod.mDependModIds.push_back(e.mValue);
			}
			else return ModIni::Result::Invalid;
		}
		if (!ModIni::ValidKey(theMod.mModId.c_str()) || theMod.mModId == "pvz" ||
			(aCount != -1 && aCount != (int)theMod.mDependModIds.size())) return ModIni::Result::Invalid;
		if (theMod.mModName.empty()) theMod.mModName = theMod.mModId;
		theMod.mDataOnly = true;
		theMod.mDllName = PACK_NAME;
		return ModIni::Result::Ok;
	}

	using Entry = ModIni::Entry;
	static const std::map<std::string, ModType> gKinds = {
		{ "Plant", ModType::Plant }, { "Projectile", ModType::Projectile }, { "Zombie", ModType::Zombie },
		{ "SpecialSeedCard", ModType::SpecialSeedCard }, { "Reanimation", ModType::Reanimation },
		{ "LawnMower", ModType::LawnMower }, { "Coin", ModType::Coin }, { "GridItem", ModType::GridItem },
		{ "Background", ModType::Background }, { "Cursor", ModType::Cursor }, { "GameMode", ModType::GameMode },
		{ "RenderItem", ModType::RenderItem },
		{ "GameScene", ModType::GameScene },
		{ "PoolEffect", ModType::PoolEffect }, { "CutScene", ModType::CutScene },
		{ "CrazyDaveDialog", ModType::CrazyDaveDialog },
		{ "PlantingReason", ModType::PlantingReason },
		{ "ZenTool", ModType::ZenTool },
		{ "Emitter", ModType::Emitter }, { "ParticleField", ModType::ParticleField }, { "Curve", ModType::Curve },
		{ "ChallengePage", ModType::ChallengePage },
		{ "AlmanacPage", ModType::AlmanacPage }, { "Award", ModType::Award }, { "Dialog", ModType::Dialog },
		{ "ScaryPot", ModType::ScaryPot }, { "PottedPlantNeed", ModType::PottedPlantNeed },
		{ "AttachEffect", ModType::AttachEffect }, { "FilterEffect", ModType::FilterEffect }, { "DrawVariation", ModType::DrawVariation },
		{ "Helm", ModType::Helm }, { "Shield", ModType::Shield }, { "MagnetItem", ModType::MagnetItem }, { "ProjectileMotion", ModType::ProjectileMotion }, { "CoinMotion", ModType::CoinMotion },
		{ "MessageStyle", ModType::MessageStyle }, { "Advice", ModType::Advice },
		{ "Garden", ModType::Garden },
		{ "GameObject", ModType::GameObject },
		{ "StorePage", ModType::StorePage }, { "StoreItem", ModType::StoreItem },
		{ "GridSquare", ModType::GridSquare }, { "PlantRow", ModType::PlantRow },
		{ "Particle", ModType::Particle }, { "Trail", ModType::Trail },
		{ "Music", ModType::Music }, { "Foley", ModType::Foley }, { "Sound", ModType::Sound }
	};

	static void Invalid(const ModInformation& theMod, const Entry& e)
	{
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s\\data\\Fudimo.ini(%d): invalid [%s] %s",
			theMod.mDllDirectory.c_str(), e.mLine, e.mSection.c_str(), e.mKey.c_str());
	}

	static std::vector<std::string> Split(const std::string& theValue)
	{
		std::vector<std::string> aList;
		for (size_t i = 0;;)
		{
			auto aComma = theValue.find(',', i);
			aList.push_back(ModIni::Trim(theValue.substr(i, aComma - i)));
			if (aComma == std::string::npos) return aList;
			i = aComma + 1;
		}
	}
}

#include "ModDataMap.inl"
#include "ModDataItems.inl"
#include "ModDataCards.inl"
#include "ModDataTypes.inl"
#include "ModDataLayout.inl"

namespace ModDataManager
{
	static bool AddTag(const Entry& e)
	{
		auto it = gKinds.find(e.mSection.substr(4));
		if (it == gKinds.end() || !ModTypeManager::ValidName(e.mKey.c_str())) return false;
		auto aMembers = Split(e.mValue);
		for (const auto& s : aMembers)
		{
			const char* aName = s.c_str();
			if (*aName == '?') ++aName;
			if (*aName == '#') ++aName;
			if (!ModTypeManager::ValidName(aName)) return false;
		}
		for (const auto& s : aMembers) ModTypeManager::RegisterTag(it->second, e.mKey.c_str(), s.c_str());
		return true;
	}

	static bool Select(ModType theKind, const std::string& theName, std::vector<int>& theTypes)
	{
		if (theName.starts_with('#'))
		{
			auto aTag = ModTypeManager::GetTag(theKind, theName.c_str() + 1);
			if (!aTag) return false;
			theTypes.insert(theTypes.end(), aTag->begin(), aTag->end());
			return true;
		}
		int aType = ModTypeManager::Find(theKind, theName.c_str());
		if (aType < 0) return false;
		theTypes.push_back(aType);
		return true;
	}

	struct Field
	{
		ModType mKind;
		int mMin;
		int mMax;
		int& (*mValue)(int);
	};

	// 仅开放有明确取值范围的数据，不能从文件传入地址、偏移、指针或类型编号。
	static const std::map<std::string, Field> gFields = {
		{ "Plant.Cost", { ModType::Plant, 0, 9990, [](int i) -> int& { return gPlantDefs[i].mSeedCost; } } },
		{ "Plant.Recharge", { ModType::Plant, 1, 1000000, [](int i) -> int& { return gPlantDefs[i].mRefreshTime; } } },
		{ "Plant.LaunchRate", { ModType::Plant, 15, 1000000, [](int i) -> int& { return gPlantDefs[i].mLaunchRate; } } },
		{ "Projectile.Damage", { ModType::Projectile, 0, 1000000, [](int i) -> int& { return gProjectileDefinition[i].mDamage; } } },
		{ "Zombie.Weight", { ModType::Zombie, 0, 10000, [](int i) -> int& { return GetZombieDefinition((ZombieType)i).mPickWeight; } } },
		{ "Zombie.Value", { ModType::Zombie, 1, 10000, [](int i) -> int& { return GetZombieDefinition((ZombieType)i).mZombieValue; } } },
		{ "Zombie.StartingLevel", { ModType::Zombie, 0, 50, [](int i) -> int& { return GetZombieDefinition((ZombieType)i).mStartingLevel; } } },
		{ "Zombie.FirstWave", { ModType::Zombie, 0, MAX_ZOMBIE_WAVES, [](int i) -> int& { return GetZombieDefinition((ZombieType)i).mFirstAllowedWave; } } }
	};

	using Overrides = std::map<std::pair<const Field*, int>, int>;
	static Overrides gOverrides, gOriginal;

	static bool AddRule(const Entry& e, Overrides& theChanges)
	{
		auto it = gFields.find(e.mSection);
		if (it == gFields.end()) return false;
		const auto& aField = it->second;
		int aValue;
		std::vector<int> aTypes;
		if (!ModIni::ParseInt(e.mValue, aValue) || aValue < aField.mMin || aValue > aField.mMax ||
			!Select(aField.mKind, e.mKey, aTypes)) return false;
		if (aField.mKind == ModType::Plant)
			for (int i : aTypes)
			{
				if (i >= NUM_SEED_TYPES && i <= SEED_ZOMBIE_IMP) return false;
				// 产阳光植物在初始化时使用 RandRangeInt(300, mLaunchRate / 2)。
				if (e.mSection == "Plant.LaunchRate" && aValue < 600 &&
					(i == SEED_SUNFLOWER || i == SEED_TWINSUNFLOWER || i == SEED_SUNSHROOM)) return false;
			}
		for (int i : aTypes)
		{
			auto [it, added] = theChanges.emplace(std::make_pair(&aField, i), aValue);
			if (!added && it->second != aValue)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::INFO, "Data override [%s] %s (%d), line %d: %d -> %d",
					e.mSection.c_str(), e.mKey.c_str(), i, e.mLine, it->second, aValue);
				it->second = aValue;
			}
		}
		return true;
	}

	void ApplyDefinitions()
	{
		for (const auto& [aKey, aValue] : gOverrides)
		{
			int& aField = aKey.first->mValue(aKey.second);
			gOriginal.try_emplace(aKey, aField);
			aField = aValue;
		}
	}

	class DataLoot : public ILootModifier
	{
		struct Drop
		{
			CoinType mCoin;
			int mCount;
			int mChance;
			int mZombie = -1;
			const std::vector<int>* mTag = nullptr;
			bool Matches(int theType) const
			{
				if (!mTag) return mZombie == theType;
				return std::find(mTag->begin(), mTag->end(), theType) != mTag->end();
			}
		};
		std::vector<Drop> mDrops;
	public:
		bool Add(const Entry& e)
		{
			auto aList = Split(e.mValue);
			if (aList.empty() || aList.size() > 3) return false;
			int aType = ModTypeManager::Find(ModType::Coin, aList[0].c_str());
			// 可用的普通资源、巧克力和 Mod 掉落物。奖励、可用卡牌等还需要额外状态。
			if (!CanDrop(aType)) return false;
			Drop aDrop{ (CoinType)aType, 1, 10000 };
			if (aList.size() >= 2 && (!ModIni::ParseInt(aList[1], aDrop.mChance) || aDrop.mChance < 0 || aDrop.mChance > 10000))
				return false;
			if (aList.size() >= 3 && (!ModIni::ParseInt(aList[2], aDrop.mCount) || aDrop.mCount < 1 || aDrop.mCount > ZombieLoot::MAX_COINS))
				return false;
			// 标签在注册结束后保持不变。多条掉落规则可以共用一份成员列表。
			if (e.mKey.starts_with('#'))
			{
				aDrop.mTag = ModTypeManager::GetTag(ModType::Zombie, e.mKey.c_str() + 1);
				if (!aDrop.mTag) return false;
			}
			else
			{
				aDrop.mZombie = ModTypeManager::Find(ModType::Zombie, e.mKey.c_str());
				if (aDrop.mZombie < 0) return false;
			}
			mDrops.push_back(std::move(aDrop));
			return true;
		}

		void ModifyLoot(Zombie* theZombie, ZombieLoot& theLoot) override
		{
			for (const auto& aDrop : mDrops)
			{
				if (!aDrop.mChance || !aDrop.Matches(theZombie->mZombieType)) continue;
				if (aDrop.mChance == 10000 || Sexy::Rand(10000) < aDrop.mChance) theLoot.Add(aDrop.mCoin, aDrop.mCount);
			}
		}
	};

	// 重载仅更新会在运行中重新读取的定义表字段和掉落规则。
	// 类型、关卡、标签和其他 Mod 注册的段仍按启动时的顺序和内容保留。
	struct Reader
	{
		ModInformation* mMod;
		IModDataReader* mReader;
	};
	static std::map<std::string, Reader> gReaders;

#include "ModDataCodec.inl"

	struct LiveRules
	{
		bool mPresent = false;
		DataLoot mLoot;
	};

	struct RuleFile
	{
		ModInformation* mMod;
		std::vector<Entry> mFixed;
		LiveRules mLive;
		BoardRules mBoard;
	};
	static std::deque<RuleFile> gRules;
	static bool gReloading = false;

	static bool CanReload(const Entry& e)
	{
		return e.mSection == "Loot" || gFields.count(e.mSection) || gLiveReaders.count(e.mSection);
	}

	static bool ReadChanges(const RuleFile& theFile, Overrides& theChanges, LiveRules& theLive, DataReload& readers)
	{
		auto& aMod = *theFile.mMod;
		auto aPath = aMod.mDllDirectory + "\\data\\Fudimo.ini";
		std::vector<Entry> aLines;
		auto status = ModIni::Read(aPath, aLines, 1024 * 1024);
		// 允许首次创建规则文件。已经成功读取过的文件消失时保留上一次结果，避免编辑器保存期间丢失覆盖。
		if (status == ModIni::Result::Missing && !theFile.mLive.mPresent) return true;
		if (status != ModIni::Result::Ok || !FilterConditions(aMod, aLines, aPath.c_str()))
		{
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot reload %s", aPath.c_str());
			return false;
		}

		theLive.mPresent = true;
		auto it = theFile.mFixed.begin();
		for (const auto& e : aLines)
		{
			if (gLiveReaders.count(e.mSection)) continue;
			if (CanReload(e))
			{
				if (e.mSection == "Loot" ? theLive.mLoot.Add(e) : AddRule(e, theChanges)) continue;
				Invalid(aMod, e);
				return false;
			}

			if (it == theFile.mFixed.end() || e.mSection != it->mSection || e.mKey != it->mKey || e.mValue != it->mValue)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s(%d): [%s] requires restart",
					aPath.c_str(), e.mLine, e.mSection.c_str());
				return false;
			}
			++it;
		}
		if (it == theFile.mFixed.end()) return readers.Read(aMod, aLines);
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s: removal of [%s] requires restart",
			aPath.c_str(), it->mSection.c_str());
		return false;
	}

	bool Reload()
	{
		if (GetCurrentThreadId() != ModEventManager::gGameThread.load() || gReloading) return false;
		struct Finish { ~Finish() { gReloading = false; } } finish;
		gReloading = true;
		DataReload readers;
		if (!readers.Begin()) return false;
		Overrides aChanges;
		std::vector<LiveRules> live(gRules.size());
		std::vector<size_t> order;
		for (size_t i = 0; i < gRules.size(); ++i) order.push_back(i);
		std::stable_sort(order.begin(), order.end(), [](size_t a, size_t b) {
			return gRules[a].mMod->mDataPriority < gRules[b].mMod->mDataPriority;
		});
		for (auto i : order)
			if (!ReadChanges(gRules[i], aChanges, live[i], readers)) return false;
		if (!readers.Validate()) return false;

		// 一次校验所有文件和受影响的字段。DLL 在 AfterDefinitions 或游戏中改写的值不能被悄悄还原。
		Overrides aRestore;
		for (auto& [aKey, aValue] : gOverrides)
		{
			auto it = aChanges.find(aKey);
			if (it != aChanges.end() && it->second == aValue) continue;
			if (aKey.first->mValue(aKey.second) != aValue)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING,
					"Definition modified outside data packs: %s, type %d. Reload cancelled.",
					ModTypeManager::GetName(aKey.first->mKind, aKey.second), aKey.second);
				return false;
			}
			if (it == aChanges.end()) aRestore[aKey] = gOriginal.at(aKey);
		}

		// 删除覆盖项时恢复第一次覆盖前的数据。新覆盖项也必须记住原值。
		for (auto& [aKey, aValue] : aChanges)
			if (!gOverrides.count(aKey)) gOriginal[aKey] = aKey.first->mValue(aKey.second);
		for (auto& [aKey, aValue] : aRestore)
		{
			aKey.first->mValue(aKey.second) = aValue;
			gOriginal.erase(aKey);
		}
		for (auto& [aKey, aValue] : aChanges)
		{
			auto it = gOverrides.find(aKey);
			if (it == gOverrides.end() || it->second != aValue) aKey.first->mValue(aKey.second) = aValue;
		}
		gOverrides.swap(aChanges);
		for (size_t i = 0; i < gRules.size(); ++i)
			gRules[i].mLive = std::move(live[i]);

		readers.Commit();
		ModEventManager::ForEach(ModEventManager::gModEvents, [](IModEvent* e) { e->OnDataReloaded(); });
		return true;
	}

	// 配置关卡与 DLL 关卡共用注册、选关、胜负、出怪和读档流程。
	class DataMiniGame : public INewMiniGame
	{
		std::string mName;
		std::string mId;
		MiniGameDefinition mDefinition;
		MiniGameSettings mSettings;
		DataMap mMap;
		std::vector<int> mSeeds;
		std::vector<int> mZombies;
		std::map<int, MiniGameWave> mWaves;

		bool ReadSeeds(const std::string& theText)
		{
			for (const auto& aSeed : Split(theText))
			{
				ModType aKind = aSeed.starts_with("card:") ? ModType::SpecialSeedCard : ModType::Plant;
				auto aName = aKind == ModType::SpecialSeedCard ? aSeed.substr(5) : aSeed;
				if (!Select(aKind, aName, mSeeds) || !SeedBankPages::ValidCount((int)mSeeds.size())) return false;
			}
			for (int aType : mSeeds)
				if (aType >= NUM_SEED_TYPES && aType <= SEED_ZOMBIE_IMP) return false;
			return !mSeeds.empty();
		}

		bool ReadWave(const Entry& e)
		{
			int aNumber;
			if (!ModIni::ParseInt(e.mKey.substr(5), aNumber) || aNumber < 1 || aNumber > MAX_ZOMBIE_WAVES) return false;
			MiniGameWave aWave = {};
			for (const auto& aPart : Split(e.mValue))
			{
				int aCount = 1;
				auto aStar = aPart.rfind('*');
				if (aStar != std::string::npos && !ModIni::ParseInt(ModIni::Trim(aPart.substr(aStar + 1)), aCount)) return false;
				std::vector<int> aTypes;
				if (!Select(ModType::Zombie, ModIni::Trim(aPart.substr(0, aStar)), aTypes)) return false;
				for (int aType : aTypes)
					if (!aWave.Add((ZombieType)aType, aCount)) return false;
			}
			return aWave.mCount > 0 && mWaves.emplace(aNumber - 1, aWave).second;
		}

		bool ReadEntry(const Entry& e)
		{
			auto& d = mDefinition;
			const auto& k = e.mKey;
			const auto& v = e.mValue;
			if (k.starts_with("Map.")) return mMap.Read(e);
			if (k == "Mower" || k.starts_with("Mower.") || k.starts_with("Plant.") ||
				k.starts_with("Coin.") || k.starts_with("GridItem.")) return mLayout.Read(e);
			if (k == "Name")
			{
				mName = v;
				return !mName.empty() && mName.size() <= 128;
			}
			if (k == "Icon") return ModIni::ParseInt(v, d.mIconIndex) && d.mIconIndex >= 0 && d.mIconIndex < 22;
			if (k == "Background")
			{
				d.mBackground = ModTypeManager::Find(ModType::Background, v.c_str());
				return d.mBackground >= 0;
			}
			if (k == "StartingSun") return ModIni::ParseInt(v, d.mStartingSun);
			if (k == "WaveCount") return ModIni::ParseInt(v, d.mWaveCount) && d.mWaveCount > 0;
			if (k == "Seeds") return ReadSeeds(v);
			if (k == "Zombies")
			{
				std::set<int> aSeen;
				for (const auto& aName : Split(v))
				{
					std::vector<int> aTypes;
					if (!Select(ModType::Zombie, aName, aTypes)) return false;
					for (int aType : aTypes) if (aSeen.insert(aType).second) mZombies.push_back(aType);
				}
				return !mZombies.empty();
			}
			if (k.starts_with("Wave.")) return ReadWave(e);
			if (k == "NoSun" || k == "NoMowers" || k == "ConveyorBelt")
			{
				bool aValue;
				if (!ModIni::ParseBool(v, aValue)) return false;
				if (k == "ConveyorBelt") d.mConveyorBelt = aValue;
				else if (aValue) d.mFlags |= k == "NoSun" ? MINIGAME_NO_SUN : MINIGAME_NO_MOWERS;
				return true;
			}
			if (k == "Page" || k == "Row" || k == "Col")
			{
				if (k == "Page" && v.find(':') != std::string::npos)
				{
					d.mPage = ModTypeManager::Find(ModType::ChallengePage, v.c_str());
					d.mUseCustomPlacement = 2;
					return d.mPage >= MAX_CHALLANGE_PAGES;
				}
				if (!d.mUseCustomPlacement) d.mUseCustomPlacement = 1;
				if (k == "Page") return ModIni::ParseInt(v, d.mPage) && d.mPage >= 0 && d.mPage < 4096;
				if (k == "Row") return ModIni::ParseInt(v, d.mRow) && d.mRow >= 0 && d.mRow < 4;
				return ModIni::ParseInt(v, d.mCol) && d.mCol >= 0 && d.mCol < 5;
			}

			static const std::map<std::string, int MiniGameSettings::*> aSwitches = {
				{ "ChooseSeeds", &MiniGameSettings::mChooseSeeds }, { "ShowShovel", &MiniGameSettings::mShowShovel },
				{ "ShowBowlingLine", &MiniGameSettings::mShowBowlingLine }, { "GraveStones", &MiniGameSettings::mGraveStones },
				{ "Fog", &MiniGameSettings::mFog }, { "MustacheMode", &MiniGameSettings::mMustacheMode },
				{ "SuperMowerMode", &MiniGameSettings::mSuperMowerMode }, { "FutureMode", &MiniGameSettings::mFutureMode },
				{ "PinataMode", &MiniGameSettings::mPinataMode }, { "DanceMode", &MiniGameSettings::mDanceMode },
				{ "DaisyMode", &MiniGameSettings::mDaisyMode }, { "SukhbirMode", &MiniGameSettings::mSukhbirMode }
			};
			if (auto it = aSwitches.find(k); it != aSwitches.end())
			{
				bool aValue;
				if (!ModIni::ParseBool(v, aValue)) return false;
				mSettings.*it->second = aValue;
				return true;
			}
			static const std::map<std::string, int MiniGameSettings::*> aNumbers = {
				{ "SeedSlots", &MiniGameSettings::mSeedSlots }, { "FirstWaveDelay", &MiniGameSettings::mFirstWaveDelay },
				{ "WaveInterval", &MiniGameSettings::mWaveInterval }, { "WavesPerFlag", &MiniGameSettings::mWavesPerFlag },
				{ "ConveyorDelay", &MiniGameSettings::mConveyorDelay }, { "SunCountDown", &MiniGameSettings::mSunCountDown },
				{ "MaxSunPlants", &MiniGameSettings::mMaxSunPlants }, { "ChallengeScore", &MiniGameSettings::mChallengeScore },
				{ "MusicTune", &MiniGameSettings::mMusicTune }, { "RainCounter", &MiniGameSettings::mRainCounter },
				{ "FogBlownCountDown", &MiniGameSettings::mFogBlownCountDown }, { "BoardRandSeed", &MiniGameSettings::mBoardRandSeed },
				{ "RiseFromGraveCounter", &MiniGameSettings::mRiseFromGraveCounter }, { "TimeStopCounter", &MiniGameSettings::mTimeStopCounter },
				{ "NumSunsFallen", &MiniGameSettings::mNumSunsFallen }, { "SurvivalStage", &MiniGameSettings::mSurvivalStage },
				{ "ChallengeStateCounter", &MiniGameSettings::mChallengeStateCounter }
			};
			auto it = aNumbers.find(k);
			int aValue;
			if (it == aNumbers.end() || !ModIni::ParseInt(v, aValue) || aValue < 0) return false;
			if (k == "SeedSlots" ? !SeedBankPages::ValidCount(aValue) : aValue > 10000000) return false;
			mSettings.*it->second = aValue;
			return true;
		}
	public:
		Layout mLayout;
		explicit DataMiniGame(const std::string& theId) : mId(theId) {}
		bool Read(const ModInformation& theMod, const std::vector<const Entry*>& theEntries)
		{
			if (!ModIni::ValidKey(mId.c_str())) return false;
			std::set<std::string> aSeen;
			for (auto e : theEntries)
			{
				if (!aSeen.insert(e->mKey).second || !ReadEntry(*e))
				{
					Invalid(theMod, *e);
					return false;
				}
			}
			return !mName.empty() && mMap.Valid() && mLayout.Valid(mDefinition, mMap) &&
				(mWaves.empty() || mWaves.rbegin()->first < mDefinition.mWaveCount);
		}

		int Register(ModInformation* theMod)
		{
			size_t bytes = mMap.Storage(mDefinition.mBackground);
			if (bytes > MAX_PACK_MAP_BYTES - gPackMapBytes)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Map storage limit reached for %s:%s",
					theMod->mModId.c_str(), mId.c_str());
				return -1;
			}
			int mode = ModResourceManager::RegisterNewMiniGame(this, theMod);
			mMap.ReleaseTiles();
			if (mode >= 0) gPackMapBytes += bytes;
			return mode;
		}

		const char* GetLevelId() override { return mId.c_str(); }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			auto d = mDefinition;
			d.mName = mName.c_str();
			d.mSeedCount = (int)mSeeds.size();
			d.mSeedTypes = mSeeds.data();
			d.mZombieTypeCount = (int)mZombies.size();
			d.mZombieTypes = mZombies.data();
			return d;
		}

		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			int bg = mDefinition.mBackground;
			auto terrain = ModResourceManager::GetBackgroundSettings(bg).mTerrain;
			if (terrain != BACKGROUND_CUSTOM) terrain = ModResourceManager::GetTerrain(bg);
			return mMap.Get(d, terrain);
		}
		void GetLevelSettings(MiniGameSettings& theSettings) override { theSettings = mSettings; }
		void PickZombieWave(Board*, int theWave, MiniGameWave& theZombies) override
		{
			auto it = mWaves.find(theWave);
			if (it != mWaves.end()) theZombies = it->second;
		}
	};
	static std::deque<DataMiniGame> gGames;

	bool RegisterReader(ModInformation* theMod, const char* theName, IModDataReader* theReader)
	{
		if (!theMod || !ModIni::ValidKey(theName) || !ModTypeManager::LocalName(theMod->mModId.c_str()) ||
			theMod->mModId == "pvz" || !theReader || theReader->GetVTableVersion() < 1) return false;
		auto key = theMod->mModId + ":" + theName;
		return !gLiveReaders.count(key) && gReaders.emplace(key, Reader{ theMod, theReader }).second;
	}

	static void ReadSections(ModInformation* theMod, const std::vector<Entry>& theLines)
	{
		std::vector<const Entry*> anOrder;
		std::map<std::string, std::vector<ModDataValue>> aSections;
		for (const auto& e : theLines)
		{
			if (e.mSection.find(':') == std::string::npos || gLiveReaders.count(e.mSection)) continue;
			auto& aValues = aSections[e.mSection];
			if (aValues.empty()) anOrder.push_back(&e);
			aValues.push_back({ e.mKey.c_str(), e.mValue.c_str(), e.mLine });
		}
		for (auto e : anOrder)
		{
			auto it = gReaders.find(e->mSection);
			if (it == gReaders.end())
			{
				Invalid(*theMod, *e);
				continue;
			}
			const auto& aValues = aSections.at(e->mSection);
			ModDataSection aView{ theMod->mModId.c_str(), e->mSection.c_str(), aValues.data(), (int)aValues.size() };
			ModResourceFiles::Scope aScope(*it->second.mMod);
			if (!it->second.mReader->ReadData(aView)) Invalid(*theMod, *e);
		}
	}

	static void LoadRules(RuleFile& aFile, const std::vector<Entry>& theLines)
	{
		std::vector<std::string> anOrder;
		std::map<std::string, std::vector<const Entry*>> aGames;
		// 预留稳定的监听对象，重载时可以从零添加掉落，且不改变事件优先级。
		auto theMod = aFile.mMod;
		aFile.mLive.mPresent = true;
		for (const auto& e : theLines)
		{
			if (!CanReload(e)) aFile.mFixed.push_back(e);
			if (ObjectSection(e) || e.mSection.starts_with("Alias.") || e.mSection.starts_with("Tag.") || e.mSection.find(':') != std::string::npos) continue;
			if (e.mSection.starts_with("MiniGame."))
			{
				auto anId = e.mSection.substr(9);
				if (!aGames.count(anId)) anOrder.push_back(anId);
				aGames[anId].push_back(&e);
			}
			else if (e.mSection == "Loot" ? !aFile.mLive.mLoot.Add(e) : !gFields.count(e.mSection)) Invalid(*theMod, e);
		}
		for (const auto& anId : anOrder)
		{
			DataMiniGame& aGame = gGames.emplace_back(anId);
			int aMode = aGame.Read(*theMod, aGames.at(anId)) ? aGame.Register(theMod) : -1;
			if (aMode < 0)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Rejected MiniGame %s:%s", theMod->mModId.c_str(), anId.c_str());
				gGames.pop_back();
			}
			else
			{
				ModTypeManager::AddGame(theMod->mModId, anId, aMode);
				if (!aGame.mLayout.Empty()) aFile.mBoard.mLevels.emplace(aMode, std::move(aGame.mLayout));
			}
		}
		for (auto& aName : gBlockers[theMod])
		{
			int t = ModTypeManager::Find(ModType::GridItem, aName.c_str());
			if (t > GRIDITEM_IZOMBIE_BRAIN) aFile.mBoard.mBlocked.insert((GridItemType)t);
		}
		if (!aFile.mBoard.mLevels.empty() || !aFile.mBoard.mBlocked.empty())
			ModEventManager::Register<IBoardEvent>(ModEventManager::gBoardEvents, theMod, &aFile.mBoard);
	}

	void Load(const std::vector<ModInformation*>& theOrder)
	{
		for (auto& aPlant : gPlants) aPlant.Resolve();
		for (auto& aCard : gCards) aCard.Resolve();
		for (auto aMod : theOrder)
		{
			auto it = gFiles.find(aMod);
			if (it == gFiles.end()) continue;
			for (const auto& e : it->second)
				if (e.mSection.starts_with("Tag.") && e.mSection.find(':') == std::string::npos && !AddTag(e)) Invalid(*aMod, e);
		}
		// 先解析选卡和出怪使用的标签。GameMode 需要等文件内的关卡也已注册后才能解析。
		ModTypeManager::FinishTags(false);
		std::vector<RuleFile*> order;
		for (auto aMod : theOrder)
		{
			if (!aMod->mUseData) continue;
			auto& file = gRules.emplace_back();
			file.mMod = aMod;
			order.push_back(&file);
			auto it = gFiles.find(aMod);
			if (it != gFiles.end()) LoadRules(file, it->second);
		}
		ModTypeManager::FinishTags(true);

		// 类型和关卡按依赖顺序注册。数值覆盖和自定义数据按单独的优先级合并，数值大者最后应用。
		std::stable_sort(order.begin(), order.end(), [](auto a, auto b) {
			return a->mMod->mDataPriority < b->mMod->mDataPriority;
		});
		DataReload readers;
		bool valid = readers.Begin();
		for (auto file : order)
		{
			auto mod = file->mMod;
			ModEventManager::Register<ILootModifier>(ModEventManager::gLootModifiers, mod, &file->mLive.mLoot);
			auto it = gFiles.find(mod);
			if (it == gFiles.end()) continue;
			for (const auto& e : it->second)
				if (gFields.count(e.mSection) && !AddRule(e, gOverrides)) Invalid(*mod, e);
			ReadSections(mod, it->second);
			if (valid) valid = readers.Read(*mod, it->second);
		}
		if (valid && readers.Validate()) readers.Commit();
		gFiles.clear();
		gBlockers.clear();
	}
}
#include "ResourcePackIndex.inl"
