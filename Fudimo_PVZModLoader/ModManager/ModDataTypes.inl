// Included by ModDataManager.cpp. Own all strings and objects until game shutdown.
// The C++ and INI paths share the same registration calls, definitions and save IDs.
namespace ModDataManager
{
	class DataProjectile : public INewProjectile
	{
		std::string mId;
		int mDamage = 20;
		float mScale = 1;
	public:
		DataImage mImage;
		explicit DataProjectile(const std::string& theId) : mId(theId) {}
		const char* GetTypeId() override { return mId.c_str(); }
		bool Read(const Entry& e)
		{
			if (e.mKey == "Damage") return ModIni::ParseInt(e.mValue, mDamage) && mDamage >= 0 && mDamage <= 1000000;
			if (e.mKey == "Scale") return ModIni::ParseFloat(e.mValue, mScale) && mScale >= 0.1f && mScale <= 5;
			return e.mKey == "Image" && mImage.Read(e.mValue);
		}
		ProjectileDefinition GetProjectileDef() override { return { PROJECTILE_PEA, 0, mDamage }; }
		Sexy::Image* GetProjectileImage(Projectile*, IExtraClass*) override
		{
			return mImage.Get();
		}
		void OverrideScaleAndMirror(Projectile*, IExtraClass*, float& theScale, bool&) override { theScale *= mScale; }
		void OverrideShadowOffsetAndScaleAndStretch(Projectile*, IExtraClass*, float&, float&, float& theScale, float&) override
		{
			theScale *= mScale;
		}
	};

	class DataPlant : public INewPlant
	{
		std::string mId;
		std::string mName;
		std::string mShot;
		SeedType mBase = SEED_CACTUS;
		ProjectileType mProjectile = PROJECTILE_PEA;
		int mHealth = 0;
		int mCost = -1;
		int mRecharge = -1;
		int mLaunchRate = -1;
		bool mShow = true;
	public:
		explicit DataPlant(const std::string& theId) : mId(theId) {}
		const char* GetTypeId() override { return mId.c_str(); }
		bool IsShowInSeedPacket() override { return mShow; }
		bool Read(const Entry& e)
		{
			const auto& v = e.mValue;
			if (e.mKey == "NameKey")
			{
				mName = v;
				return ModIni::ValidKey(v.c_str()) && v.size() <= 48;
			}
			if (e.mKey == "Base")
			{
				if (v == "pvz:SEED_CACTUS") mBase = SEED_CACTUS;
				else if (v == "pvz:SEED_WALLNUT") mBase = SEED_WALLNUT;
				else return false;
				return true;
			}
			if (e.mKey == "Health") return ModIni::ParseInt(v, mHealth) && mHealth > 0 && mHealth <= 1000000;
			if (e.mKey == "Cost") return ModIni::ParseInt(v, mCost) && mCost >= 0 && mCost <= 9990;
			if (e.mKey == "Recharge") return ModIni::ParseInt(v, mRecharge) && mRecharge >= 1 && mRecharge <= 1000000;
			if (e.mKey == "LaunchRate") return ModIni::ParseInt(v, mLaunchRate) && mLaunchRate >= 15 && mLaunchRate <= 1000000;
			if (e.mKey == "ShowInSeedPacket") return ModIni::ParseBool(v, mShow);
			if (e.mKey == "Projectile")
			{
				mShot = v;
				return ModTypeManager::ValidName(v.c_str());
			}
			return false;
		}
		bool Valid() const
		{
			return mBase != SEED_WALLNUT || (mShot.empty() && mLaunchRate < 0);
		}
		void Resolve()
		{
			if (mShot.empty()) return;
			int aType = ModTypeManager::Find(ModType::Projectile, mShot.c_str());
			if (aType == PROJECTILE_PEA || aType == PROJECTILE_SNOWPEA || aType == PROJECTILE_SPIKE || aType >= NUM_PROJECTILES)
				mProjectile = (ProjectileType)aType;
			else
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s: unknown or incompatible shot %s, using pea", mId.c_str(), mShot.c_str());
		}
		PlantDefinition GetPlantDef() override
		{
			auto d = gPlantDefs[mBase];
			if (mCost >= 0) d.mSeedCost = mCost;
			if (mRecharge >= 0) d.mRefreshTime = mRecharge;
			if (mLaunchRate >= 0) d.mLaunchRate = mLaunchRate;
			if (!mName.empty()) d.mPlantName = mName.c_str();
			return d;
		}
		void Initialize(Plant* p, IExtraClass*) override
		{
			int aHealth = mHealth ? mHealth : (mBase == SEED_WALLNUT ? 4000 : 300);
			p->mPlantHealth = p->mPlantMaxHealth = aHealth;
		}
		ProjectileType GetFireProjectileType(Plant*, IExtraClass*) override { return mProjectile; }
	};

	// Only equipment explicitly configured by data packs belongs here.
	static std::map<const INewZombie*, HelmType> gPackHelms;

	HelmType GetZombieHelm(int type)
	{
		if (type < NUM_ZOMBIE_TYPES || gPackHelms.empty()) return HELMTYPE_NONE;
		const auto& zombies = gModManager->getINewZombies();
		size_t index = type - NUM_ZOMBIE_TYPES;
		if (index >= zombies.size()) return HELMTYPE_NONE;
		auto it = gPackHelms.find(zombies[index]);
		return it == gPackHelms.end() ? HELMTYPE_NONE : it->second;
	}

	class DataZombie : public INewZombie
	{
		std::string mId;
		std::string mName;
		ZombieType mBase = ZOMBIE_NORMAL;
		int mWeight = 0;
		int mLevel = 1;
		int mWave = 1;
		int mValue = -1;
		int mHealth = 0;
		int mHelmHealth = 0;
		bool mShow = true;
	public:
		explicit DataZombie(const std::string& theId) : mId(theId) {}
		const char* GetTypeId() override { return mId.c_str(); }
		bool IsShownInAlmanac() override { return mShow; }
		bool Read(const Entry& e)
		{
			const auto& v = e.mValue;
			if (e.mKey == "Name")
			{
				mName = v;
				return !v.empty() && v.size() <= 48;
			}
			if (e.mKey == "Base")
			{
				if (v == "pvz:ZOMBIE_NORMAL") mBase = ZOMBIE_NORMAL;
				else if (v == "pvz:ZOMBIE_TRAFFIC_CONE") mBase = ZOMBIE_TRAFFIC_CONE;
				else if (v == "pvz:ZOMBIE_PAIL") mBase = ZOMBIE_PAIL;
				else return false;
				return true;
			}
			if (e.mKey == "Health") return ModIni::ParseInt(v, mHealth) && mHealth > 0 && mHealth <= 1000000;
			if (e.mKey == "HelmHealth") return ModIni::ParseInt(v, mHelmHealth) && mHelmHealth > 0 && mHelmHealth <= 1000000;
			if (e.mKey == "Weight") return ModIni::ParseInt(v, mWeight) && mWeight >= 0 && mWeight <= 10000;
			if (e.mKey == "StartingLevel") return ModIni::ParseInt(v, mLevel) && mLevel >= 0 && mLevel <= 50;
			if (e.mKey == "FirstWave") return ModIni::ParseInt(v, mWave) && mWave >= 0 && mWave <= MAX_ZOMBIE_WAVES;
			if (e.mKey == "Value") return ModIni::ParseInt(v, mValue) && mValue >= 1 && mValue <= 10000;
			if (e.mKey == "ShowInAlmanac") return ModIni::ParseBool(v, mShow);
			return false;
		}
		bool Valid() const { return mBase != ZOMBIE_NORMAL || !mHelmHealth; }
		HelmType Helm() const
		{
			if (mBase == ZOMBIE_TRAFFIC_CONE) return HELMTYPE_TRAFFIC_CONE;
			if (mBase == ZOMBIE_PAIL) return HELMTYPE_PAIL;
			return HELMTYPE_NONE;
		}
		ZombieDefinition GetZombieDefinition() override
		{
			auto d = ::GetZombieDefinition(mBase);
			d.mZombieName = mName.empty() ? mId.c_str() : mName.c_str();
			d.mStartingLevel = mLevel;
			d.mFirstAllowedWave = mWave;
			d.mPickWeight = mWeight;
			if (mValue >= 0) d.mZombieValue = mValue;
			return d;
		}
		void Initialize(Zombie* z, IExtraClass*) override
		{
			if (mHealth) z->mBodyHealth = z->mBodyMaxHealth = mHealth;
			if (mHelmHealth) z->mHelmHealth = z->mHelmMaxHealth = mHelmHealth;
		}
	};

	void Objects::Register(IObjectRegistry* theRegistry) const
	{
		for (auto image : mImages)
			theRegistry->RegisterNewImageFromFilename(image->mPath.c_str(), image->mImage);
		for (auto p : mCards) theRegistry->RegisterNewSpecialSeedCard(p);
		for (auto p : mProjectiles) theRegistry->RegisterNewProjectile(p);
		for (auto p : mPlants) theRegistry->RegisterNewPlant(p);
		for (auto p : mZombies) theRegistry->RegisterNewZombie(p);
		for (auto p : mCoins) theRegistry->RegisterNewCoin(p);
		for (auto p : mLawnMowers) theRegistry->RegisterNewLawnMower(p);
		for (auto p : mGridItems) theRegistry->RegisterNewGridItem(p);
		for (auto p : mBackgrounds)
		{
			size_t bytes = p->Storage();
			if (bytes > MAX_PACK_MAP_BYTES - gPackMapBytes)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Map storage limit reached for background %s", p->GetTypeId());
				continue;
			}
			int type = theRegistry->RegisterNewBackground(p);
			p->ReleaseTiles();
			if (type < 0)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Rejected background %s", p->GetTypeId());
				continue;
			}
			gPackMapBytes += bytes;
			if (!p->mPath.empty()) theRegistry->RegisterNewImageFromFilename(p->mPath.c_str(), p->mImage);
		}
	}

	static std::deque<DataBackground> gBackgrounds;
	static std::deque<DataPlant> gPlants;
	static std::deque<DataProjectile> gProjectiles;
	static std::deque<DataZombie> gZombies;
	static std::deque<DataCoin> gCoins;
	static std::deque<DataLawnMower> gLawnMowers;
	static std::deque<DataGridItem> gGridItems;
	static std::deque<DataSpecialSeedCard> gCards;
	static std::map<ModInformation*, std::vector<std::string>> gBlockers;
	static std::map<ModInformation*, std::vector<Entry>> gFiles;

	template<typename T, typename I, typename Existing>
	static void ReadType(ModInformation& theMod, const std::string& theId, const std::vector<const Entry*>& theLines,
		std::deque<T>& theStorage, std::vector<I*>& theList, const std::vector<Existing*>& theExisting, int theStart)
	{
		if (!ModIni::ValidKey(theId.c_str()))
		{
			Invalid(theMod, *theLines.front());
			return;
		}
		// Match ModTypeManager::Init. Mower, coin and grid item IDs were added in v2.
		constexpr int aVersion = std::is_same_v<T, DataBackground> ? 1 :
			(std::is_same_v<T, DataCoin> || std::is_same_v<T, DataGridItem> ||
			std::is_same_v<T, DataLawnMower> || std::is_same_v<T, DataSpecialSeedCard> ? 2 : 3);
		for (size_t i = theStart; i < theExisting.size(); ++i)
		{
			auto p = theExisting[i];
			if (!p || p->GetVTableVersion() < aVersion) continue;
			auto anId = p->GetTypeId();
			if (anId && theId == anId)
			{
				Invalid(theMod, *theLines.front());
				return;
			}
		}
		auto& anObject = theStorage.emplace_back(theId);
		std::set<std::string> aSeen;
		for (auto e : theLines)
			if (!aSeen.insert(e->mKey).second || !anObject.Read(*e))
			{
				Invalid(theMod, *e);
				theStorage.pop_back();
				return;
			}
		if constexpr (!std::is_same_v<T, DataProjectile>)
			if (!anObject.Valid())
			{
				Invalid(theMod, *theLines.front());
				theStorage.pop_back();
				return;
			}
		theList.push_back(&anObject);
	}

	static bool ObjectSection(const Entry& e)
	{
		return e.mSection.find(':') == std::string::npos &&
			(e.mSection.starts_with("NewPlant.") || e.mSection.starts_with("NewZombie.") ||
			e.mSection.starts_with("NewProjectile.") || e.mSection.starts_with("NewBackground.") ||
			e.mSection.starts_with("NewLawnMower.") || e.mSection.starts_with("NewCoin.") ||
			e.mSection.starts_with("NewGridItem.") || e.mSection.starts_with("NewSpecialSeedCard."));
	}

	// Parse once while this Mod's contiguous ID range is being assigned.
	// Named links to other Mods are resolved only after all ranges are complete.
	Objects ReadObjects(ModInformation& theMod)
	{
		Objects aResult;
		if (!theMod.mUseData) return aResult;
		auto aPath = theMod.mDllDirectory + "\\data\\Fudimo.ini";
		std::vector<Entry> aLines;
		auto aStatus = ModIni::Read(aPath, aLines, 1024 * 1024);
		if (aStatus == ModIni::Result::Missing) return aResult;
		if (aStatus == ModIni::Result::Invalid || !FilterConditions(theMod, aLines, aPath.c_str()))
		{
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot read %s", aPath.c_str());
			return aResult;
		}
		std::vector<std::string> anOrder;
		std::map<std::string, std::vector<const Entry*>> aObjects;
		for (const auto& e : aLines)
		{
			// Resolve old IDs with the C++ aliases once all types have been registered.
			if (e.mSection.starts_with("Alias.") && e.mSection.find(':') == std::string::npos)
			{
				auto it = gKinds.find(e.mSection.substr(6));
				if (it == gKinds.end() || !ModTypeManager::RegisterAlias(&theMod, it->second, e.mKey.c_str(), e.mValue.c_str()))
					Invalid(theMod, e);
			}
			else if (ObjectSection(e))
			{
				if (!aObjects.count(e.mSection)) anOrder.push_back(e.mSection);
				aObjects[e.mSection].push_back(&e);
			}
		}
		for (const auto& aSection : anOrder)
		{
			auto aName = aSection.substr(aSection.find('.') + 1);
			const auto& aGroup = aObjects.at(aSection);
			if (aSection.starts_with("NewPlant."))
				ReadType(theMod, aName, aGroup, gPlants, aResult.mPlants, gModManager->getINewPlants(),
					theMod.mNewPlantStartType - SEED_ZOMBIE_IMP - 1);
			else if (aSection.starts_with("NewSpecialSeedCard."))
			{
				// During registration this is still the local offset before all plant IDs.
				auto n = gCards.size();
				ReadType(theMod, aName, aGroup, gCards, aResult.mCards, gModManager->getINewSpecialSeedCards(),
					theMod.mNewSpecialSeedCardStartType);
				if (gCards.size() > n && !gCards.back().mImage.mPath.empty())
					aResult.mImages.push_back(&gCards.back().mImage);
			}
			else if (aSection.starts_with("NewZombie."))
			{
				auto n = gZombies.size();
				ReadType(theMod, aName, aGroup, gZombies, aResult.mZombies, gModManager->getINewZombies(),
					theMod.mNewZombieStartType - NUM_ZOMBIE_TYPES);
				if (gZombies.size() > n && gZombies.back().Helm() != HELMTYPE_NONE)
					gPackHelms.emplace(&gZombies.back(), gZombies.back().Helm());
			}
			else if (aSection.starts_with("NewLawnMower."))
				ReadType(theMod, aName, aGroup, gLawnMowers, aResult.mLawnMowers, gModManager->getINewLawnMowers(),
					theMod.mNewLawnMowerStartType - NUM_MOWER_TYPES);
			else if (aSection.starts_with("NewCoin."))
				ReadType(theMod, aName, aGroup, gCoins, aResult.mCoins, gModManager->getINewCoins(),
					theMod.mNewCoinStartType - COIN_PRESENT_SURVIVAL_MODE - 1);
			else if (aSection.starts_with("NewGridItem."))
			{
				auto n = gGridItems.size();
				ReadType(theMod, aName, aGroup, gGridItems, aResult.mGridItems, gModManager->getINewGridItems(),
					theMod.mNewGridItemStartType - GRIDITEM_IZOMBIE_BRAIN - 1);
				if (gGridItems.size() > n && gGridItems.back().mBlocksPlanting)
					gBlockers[&theMod].push_back(theMod.mModId + ":" + aName);
			}
			else if (aSection.starts_with("NewBackground."))
				ReadType(theMod, aName, aGroup, gBackgrounds, aResult.mBackgrounds, gModManager->getINewBackgrounds(),
					theMod.mNewBackgroundStartType - NUM_BACKGROUND_TYPES);
			else
			{
				auto n = gProjectiles.size();
				ReadType(theMod, aName, aGroup, gProjectiles, aResult.mProjectiles, gModManager->getINewProjectiles(),
					theMod.mNewProjectileStartType - NUM_PROJECTILES);
				if (gProjectiles.size() > n && !gProjectiles.back().mImage.mPath.empty())
					aResult.mImages.push_back(&gProjectiles.back().mImage);
			}
		}
		gFiles[&theMod] = std::move(aLines);
		return aResult;
	}
}
