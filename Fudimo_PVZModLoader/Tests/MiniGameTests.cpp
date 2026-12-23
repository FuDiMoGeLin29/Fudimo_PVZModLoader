// Win32 offline test. Only the callbacks run. No game functions are called.
#include "ModManager/ExtraClassManager.cpp"
#include "ModManager/ExtraClassSyncFuncs.h"
#include "ModManager/ModLoaderLogger.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x)                                                                                                  \
	do                                                                                                            \
	{                                                                                                             \
		if (!(x))                                                                                                 \
		{                                                                                                         \
			printf("FAIL line %d: %s\n", __LINE__, #x);                                                           \
			exit(1);                                                                                              \
		}                                                                                                         \
	} while (0)
ModManager* gModManager;
bool gHasWarning = true;
ModLoaderLogger::ModLoaderLogger()
{
}
ModLoaderLogger::~ModLoaderLogger()
{
}
ModLoaderLogger& ModLoaderLogger::GetInstance()
{
	static ModLoaderLogger log;
	return log;
}
ModManager::ModManager() : mLogger(ModLoaderLogger::GetInstance()), mIExtraClass(nullptr)
{
}
ModManager::~ModManager()
{
}
std::vector<ModInformation>& ModManager::getMods()
{
	return mMods;
}
FudimoIExtraClass* ModManager::getIExtraClass()
{
	return mIExtraClass;
}
ModInformation* ModManager::getModInformation(const char* id)
{
	for (auto& v : mMods)
		if (v.mModId == id)
			return &v;
	return nullptr;
}
#include "ModInterface/ModInterfaceIncludes.h"
using namespace HookAsm;
static std::map<uintptr_t, HookCallBack> registered;
HookError HookAsm::HookBegin(LPVOID p, HookCallBack h, OriginalCodeLocation, size_t, LPCVOID)
{
	CHECK(!registered.count((uintptr_t)p));
	registered[(uintptr_t)p] = h;
	return ErrorOk;
}
int32_t HookAsm::Asm_Ret(int16_t)
{
	return 101;
}
std::vector<INewProjectile*>& ModManager::getINewProjectiles()
{
	return mNewProjectiles;
}
std::vector<IProjectileEvent*>& ModManager::getIProjectileEvents()
{
	return mProjectileEvents;
}
std::vector<IPlantEvent*>& ModManager::getIPlantEvents()
{
	return mPlantEvents;
}
INewPlant* ModManager::getNewPlant(int i)
{
	return (size_t)i < mNewPlants.size() ? mNewPlants[i] : nullptr;
}
#include "ModManager/NewZombieManager.cpp"
std::vector<INewZombie*>& ModManager::getINewZombies()
{
	return mNewZombies;
}
std::vector<INewReanimation*>& ModManager::getINewReanimations()
{
	return mNewReanimations;
}

ExtraClassManager& ModManager::getProjectileExtraClass()
{
	return mProjectileExtraClass;
}
ExtraClassManager& ModManager::getReanimationExtraClass()
{
	return mReanimationExtraClass;
}
ExtraClassManager& ModManager::getPlantExtraClass()
{
	return mPlantExtraClass;
}
ExtraClassManager& ModManager::getGridItemExtraClass()
{
	return mGridItemExtraClass;
}
ExtraClassManager& ModManager::getLawnMowerExtraClass()
{
	return mLawnMowerExtraClass;
}
ExtraClassManager& ModManager::getCoinExtraClass()
{
	return mCoinExtraClass;
}
ExtraClassManager& ModManager::getZombieExtraClass()
{
	return mZombieExtraClass;
}
int32_t HookAsm::Asm_Ret()
{
	return 100;
}
std::vector<INewPlant*>& ModManager::getINewPlants()
{
	return mNewPlants;
}
std::vector<INewSpecialSeedCard*>& ModManager::getINewSpecialSeedCards()
{
	return mNewSpecialSeedCards;
}
std::vector<INewGridItem*>& ModManager::getINewGridItems() { return mNewGridItems; }
std::vector<INewCoin*>& ModManager::getINewCoins() { return mNewCoins; }
std::vector<INewLawnMower*>& ModManager::getINewLawnMowers() { return mNewLawnMowers; }
#include "ModManager/BoardTypeSave.cpp"
#include "ModManager/ModResourceManager.cpp"
#include "ModManager/MiniGameManager.cpp"
#include "ModManager/ReanimationSave.h"
void Sexy::Graphics::PushState()
{
}
void Sexy::Graphics::PopState()
{
}
void Sexy::Graphics::DrawImage(Image*, int, int)
{
}
void SeedBank::UpdateWidth()
{
}
int cards = 0;
void SeedBank::AddSeed(SeedType t)
{
	mSeedPackets[cards++].mPacketType = t;
}
int SeedBank::GetNumSeedsOnConveyorBelt()
{
	return cards;
}
void SeedBank::UpdateConveyorBelt()
{
}
void SeedPacket::SetPacketType(SeedType t, SeedType)
{
	mPacketType = t;
}
static int losses = 0;
void Board::ZombiesWon(Zombie* theZombie)
{
	CHECK(!theZombie);
	losses++;
}
bool Board::HasConveyorBeltSeedBank()
{
	return false;
}

// PVZ 1051 stores SyncInt directly. SyncBytes prefixes the byte count.
static std::vector<uint8_t> bytes;
void SaveGameContext::SyncInt(int& value)
{
	if (mFailed) return;
	if (!mReading)
	{
		auto p = (uint8_t*)&value;
		bytes.insert(bytes.end(), p, p + 4);
		return;
	}
	size_t pos = mBuffer.mReadBitPos / 8;
	if (pos + 4 > bytes.size())
	{
		mFailed = true;
		return;
	}
	memcpy(&value, bytes.data() + pos, 4);
	mBuffer.mReadBitPos += 32;
}
void SaveGameContext::SyncBytes(void* data, int count)
{
	int size = count;
	SyncInt(size);
	if (mFailed) return;
	if (!mReading)
	{
		bytes.insert(bytes.end(), (uint8_t*)data, (uint8_t*)data + count);
		return;
	}
	size_t pos = mBuffer.mReadBitPos / 8;
	if (size != count || pos + size > bytes.size())
	{
		mFailed = true;
		return;
	}
	memcpy(data, bytes.data() + pos, size);
	mBuffer.mReadBitPos += size * 8;
}
static SaveGameContext Reader()
{
	SaveGameContext save = {};
	save.mReading = true;
	save.mBuffer.mDataBitSize = (int)bytes.size() * 8;
	return save;
}

template<typename Interface>
struct NamedType : Interface
{
	std::string id;
	NamedType(const char* name = "") : id(name) {}
	const char* GetTypeId() override { return id.c_str(); }
	PlantDefinition GetPlantDef() { return {}; }
	ProjectileDefinition GetProjectileDef() { return {}; }
	Sexy::Image* GetProjectileImage(Projectile*, IExtraClass*) { return nullptr; }
	ZombieDefinition GetZombieDefinition() { return {}; }
	NewSpecialSeedCardDefinition GetCardDef() { return {}; }
};

template<typename T>
static T& MakeItem(DataArray<T>& array)
{
	array.mBlock = (typename DataArray<T>::DataArrayItem*)calloc(1, sizeof(*array.mBlock));
	array.mMaxSize = array.mMaxUsedCount = 1;
	array.mBlock->mID = DATA_ARRAY_KEY_FIRST << DATA_ARRAY_KEY_SHIFT;
	return array.mBlock->mItem;
}

static void TestBoardTypes(ModManager& mgr)
{
	auto b = (Board*)calloc(1, sizeof(Board));
	auto c = (Challenge*)calloc(1, sizeof(Challenge));
	auto bank = (SeedBank*)calloc(1, sizeof(SeedBank));
	auto cursor = (CursorObject*)calloc(1, sizeof(CursorObject));
	b->mSeedBank = bank;
	b->mChallenge = c;
	b->mCursorObject = cursor;
	auto& plant = MakeItem(b->mPlants);
	auto& zombie = MakeItem(b->mZombies);
	auto& projectile = MakeItem(b->mProjectiles);
	auto& mower = MakeItem(b->mLawnMowers);
	auto& coin = MakeItem(b->mCoins);
	auto& item = MakeItem(b->mGridItems);
	constexpr int seed = SEED_ZOMBIE_IMP + 1;
	constexpr int grid = GRIDITEM_IZOMBIE_BRAIN + 1;
	constexpr int drop = COIN_PRESENT_SURVIVAL_MODE + 1;
	NamedType<INewPlant> a("one"), other("two"), added("three");
	NamedType<INewSpecialSeedCard> card("one");
	NamedType<INewCoin> coin1("one"), coin2("two");
	NamedType<INewLawnMower> mower1("one"), mower2("two");
	NamedType<INewGridItem> grid1("one"), grid2("two");
	NamedType<INewProjectile> shot1("one"), shot2("two");
	NamedType<INewZombie> enemies[70];
	for (int i = 0; i < 70; i++)
	{
		enemies[i].id = std::to_string(i);
		mgr.getINewZombies().push_back(&enemies[i]);
	}
	gZombieTypeCount = NUM_ZOMBIE_TYPES + 70;
	mgr.getINewPlants() = { &a, &other };
	mgr.getINewSpecialSeedCards() = { &card };
	mgr.getINewProjectiles() = { &shot1, &shot2 };
	mgr.getINewCoins() = { &coin1, &coin2 };
	mgr.getINewLawnMowers() = { &mower1, &mower2 };
	mgr.getINewGridItems() = { &grid1, &grid2 };
	mgr.getMods().resize(1);
	auto& m = mgr.getMods().front();
	m.mModId = "test";
	m.mNewPlantStartType = seed;
	m.mNewSpecialSeedCardStartType = seed + 2;
	m.mNewZombieStartType = NUM_ZOMBIE_TYPES;
	m.mNewCoinStartType = drop;
	m.mNewGridItemStartType = grid;
	m.mNewLawnMowerStartType = NUM_MOWER_TYPES;
	m.mNewProjectileStartType = NUM_PROJECTILES;
	m.mNewPlantCount = m.mNewCoinCount = m.mNewProjectileCount = m.mNewGridItemCount = m.mNewLawnMowerCount = 2;
	m.mNewZombieCount = 70;
	m.mNewSpecialSeedCardCount = 1;
	plant.mSeedType = (SeedType)seed;
	plant.mImitaterType = (SeedType)(seed + 1);
	projectile.mProjectileType = (ProjectileType)NUM_PROJECTILES;
	mower.mMowerType = (LawnMowerType)NUM_MOWER_TYPES;
	coin.mType = (CoinType)drop;
	coin.mUsableSeedType = (SeedType)(seed + 2);
	coin.mPottedPlantSpec.mSeedType = (SeedType)seed;
	item.mGridItemType = (GridItemType)grid;
	item.mSeedType = (SeedType)seed;
	item.mZombieType = (ZombieType)102;
	zombie.mZombieType = (ZombieType)NUM_ZOMBIE_TYPES;
	b->mNumWaves = 1;
	b->mZombiesInWave[0][0] = zombie.mZombieType;
	b->mZombiesInWave[0][1] = ZOMBIE_INVALID;
	b->mZombieAllowed[NUM_ZOMBIE_TYPES] = true;
	NewZombieManager::GetExtraZombieAllowed(b)[1] = 1;
	bank->mNumPackets = 1;
	bank->mSeedPackets[0].mPacketType = (SeedType)(seed + 2);
	bank->mSeedPackets[0].mImitaterType = (SeedType)seed;
	bank->mSeedPackets[0].mSlotMachiningNextSeed = SEED_SUNFLOWER;
	cursor->mType = (SeedType)seed;
	cursor->mImitaterType = (SeedType)(seed + 1);
	c->mLastConveyorSeedType = (SeedType)(seed + 2);
	auto objects = [&](SaveGameContext& save) {
		SyncBoardObjectTypes(&save, b, b->mZombies, &Zombie::mZombieType, &ModInformation::mNewZombieStartType,
			&ModInformation::mNewZombieCount, NUM_ZOMBIE_TYPES);
		SyncBoardObjectTypes(&save, b, b->mPlants, &Plant::mSeedType, &ModInformation::mNewPlantStartType,
			&ModInformation::mNewPlantCount, seed);
		SyncBoardObjectTypes(&save, b, b->mProjectiles, &Projectile::mProjectileType, &ModInformation::mNewProjectileStartType,
			&ModInformation::mNewProjectileCount, NUM_PROJECTILES);
		SyncBoardObjectTypes(&save, b, b->mCoins, &Coin::mType, &ModInformation::mNewCoinStartType,
			&ModInformation::mNewCoinCount, drop);
		SyncBoardObjectTypes(&save, b, b->mLawnMowers, &LawnMower::mMowerType, &ModInformation::mNewLawnMowerStartType,
			&ModInformation::mNewLawnMowerCount, NUM_MOWER_TYPES);
		SyncBoardObjectTypes(&save, b, b->mGridItems, &GridItem::mGridItemType, &ModInformation::mNewGridItemStartType,
			&ModInformation::mNewGridItemCount, grid);
		BoardTypeSave::RestoreCards(&save, b);
	};
	bytes.clear();
	SaveGameContext save = {};
	CHECK(BoardTypeSave::SyncTypes(&save, b));
	objects(save);
	CHECK(!save.mFailed);
	PottedPlant original = {};
	original.mSeedType = (SeedType)seed;
	original.mX = 7;
	PottedPlant stored = *BoardTypeSave::PreparePottedPlant(&original);
	CHECK(original.mSeedType == seed && !original.mFutureAttribute[0]);
	CHECK(stored.mSeedType == SEED_MARIGOLD && stored.mFutureAttribute[0] && stored.mX == 7);
	original.mFutureAttribute[0] = 111;
	CHECK(BoardTypeSave::PreparePottedPlant(&original) == &original);
	a.id = "removed";
	BoardTypeSave::RestorePottedPlant(&stored);
	CHECK(stored.mSeedType == SEED_MARIGOLD && stored.mFutureAttribute[0]);
	a.id = "one";
	mgr.getINewPlants() = { &other, &added, &a };
	m.mNewPlantCount = 3;
	m.mNewSpecialSeedCardStartType++;
	ModMiniGameInfo level;
	level.mFirstSpecialSeed = seed + 2;
	level.mSeedTypes = { SEED_SUNFLOWER, seed, seed + 2 };
	level.mSettings.mLastConveyorSeedType = seed + 2;
	FinalizeMiniGameSeeds(level);
	FinalizeMiniGameSeeds(level);
	CHECK(level.mSeedTypes[0] == SEED_SUNFLOWER && level.mSeedTypes[1] == seed);
	CHECK(level.mSeedTypes[2] == seed + 3 && level.mSettings.mLastConveyorSeedType == seed + 3);
	BoardTypeSave::RestorePottedPlant(&stored);
	CHECK(stored.mSeedType == seed + 2 && !stored.mFutureAttribute[0] && stored.mX == 7);
	mgr.getINewProjectiles() = { &shot2, &shot1 };
	mgr.getINewLawnMowers() = { &mower2, &mower1 };
	mgr.getINewCoins() = { &coin2, &coin1 };
	mgr.getINewGridItems() = { &grid2, &grid1 };
	std::reverse(mgr.getINewZombies().begin(), mgr.getINewZombies().end());
	auto read = Reader();
	coin1.id = "missing";
	CHECK(!BoardTypeSave::SyncTypes(&read, b));
	coin1.id = "one";
	coin2.id = "one";
	read = Reader();
	CHECK(!BoardTypeSave::SyncTypes(&read, b));
	coin2.id = "two";
	read = Reader();
	CHECK(BoardTypeSave::SyncTypes(&read, b));
	objects(read);
	CHECK(!read.mFailed && read.mBuffer.mReadBitPos == read.mBuffer.mDataBitSize);
	CHECK(plant.mSeedType == seed + 2 && plant.mImitaterType == seed);
	CHECK(projectile.mProjectileType == NUM_PROJECTILES + 1 && mower.mMowerType == NUM_MOWER_TYPES + 1);
	CHECK(coin.mType == drop + 1 && coin.mUsableSeedType == seed + 3 && coin.mPottedPlantSpec.mSeedType == seed + 2);
	CHECK(item.mGridItemType == grid + 1 && item.mSeedType == seed + 2 && item.mZombieType == NUM_ZOMBIE_TYPES);
	CHECK(zombie.mZombieType == 102 && b->mZombiesInWave[0][0] == 102);
	CHECK(!b->mZombieAllowed[NUM_ZOMBIE_TYPES] && b->mZombieAllowed[NUM_ZOMBIE_TYPES + 1]);
	CHECK(NewZombieManager::GetExtraZombieAllowed(b)[2] && !NewZombieManager::GetExtraZombieAllowed(b)[1]);
	CHECK(bank->mSeedPackets[0].mPacketType == seed + 3 && bank->mSeedPackets[0].mImitaterType == seed + 2);
	CHECK(bank->mSeedPackets[0].mSlotMachiningNextSeed == SEED_SUNFLOWER);
	CHECK(cursor->mType == seed + 2 && cursor->mImitaterType == seed && c->mLastConveyorSeedType == seed + 3);
	bytes.clear();
	int oldHeader = 0x564C;
	save.SyncInt(oldHeader);
	read = Reader();
	CHECK(BoardTypeSave::SyncTypes(&read, b) && read.mBuffer.mReadBitPos == 0);
	CHECK(BoardTypeSave::Resolve(BoardTypeSave::Seeds, seed) == -1);
	mgr.getMods().clear();
	mgr.getINewZombies().clear();
	mgr.getINewPlants().clear();
	mgr.getINewProjectiles().clear();
	mgr.getINewSpecialSeedCards().clear();
	mgr.getINewLawnMowers().clear();
	mgr.getINewGridItems().clear();
	NewZombieManager::FreeExtraZombieAllowed(b);
	free(b->mZombies.mBlock);
	free(b->mPlants.mBlock);
	free(b->mProjectiles.mBlock);
	free(b->mLawnMowers.mBlock);
	free(b->mGridItems.mBlock);
	free(b->mCoins.mBlock);
	free(bank);
	free(cursor);
	free(c);
	free(b);
	bytes.clear();
	puts("PASS: seven types reordered, 100 boundary, waves, secondary references, missing and duplicate keys");
}

struct Animation : INewReanimation
{
	const char* id;
	Animation(const char* name) : id(name) {}
	const char* GetReanimationId() override { return id; }
	ReanimationParams GetReanimationParams() override { return {}; }
};

static void TestAnimations(ModManager& mgr)
{
	constexpr int first = NUM_REANIMS;
	Animation a("a"), b("b"), c(nullptr);
	auto& animations = mgr.getINewReanimations();
	animations = {&a, &b, &c};
	auto& mods = mgr.getMods();
	mods.resize(2);
	mods[0].mModId = "A";
	mods[0].mNewReanimationStartType = first;
	mods[0].mNewReanimationCount = 2;
	mods[1].mModId = "B";
	mods[1].mNewReanimationStartType = first + 2;
	mods[1].mNewReanimationCount = 1;
	ReanimationParams params[first + 3] = {};
	params[first + 2].mReanimFileName = "reanim/test.reanim";
	ReanimatorDefinition defs[first + 3] = {};
	defs[first].mTrackCount = 3;
	defs[first + 1].mTrackCount = 4;
	defs[first + 2].mTrackCount = 5;
	DataArray<Reanimation> array = {};
	array.mBlock = (DataArray<Reanimation>::DataArrayItem*)calloc(3, sizeof(*array.mBlock));
	array.mMaxSize = array.mMaxUsedCount = 3;
	for (int i = 0; i < 3; i++)
	{
		array.mBlock[i].mID = DATA_ARRAY_KEY_FIRST << DATA_ARRAY_KEY_SHIFT | i;
		array.mBlock[i].mItem.mReanimationType = (ReanimationType)(first + i);
		array.mBlock[i].mItem.mDefinition = defs + first + i;
	}
	std::vector<ObjectTypeRange> types;
	auto sync = [&](SaveGameContext& save) {
		return ReanimationSave::SyncTypes(&save, array, params, defs, [](int) {}, types);
	};
	auto syncObjects = [&](SaveGameContext& save) {
		SyncBoardObjectTypes(&save, nullptr, array, &Reanimation::mReanimationType,
			&ModInformation::mNewReanimationStartType, &ModInformation::mNewReanimationCount, first, &types);
	};
	SaveGameContext save = {};
	bytes.clear();
	CHECK(sync(save));
	size_t header = bytes.size();
	syncObjects(save);
	CHECK(!save.mFailed && header);
	animations = {&c, &b, &a};
	mods[0].mNewReanimationStartType = first + 1;
	mods[1].mNewReanimationStartType = first;
	params[first].mReanimFileName = "Reanim\\TEST.reanim";
	defs[first].mTrackCount = 5;
	defs[first + 2].mTrackCount = 3;
	auto read = Reader();
	CHECK(sync(read));
	syncObjects(read);
	CHECK(!read.mFailed && read.mBuffer.mReadBitPos == read.mBuffer.mDataBitSize);
	for (int i = 0; i < 3; i++)
	{
		CHECK(array.mBlock[i].mItem.mReanimationType == first + 2 - i);
		CHECK(GetNewObjectType(types, first + i) == first + 2 - i);
	}
	read = Reader();
	a.id = "missing";
	CHECK(!sync(read));
	a.id = "a";
	read = Reader();
	defs[first + 2].mTrackCount++;
	CHECK(!sync(read));
	defs[first + 2].mTrackCount--;
	// A legacy save has no stable identifiers. Keep the relative index and do not eat the next field.
	bytes.erase(bytes.begin(), bytes.begin() + header);
	read = Reader();
	CHECK(sync(read) && read.mBuffer.mReadBitPos == 0 && types.empty());
	syncObjects(read);
	CHECK(!read.mFailed && GetNewObjectType(types, first) == first + 1);
	CHECK(GetNewObjectType(types, first + 2) == first);
	bytes.clear();
	animations.clear();
	mods.clear();
	free(array.mBlock);
	array.mBlock = nullptr;
	puts("PASS: animation instance and definition IDs, Mod order, local order, missing ID, tracks, legacy");
}

struct Game : INewMiniGame, IMiniGameSave
{
	int freed = 0, restored = 0, loaded = 0, ticks = 0;
	bool tooLarge = false;
	IMiniGameSave* GetMiniGameSave() override { return this; }
	void SavingData(uint8_t*& data, int& size, Board*, IExtraClass*) override
	{
		size = sizeof(ticks);
		data = new uint8_t[size];
		memcpy(data, &ticks, size);
		if (tooLarge) size = MAX_SYNCED_OBJECT_SAVE_SIZE + 1;
	}
	void SavingDataFree(uint8_t* data) override
	{
		delete[] data;
		freed++;
	}
	void ReadingData(uint8_t* data, int size, Board* board, IExtraClass*) override
	{
		CHECK(size == sizeof(ticks) && MiniGameManager::GetCurrentMiniGame(board) >= NUM_GAME_MODES);
		memcpy(&ticks, data, size);
		restored++;
	}
	void OnLoaded(Board*) override
	{
		CHECK(restored && ticks == 2579);
		loaded++;
	}
	int waves = 0, started = 0, won = 0, updates = 0;
	MiniGameDefinition GetMiniGameDefinition() override
	{
		return {};
	}
	void GetLevelSettings(MiniGameSettings& s) override
	{
		s.mBoardRandSeed = 52;
		s.mSuperMowerMode = 1;
		s.mShowShovel = 0;
		s.mFirstWaveDelay = 55;
		s.mMusicTune = 1;
		s.mConveyorDelay = 2;
	}
	void PickZombieWave(Board*, int i, MiniGameWave& w) override
	{
		waves++;
		if (i == 1)
		{
			w.Clear();
			CHECK(w.Add((ZombieType)120, 50));
			CHECK(!w.Add(ZOMBIE_NORMAL));
		}
		if (i == 2)
		{
			w.Clear();
			CHECK(w.Add((ZombieType)999));
		}
	}
	void StartLevel(Board*) override
	{
		started++;
	}
	MiniGameResult Update(Board*) override
	{
		updates++;
		return updates == 1 ? MINIGAME_WIN : MINIGAME_LOSE;
	}
	void EndLevel(Board*, bool w) override
	{
		won += w;
	}
	bool CanPlantAt(Board*, int x, int, SeedType) override
	{
		return x < 3;
	}
};
int main()
{
	ModManager mgr;
	gModManager = &mgr;
	TestAnimations(mgr);
	TestBoardTypes(mgr);
	mgr.getINewZombies().resize(100);
	gZombieTypeCount = NUM_ZOMBIE_TYPES + 100;
	Game g;
	int pool[] = {120}, seeds[] = {SEED_PEASHOOTER, SEED_SUNFLOWER};
	MiniGameDefinition def;
	def.mName = "test";
	def.mWaveCount = 101;
	def.mZombieTypes = pool;
	def.mZombieTypeCount = 1;
	def.mConveyorBelt = 1;
	def.mStartingSun = 800;
	def.mSeedTypes = seeds;
	def.mSeedCount = 2;
	def.mFlags = MINIGAME_NO_SUN;
	auto add = [&]() { return ModResourceManager::RegisterMiniGame(def, nullptr, &g); };
	CHECK(add() == -1);
	def.mWaveCount = 100;
	pool[0] = -1;
	CHECK(add() == -1);
	pool[0] = 120;
	CHECK(add() == NUM_GAME_MODES);
	CHECK(add() == -1);
	pool[0] = 0;
	seeds[0] = 5;
	for (int i = 1; i < 151; i++)
	{
		std::string n = std::to_string(i);
		def.mName = n.c_str();
		CHECK(add() == NUM_GAME_MODES + i);
	}
	CHECK(ModResourceManager::GetMiniGames().size() == 151);
	auto& game = ModResourceManager::GetMiniGames().front();
	CHECK(game.mZombieTypes[0] == 120);
	auto b = (Board*)calloc(1, sizeof(Board));
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto c = (Challenge*)calloc(1, sizeof(Challenge));
	auto bank = (SeedBank*)calloc(1, sizeof(SeedBank));
	b->mApp = app;
	app->mBoard = b;
	app->mGameMode = (GameMode)game.mTemplateMode;
	app->mGameScene = SCENE_PLAYING;
	b->mChallenge = c;
	c->mBoard = b;
	b->mSeedBank = bank;
	CHECK(MiniGameManager::InitHooks());
	int frame[10] = {0, (int)b};
	Register r = {};
	auto fire = [&](int a) {
		r.esp = (int)frame;
		r.eip = 0;
		registered.at(a)(r);
	};
	CHECK(MiniGameManager::GetCurrentMiniGame(b) == -1);
	gPending = &game;
	fire(0x40af90);
	CHECK(!gPending && MiniGameManager::GetCurrentMiniGame(b) == NUM_GAME_MODES);
	r.edi = (int)b;
	fire(0x4094cb);
	CHECK(b->mNumWaves == 100 && b->mZombieAllowed[0] && gExtraZombieAllowed[b][20]);
	memset(b->mZombiesInWave, 255, sizeof(b->mZombiesInWave));
	b->mZombiesInWave[0][0] = ZOMBIE_NORMAL;
	fire(0x40abf4);
	CHECK(g.waves == 100 && !b->mZombieAllowed[0] && b->mZombiesInWave[0][0] == 120 &&
		  b->mZombiesInWave[1][49] == 120 && b->mZombiesInWave[2][0] == -1);
	r.ebp = (int)b;
	fire(0x40b9b0);
	CHECK(b->mSunMoney == 800 && b->mZombieCountDown == 55 && bank->mNumPackets == 10);
	b->mZombieCountDown = 200;
	fire(0x40be2e);
	CHECK(g.started == 1 && b->mZombieCountDown == 55 && b->mBoardRandSeed == 52 && b->mSuperMowerMode);
	frame[1] = (int)c;
	fire(0x422cd0);
	fire(0x422cd0);
	CHECK(cards == 1);
	fire(0x422cd0);
	CHECK(cards == 2 && bank->mSeedPackets[1].mPacketType == SEED_SUNFLOWER);
	// Save an in-progress game, then change registration order before resuming it.
	auto& mods = mgr.getMods();
	mods.resize(1);
	mods[0].mModId = "Seeds";
	mods[0].mNewPlantStartType = SEED_ZOMBIE_IMP + 1;
	mods[0].mNewPlantCount = 2;
	bank->mSeedPackets[0].mPacketType = (SeedType)(SEED_ZOMBIE_IMP + 2);
	g.ticks = 2579;
	gGame.mSeedIndex = 1;
	SaveGameContext save = {};
	g.tooLarge = true;
	MiniGameManager::SyncGame(&save, b);
	CHECK(save.mFailed && g.freed == 1);
	bytes.clear();
	g.tooLarge = false;
	save = {};
	gGame.mNativeBackground = BACKGROUND_3_POOL;
	b->mBackground = (BackgroundType)0x1001;
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && g.freed == 2 && !bytes.empty());
	frame[0] = 0;
	frame[1] = 7;
	frame[2] = game.mTemplateMode;
	fire(0x4568fd);
	CHECK(!strcmp((const char*)frame[0], "userdata\\fudimo_%d_%s.dat"));
	CHECK(frame[1] == 7 && (const char*)frame[2] == game.mSaveId);
	frame[0] = 0;
	r.edi = (int)app;
	fire(0x44f380);
	CHECK(!gGame.mInfo);
	g.ticks = 0;
	ModMiniGameInfo changed = game;
	changed.mGameMode += 8;
	changed.mBackground = 0x100C;
	changed.mName = "renamed";
	gPending = &changed;
	mods[0].mNewPlantStartType += 3;
	r.ebp = (int)app;
	fire(0x44f804);
	auto read = Reader();
	changed.mSaveVersion++;
	MiniGameManager::SyncGame(&read, b);
	CHECK(read.mFailed && !g.restored);
	changed.mSaveVersion--;
	changed.mLevelId += "wrong";
	read = Reader();
	MiniGameManager::SyncGame(&read, b);
	CHECK(read.mFailed && !g.restored);
	changed.mLevelId = game.mLevelId;
	auto last = bytes.back();
	bytes.pop_back();
	read = Reader();
	MiniGameManager::SyncGame(&read, b);
	CHECK(read.mFailed && !g.restored);
	fire(0x44f851);
	CHECK(gLoadFailed && !gLoad.mBoard && !g.restored);
	gLoadFailed = false;
	bytes.push_back(last);
	fire(0x44f804);
	read = Reader();
	MiniGameManager::SyncGame(&read, b);
	CHECK(!read.mFailed && !g.restored && read.mBuffer.mReadBitPos == read.mBuffer.mDataBitSize);
	r.ebp = (int)b;
	r.ebx = (int)&read;
	BoardTypeSave::RestoreCards(&read, b);
	fire(0x481c57);
	CHECK(!read.mFailed && bank->mSeedPackets[0].mPacketType == SEED_ZOMBIE_IMP + 5);
	CHECK(b->mBackground == BACKGROUND_3_POOL);
	r.ebp = (int)app;
	fire(0x44f817);
	CHECK(g.restored == 1 && g.loaded == 1 && g.started == 1 && g.ticks == 2579);
	CHECK(gGame.mStarted && gGame.mSeedIndex == 1 && !gPending && !gLoad.mBoard);
	CHECK((int)b->mBackground == changed.mBackground);
	CHECK(MiniGameManager::GetCurrentMiniGame(b) == changed.mGameMode);
	puts("PASS: gameplay data roundtrip, seed remap, no double start, truncated data, wrong ID/version");
	r.ecx = (int)c;
	r.ebx = 3;
	frame[1] = 0;
	fire(0x425550);
	CHECK(r.eip == 101);
	r.ebx = 2;
	fire(0x425550);
	CHECK(!r.eip);
	r.esi = (int)b;
	b->mPaused = true;
	fire(0x415b2f);
	CHECK(!g.updates);
	b->mPaused = false;
	fire(0x415b2f);
	CHECK(g.updates == 1 && b->mLevelComplete);
	r.esi = (int)app;
	fire(0x452510);
	CHECK(gGame.mWon && r.eip == 0x452620);
	r.edi = (int)app;
	fire(0x44f380);
	CHECK(g.won == 1 && !gPending && !gGame.mInfo);
	gPending = &game;
	frame[1] = (int)b;
	fire(0x40af90);
	frame[0] = 0x45151E;
	fire(0x44f380);
	CHECK(gPending == &game && !gGame.mInfo);
	fire(0x40af90);
	CHECK(gGame.mInfo == &game && !gGame.mWon);
	b->mLevelComplete = false;
	r.edi = (int)b;
	fire(0x40be2e);
	r.esi = (int)b;
	fire(0x415b2f);
	fire(0x415b2f);
	CHECK(losses == 1 && !b->mLevelComplete);
	r.edi = (int)app;
	frame[0] = 0;
	fire(0x44f380);
	CHECK(!gPending && !gGame.mInfo);
	fire(0x40af90);
	CHECK(MiniGameManager::GetCurrentMiniGame(b) == -1);
	r.edi = (int)b;
	b->mNumWaves = 6;
	fire(0x4094cb);
	CHECK(b->mNumWaves == 6);
	bytes.clear();
	save = {};
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && bytes.empty());
	ModMiniGameInfo basic = game;
	basic.mMiniGame = nullptr;
	basic.mSave = nullptr;
	basic.mSaveVersion = 0;
	gGame.mBoard = b;
	gGame.mInfo = &basic;
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && !bytes.empty());
	gGame = {};
	gPending = &basic;
	r.ebp = (int)app;
	fire(0x44f804);
	read = Reader();
	MiniGameManager::SyncGame(&read, b);
	CHECK(!read.mFailed && gLoad.mData.empty());
	fire(0x44f817);
	CHECK(gGame.mInfo == &basic && gGame.mStarted && g.restored == 1);
	fire(0x44f380);
	free(bank);
	free(c);
	free(b);
	free(app);
	puts("PASS: 151 games, ID 120, 100 waves x 50, conveyor, planting, pause/win/lose/exit/restart");
}
