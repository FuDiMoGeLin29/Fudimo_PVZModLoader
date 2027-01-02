#define MODLOADOR_EXPORTS
// Win32 offline test. Only the callbacks run. No game functions are called.
#include "ModManager/ExtraClassManager.cpp"
#include "PVZ/TodLib/TodList.cpp"
#include "ModManager/FudimoIExtraClass.cpp"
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
// On Windows a scanner may still have the last test file open, or its
// parent may still contain a pending deletion. Keep the original failure
// for missing files and for any lock that outlives this short grace period.
template<class Char>
static bool RemoveTestPath(BOOL(WINAPI* remove)(const Char*), const Char* path)
{
	for (int attempt = 0; ; ++attempt)
	{
		if (remove(path)) return true;
		const auto error = GetLastError();
		if (attempt == 20 || (error != ERROR_SHARING_VIOLATION &&
			error != ERROR_LOCK_VIOLATION && error != ERROR_DIR_NOT_EMPTY))
		{
			printf("Test cleanup failed (Win32 %lu)\n", error);
			return false;
		}
		Sleep(10);
	}
}

ModManager* gModManager;
void AttachmentDraw(AttachmentID, Sexy::Graphics*, bool) {}
void AttachmentDie(AttachmentID& id) { id = ATTACHMENTID_NULL; }
bool IsFullOfAttachments(AttachmentID&) { return false; }
void ZenGarden::PlantFulfillNeed(Plant*) {}
void ZenGarden::DoFeedingTool(int, int, GridItemState) {}
Sexy::Image* FilterEffectCreateImage(Sexy::Image* image, FilterEffect) { return image; }
static int cleanupPrompts = 0;
static bool acceptCleanup = false;
static int TestSavePrompt(HWND, const char*, const char*, UINT flags)
{
	CHECK((flags & MB_TYPEMASK) == MB_YESNO && (flags & MB_DEFMASK) == MB_DEFBUTTON2);
	++cleanupPrompts;
	return acceptCleanup ? IDYES : IDNO;
}
ModLoaderLogger::ModLoaderLogger()
{
}
void ModLoaderLogger::Log(LogLevel, const char*, ...) {}
ModLoaderLogger::~ModLoaderLogger()
{
}
ModLoaderLogger& ModLoaderLogger::GetInstance()
{
	static ModLoaderLogger log;
	return log;
}
ModLoaderLogger& ModManager::getLogger() { return mLogger; }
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
	static FudimoIExtraClass fallback;
	return mIExtraClass ? mIExtraClass : &fallback;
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
std::vector<INewBackground*>& ModManager::getINewBackgrounds() { return mNewBackgrounds; }
std::vector<INewGridItem*>& ModManager::getINewGridItems() { return mNewGridItems; }
std::vector<INewCoin*>& ModManager::getINewCoins() { return mNewCoins; }
std::vector<INewLawnMower*>& ModManager::getINewLawnMowers() { return mNewLawnMowers; }
#include "ModManager/NewCursorManager.cpp"
#include "ModManager/BoardTypeSave.cpp"
#include "ModManager/ModTypeManager.cpp"
#include "ModManager/BoardSave.cpp"
#include "ModManager/NewGameObjectManager.cpp"
#include "ModManager/NewStoreManager.cpp"
#include "ModManager/NewRenderManager.cpp"
void LawnApp::RemoveParticle(ParticleSystemID id)
{
	if (mEffectSystem && mEffectSystem->mParticleHolder)
		if (auto system = mEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(id))
			system->mDead = true;
}
bool CutScene::IsSurvivalRepick() { return false; }
#include "ModManager/NewSceneManager.cpp"
#include "ModManager/NewTypingCheckManager.cpp"
#include "ModManager/NewStringManager.cpp"
static std::vector<std::string> testLawnStrings;
bool LawnApp::HasSeedType(SeedType) { return true; }
bool TodStringListReadItems(const char* text) { testLawnStrings.emplace_back(text); return true; }
bool TodStringListExists(const std_string_PVZ& name) { return !strcmp(name.c_str(), "[OBJECTS:TRANSLATION]"); }
#include "ModManager/NewEmitterManager.cpp"
// Single-node fixture. Integration tests exercise 1051's multi-node evaluation.
float FloatTrackEvaluate(FloatParameterTrack& track, float, float t)
{
	CHECK(track.mCountNodes == 1);
	return track.mNodes->mLowValue + (track.mNodes->mHighValue - track.mNodes->mLowValue) * t;
}
#include "ModManager/NewChallengePageManager.cpp"
void LawnApp::KillGameSelector() { mGameSelector = nullptr; }
void LawnApp::ShowGameSelector() { mGameScene = SCENE_MENU; }
#include "ModManager/NewScreenManager.cpp"
#include "ModManager/NewPlantNeedManager.cpp"
#include "ModManager/NewPotManager.cpp"
#include "ModManager/NewVariationManager.cpp"
#include "ModManager/NewAttachmentManager.cpp"
#include "ModManager/NewMotionManager.cpp"
#include "ModManager/NewEquipmentManager.cpp"
#include "ModManager/NewMessageManager.cpp"
#include "ModManager/FieldTypeSave.cpp"
void MessageWidget::SetLabel(const std_string_PVZ&, MessageStyle style) { mMessageStyle = style; }
#include "ModManager/NewGardenManager.cpp"
bool Plant::IsAquatic(SeedType seed) { return seed == SEED_LILYPAD; }
MagnetItem* Plant::GetFreeMagnetItem()
{
	if (mSeedType != SEED_GOLD_MAGNET) return mMagnetItems;
	for (auto& item : mMagnetItems) if (item.mItemType == MAGNET_ITEM_NONE) return &item;
	return nullptr;
}
Plant* ZenGarden::PlacePottedPlant(int) { return nullptr; }
void LawnApp::CrazyDaveTalkMessage(const std_string_PVZ&) { mCrazyDaveState = CRAZY_DAVE_TALKING; }
void LawnApp::CrazyDaveEnter() { mCrazyDaveReanimID = (ReanimationID)100; mCrazyDaveState = CRAZY_DAVE_ENTERING; }
void LawnApp::CrazyDaveDie() { mCrazyDaveReanimID = {}; mCrazyDaveState = CRAZY_DAVE_OFF; }
void LawnApp::CrazyDaveLeave() { mCrazyDaveState = CRAZY_DAVE_LEAVING; }
void LawnApp::UpdateCrazyDave()
{
	if (mCrazyDaveState == CRAZY_DAVE_ENTERING) mCrazyDaveState = CRAZY_DAVE_IDLING;
	if (mCrazyDaveState == CRAZY_DAVE_LEAVING) CrazyDaveDie();
}
void LawnApp::DrawCrazyDave(Sexy::Graphics*) {}
TodParticleSystem* LawnApp::ParticleTryToGet(ParticleSystemID) { return nullptr; }
void Board::TutorialArrowRemove() { mTutorialParticleID = {}; }
TodParticleSystem* Board::TutorialArrowShow(int, int) { mTutorialParticleID = (ParticleSystemID)103; return nullptr; }
void Board::ClearAdviceImmediately() {}
bool Board::IsScaryPotterDaveTalking() { return false; }
Sexy::Rect Board::GetShovelButtonRect() { return {}; }
SexyString TodStringTranslateFix(const char* text) { return SexyString(text); }
void TodDrawStringWarppedFix(Sexy::Graphics*, const SexyString&, const Sexy::Rect&, Sexy::Font*, const Sexy::Color&, DrawStringJustification) {}
bool StoreScreen::IsPageShown(StorePages page) { return (unsigned)page < NUM_STORE_PAGES; }
#include "ModManager/ModResourceManager.cpp"
// Music playback is tested separately with the 1051 audio vtables.
static ModAudio::Catalog testAudio;
ModAudio::Catalog& FudimoIModResource::GetAudioCatalog() { return testAudio; }
static int resumeDefault;
void Music::StartGameMusic() { ++resumeDefault; }
static int requestedMusic;
bool FudimoIModResource::ValidTune(int tune) { return testAudio.ValidTune(tune); }
bool FudimoIModResource::StartGameMusic(Music* music, int tune)
{
	requestedMusic = tune;
	return music && tune > 0 && (tune < NUM_MUSIC_TUNES || testAudio.FindLoadedTune(tune));
}
#include "ModManager/ChallengeDefinitions.h"
#include "ModManager/GameCalls.h"
namespace TestGameCalls
{
	int returnPage = -1;
	void ShowChallengeScreen(LawnApp*, int page) { returnPage = page; }
	void ShowGameSelector(LawnApp*) { returnPage = -2; }
	void KillChallengeScreen(LawnApp* app) { app->mChallengeScreen = nullptr; }
	void PreNewGame(LawnApp* app, GameMode mode, bool load)
	{
		CHECK(!app->mChallengeScreen && load);
		app->mGameMode = mode;
	}
}
#define GameCalls TestGameCalls
#define MessageBoxA TestSavePrompt
#include "ModManager/HasWarning.cpp"
#undef MessageBoxA
#include "ModManager/SeedBankPages.cpp"
#include "ModManager/ExtendedState.cpp"
#include "ModManager/AlmanacDemoPlan.cpp"
#include "ModManager/AlmanacDemoPresets.cpp"
#include "ModManager/MiniGameManager.cpp"
std_string_PVZ Sexy::GetAppDataFolder() { return std_string_PVZ(""); }
#include "ModManager/NewCrazyDaveManager.cpp"
INewProjectile* ModManager::getNewProjectile(int i) { return (size_t)i < mNewProjectiles.size() ? mNewProjectiles[i] : nullptr; }
INewZombie* ModManager::getNewZombie(int i) { return (size_t)i < mNewZombies.size() ? mNewZombies[i] : nullptr; }
INewReanimation* ModManager::getNewReanimation(int i) { return (size_t)i < mNewReanimations.size() ? mNewReanimations[i] : nullptr; }
#include "ModManager/EventStages.cpp"
#undef GameCalls
#include "ModManager/ReanimationSave.h"
static std::vector<Sexy::GraphicsState> graphicsStack;
void Sexy::Graphics::PushState()
{
	graphicsStack.push_back(*this);
}
void Sexy::Graphics::PopState()
{
	CHECK(!graphicsStack.empty());
	static_cast<GraphicsState&>(*this) = graphicsStack.back();
	graphicsStack.pop_back();
}
static Sexy::Image* drawnBackground;
static int backgroundX, backgroundY, backgroundDrawCount;
void Sexy::Graphics::DrawImage(Image* image, int x, int y)
{
	++backgroundDrawCount;
	drawnBackground = image;
	backgroundX = x;
	backgroundY = y;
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
// The real constructor gets the active LawnApp from the 1051 executable.
GameObject::GameObject() :
	mApp(nullptr), mBoard(nullptr), mX(0), mY(0), mWidth(0), mHeight(0),
	mVisible(true), mRow(-1), mRenderOrder(RENDER_LAYER_TOP)
{
}

SeedPacket::SeedPacket()
	: mRefreshCounter(0), mRefreshTime(0), mIndex(-1), mOffsetX(0), mPacketType(SEED_NONE),
	mImitaterType(SEED_NONE), mSlotMachineCountDown(0), mSlotMachiningNextSeed(SEED_NONE),
	mSlotMachiningPosition(0), mActive(true), mRefreshing(false), mTimesUsed(0)
{
	mWidth = SEED_PACKET_WIDTH;
	mHeight = SEED_PACKET_HEIGHT;
}
void SeedPacket::SetPacketType(SeedType t, SeedType imitater)
{
	mPacketType = t;
	mImitaterType = imitater;
	mActive = true;
	mRefreshing = false;
	mRefreshCounter = mRefreshTime = 0;
}
void SeedPacket::Update() { if (mRefreshing) ++mRefreshCounter; }
static int bankFlashCount = 0;
void SeedPacket::FlashIfReady() { ++bankFlashCount; }
int Board::GetSeedPacketPositionX(int index) { return 79 + index * 51; }
// Emulate the 1051 calls between Challenge::SpawnLevelAward and Board::AddCoin.
// Model a profile one trophy short of the vanilla gold sunflower.
static int awardDrops, profileWrites, earlyCollections;
void Coin::Collect()
{
	CHECK(!mDead && !mIsBeingCollected);
	mIsBeingCollected = true;
	++earlyCollections;
}
static CoinType lastAward;
bool LawnApp::WriteCurrentUserConfig()
{
	CHECK(mPlayerInfo && mBoard->mLevelAwardSpawned);
	++profileWrites;
	return true;
}
void Challenge::SpawnLevelAward(int col, int row)
{
	CHECK(col == 4 && row == 2 && !mBoard->mLevelComplete && !mBoard->mLevelAwardSpawned);
	CHECK(mBoard->mBoardFadeOutCounter < 0 && !mBoard->mNextSurvivalStageCounter);
	auto app = mBoard->mApp;
	Register r = {};
	r.ecx = (int)app;
	r.eax = app->mGameMode;
	registered.at(0x454120)(r);
	CHECK(r.eip);
	int args[] = { 400, 320, r.eax ? COIN_AWARD_MONEY_BAG : COIN_AWARD_GOLD_SUNFLOWER, COIN_MOTION_COIN };
	r.ecx = (int)mBoard;
	r.esp = (int)args;
	mBoard->mLevelAwardSpawned = true;
	app->mBoardResult = BOARDRESULT_WON;
	registered.at(0x424BC8)(r);
	CHECK(args[0] == 400 && args[1] == 320 && args[3] == COIN_MOTION_COIN);
	lastAward = (CoinType)args[2];
	++awardDrops;
}
static int losses = 0;
void Board::ZombiesWon(Zombie* theZombie)
{
	CHECK(!theZombie);
	losses++;
}
static float mapRoll = 0;
static GridItem* mapRake = nullptr;
static Plant* mapSleepingPlant = nullptr;
void Board::GetPlantsOnLawn(int x, int y, PlantsOnLawn* plants)
{
	if (mapSleepingPlant && mapSleepingPlant->mPlantCol == x && mapSleepingPlant->mRow == y)
		plants->mNormalPlant = mapSleepingPlant;
}
float Sexy::Rand(float range) { return range * mapRoll; }
GridItem* Board::GetRake() { return mapRake; }
bool Board::RowCanHaveZombieType(int row, ZombieType)
{
	return row >= 0;
}
static bool testConveyor = false;
bool Board::HasConveyorBeltSeedBank()
{
	return testConveyor;
}

// PVZ 1051 stores SyncInt directly. SyncBytes prefixes the byte count.
static std::vector<uint8_t> bytes;
// The game initializes these objects in 1051. Offline fixtures only need their data fields.
Sexy::Buffer::Buffer() : mData{}, mDataBitSize(0), mReadBitPos(0), mWriteBitPos(0) {}
Sexy::Buffer::~Buffer() = default;
const unsigned char* Sexy::Buffer::GetDataPtr() const { return bytes.data(); }
ReanimatorTransform::ReanimatorTransform() = default;
ReanimatorTrackInstance::ReanimatorTrackInstance() { memset(this, 0, sizeof(*this)); }
Reanimation::~Reanimation() = default;
Zombie::~Zombie() = default;
CutScene::CutScene() { memset(this, 0, sizeof(*this)); }
CutScene::~CutScene() = default;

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
	array.mSize = array.mFreeListHead = array.mMaxSize = array.mMaxUsedCount = 1;
	array.mBlock->mID = DATA_ARRAY_KEY_FIRST << DATA_ARRAY_KEY_SHIFT;
	return array.mBlock->mItem;
}

ModInformation* ModManager::getCurrentMod(LPVOID)
{
	return getModInformation("ExampleMod");
}
static bool testRegistering;
bool ModManager::IsInitializing()
{
	return testRegistering;
}
bool ModManager::IsMainThread()
{
	return true;
}

// KillBoard schedules deferred deletion. The next Board can be ready before
// the old destructor runs. Exercise the real allocation and release callbacks.
static void TestProjectileExtraClass(ModManager& mgr)
{
	const char* id = "ExampleMod";
	auto& extra = mgr.getProjectileExtraClass();
	mgr.getMods().emplace_back().mModId = id;
	extra.RegisterExtraClass(id, sizeof(float));
	ExtraClassManager::Init();

	auto createBoard = []() {
		auto board = (Board*)calloc(1, sizeof(Board));
		auto& pea = MakeItem(board->mProjectiles);
		pea.mBoard = board;
		pea.mProjectileType = PROJECTILE_PEA;
		Register reg = {};
		reg.ebp = (uintptr_t)board;
		registered.at(0x407D45)(reg);
		return board;
	};
	auto destroyBoard = [](Board* board) {
		free(board->mProjectiles.mBlock);
		board->mProjectiles.mBlock = nullptr;
		Register reg = {};
		reg.ebp = (uintptr_t)board;
		registered.at(0x4087FA)(reg);
		free(board);
	};
	FudimoIExtraClass api;
	auto getAngle = [&](Board* board) {
		auto* pea = &board->mProjectiles.mBlock->mItem;
		return (float*)api.getProjectileExtraClassPointer(pea);
	};

	auto oldBoard = createBoard();
	CHECK(getAngle(oldBoard) != nullptr);
	CHECK(!oldBoard->mProjectiles.CanAlloc());
	// A full pool can allocate again only if a real free-list slot exists.
	DataArray<int> slots;
	CHECK(!slots.CanAlloc());
	slots.mBlock = new DataArray<int>::DataArrayItem[1]();
	slots.mMaxSize = 1;
	CHECK(slots.CanAlloc());
	int* first = slots.DataArrayAlloc();
	CHECK(!slots.CanAlloc());
	slots.DataArrayFree(first);
	CHECK(slots.CanAlloc() && slots.DataArrayAlloc() == first);
	CHECK(!slots.CanAlloc());
	*getAngle(oldBoard) = 2.0f;
	auto board = createBoard();
	CHECK(getAngle(board) != nullptr && *getAngle(board) == 0.0f);
	CHECK(getAngle(oldBoard) == nullptr);
	*getAngle(board) = 0.1f;
	auto* oldPea = &oldBoard->mProjectiles.mBlock->mItem;
	extra.Clear(oldBoard->mProjectiles, oldPea);
	float changed = 1.0f;
	api.setProjectileExtraClassData(oldPea, &changed, sizeof(changed), id);
	CHECK(api.getProjectileExtraClassPointer(oldPea, id) == nullptr);
	destroyBoard(oldBoard);
	CHECK(getAngle(board) != nullptr && *getAngle(board) == 0.1f);
	auto& item = *board->mProjectiles.mBlock;
	item.mID = 0;
	CHECK(getAngle(board) == nullptr);
	item.mID = 2 << DATA_ARRAY_KEY_SHIFT;
	extra.Clear(board->mProjectiles, &item.mItem);
	CHECK(getAngle(board) != nullptr && *getAngle(board) == 0.0f);
	destroyBoard(board);
	CHECK(extra.getPointer(0, id) == nullptr);
	extra.setSize(id, 0);
	mgr.getMods().pop_back();
	puts("PASS: pea extra data, deferred Board destruction, stale access, slot reuse and release");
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
	bank->mNumPackets = 12;
	CHECK(SeedBankPages::Prepare(b, bank->mNumPackets));
	auto extra = SeedBankPages::Packet(bank, 11);
	extra->mPacketType = (SeedType)(seed + 2);
	extra->mImitaterType = (SeedType)seed;
	extra->mSlotMachiningNextSeed = (SeedType)(seed + 1);
	bank->mSeedPackets[0].mPacketType = (SeedType)(seed + 2);
	bank->mSeedPackets[0].mImitaterType = (SeedType)seed;
	bank->mSeedPackets[0].mSlotMachiningNextSeed = SEED_SUNFLOWER;
	cursor->mType = (SeedType)seed;
	cursor->mImitaterType = (SeedType)(seed + 1);
	c->mLastConveyorSeedType = (SeedType)(seed + 2);
	auto objects = [&](SaveGameContext& save) {
		CHECK(SeedBankPages::Sync(&save, b));
		SyncBoardObjectTypes(&save, b, b->mZombies, &Zombie::mZombieType, &ModInformation::mNewZombieStartType,
			&ModInformation::mNewZombieCount, NUM_ZOMBIE_TYPES);
		SyncBoardObjectTypes(&save, nullptr, b->mPlants, &Plant::mSeedType, &ModInformation::mNewPlantStartType,
			&ModInformation::mNewPlantCount, seed);
		SyncBoardObjectTypes(&save, nullptr, b->mProjectiles, &Projectile::mProjectileType, &ModInformation::mNewProjectileStartType,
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
	HasWarning::Reset();
	acceptCleanup = false;
	CHECK(!BoardTypeSave::SyncTypes(&read, b) && HasWarning::Cancelled());
	HasWarning::Reset();
	acceptCleanup = true;
	read = Reader();
	CHECK(BoardTypeSave::SyncTypes(&read, b) && BoardTypeSave::IsMissing(BoardTypeSave::Coins, drop));
	HasWarning::Reset();
	acceptCleanup = false;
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
	extra = SeedBankPages::Packet(bank, 11);
	CHECK(extra && extra->mPacketType == seed + 3 && extra->mImitaterType == seed + 2 && extra->mSlotMachiningNextSeed == seed);
	CHECK(cursor->mType == seed + 2 && cursor->mImitaterType == seed && c->mLastConveyorSeedType == seed + 3);
	// Save a second time after reordering, then unload the entire owner.
	bytes.clear();
	b->mZombiesInWave[0][1] = ZOMBIE_NORMAL;
	b->mZombiesInWave[0][2] = ZOMBIE_INVALID;
	CHECK(BoardTypeSave::SyncTypes(&save, b));
	objects(save);
	CHECK(!save.mFailed);
	auto originalBytes = bytes;
	mgr.getMods().clear();
	HasWarning::Reset();
	cleanupPrompts = 0;
	acceptCleanup = false;
	read = Reader();
	CHECK(!BoardTypeSave::SyncTypes(&read, b) && HasWarning::Cancelled());
	CHECK(cleanupPrompts == 1 && bytes == originalBytes && b->mPlants.mSize == 1);
	HasWarning::Reset();
	acceptCleanup = true;
	read = Reader();
	CHECK(BoardTypeSave::SyncTypes(&read, b));
	objects(read);
	CHECK(!read.mFailed && read.mBuffer.mReadBitPos == read.mBuffer.mDataBitSize);
	CHECK(cleanupPrompts == 2 && bytes == originalBytes);
	CHECK(!b->mPlants.mSize && !b->mProjectiles.mSize && !b->mZombies.mSize);
	CHECK(!b->mLawnMowers.mSize && !b->mCoins.mSize && !b->mGridItems.mSize);
	CHECK(b->mZombiesInWave[0][0] == ZOMBIE_NORMAL && b->mZombiesInWave[0][1] == ZOMBIE_INVALID);
	CHECK(bank->mSeedPackets[0].mPacketType == SEED_NONE && cursor->mType == SEED_NONE);
	extra = SeedBankPages::Packet(bank, 11);
	CHECK(extra && extra->mPacketType == SEED_NONE && extra->mImitaterType == SEED_NONE && extra->mSlotMachiningNextSeed == SEED_NONE);
	SeedBankPages::Clear(b);
	bank->mNumPackets = 1;
	HasWarning::Reset();
	puts("PASS: missing Mod cancel/accept, six object pools, cards, cursor and wave compaction");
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

#include "ModManager/NewImageSaveHook.cpp"
Sexy::Color::Color() : mRed(0), mGreen(0), mBlue(0), mAlpha(0) {}
static ChallengeDefinition testChallengeTable[NUM_CHALLENGE_MODES] = {};
static ChallengeDefinition* testDefs = testChallengeTable;
ChallengeDefinition* const& gChallengeDefs = testDefs;
std::vector<NewImage>& ModManager::getNewImages()
{
	return mNewImages;
}

struct AnimationReader : IObjectSave<Reanimation>
{
	int calls = 0;
	ReanimatorDefinition* expected = nullptr;
	void SavingData(uint8_t*& data, int& size, Reanimation*, IExtraClass*) override
	{
		size = 1;
		data = new uint8_t[1]{ 42 };
	}
	void SavingDataFree(uint8_t* data) override { delete[] data; }
	void ReadingData(uint8_t* data, int size, Reanimation* animation, IExtraClass*) override
	{
		CHECK(size == 1 && data[0] == 42 && animation->mDefinition == expected);
		CHECK(animation->mTrackInstances && animation->mFrameStart == 3);
		calls++;
	}
};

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
	ReanimatorTrackInstance trackInstances[5] = {};
	defs[first].mTrackCount = 3;
	defs[first + 1].mTrackCount = 4;
	defs[first + 2].mTrackCount = 5;
	DataArray<Reanimation> array = {};
	array.mBlock = (DataArray<Reanimation>::DataArrayItem*)calloc(3, sizeof(*array.mBlock));
	array.mSize = array.mFreeListHead = array.mMaxSize = array.mMaxUsedCount = 3;
	for (int i = 0; i < 3; i++)
	{
		array.mBlock[i].mID = DATA_ARRAY_KEY_FIRST << DATA_ARRAY_KEY_SHIFT | i;
		array.mBlock[i].mItem.mReanimationType = (ReanimationType)(first + i);
		array.mBlock[i].mItem.mDefinition = defs + first + i;
		array.mBlock[i].mItem.mTrackInstances = trackInstances;
	}
	std::vector<ObjectTypeRange> types;
	ReanimationSave::MissingTracks missing;
	auto sync = [&](SaveGameContext& save) {
		return ReanimationSave::SyncTypes(&save, array, params, defs, [](int) {}, types, &missing);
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
	HasWarning::Reset();
	acceptCleanup = false;
	CHECK(!sync(read) && HasWarning::Cancelled());
	HasWarning::Reset();
	acceptCleanup = true;
	read = Reader();
	CHECK(sync(read) && missing.at(first) == 3);
	a.id = "a";
	HasWarning::Reset();
	acceptCleanup = false;
	read = Reader();
	defs[first + 2].mTrackCount++;
	CHECK(!sync(read) && HasWarning::Cancelled());
	HasWarning::Reset();
	acceptCleanup = true;
	read = Reader();
	CHECK(sync(read) && missing.at(first) == 3);
	HasWarning::Reset();
	acceptCleanup = false;
	defs[first + 2].mTrackCount--;
	auto savedTypes = bytes;
	read = Reader();
	CHECK(sync(read));
	ReanimatorTrack tracks[5] = {};
	for (int i = first; i < first + 3; i++) defs[i].mTracks = tracks;
	auto& slot = array.mBlock[0];
	auto& instance = slot.mItem;
	instance.mFrameStart = 3;
	AnimationReader callback;
	callback.expected = defs + first + 1;
	std::map<std::string, std::vector<IObjectSave<Reanimation>*>> handlers = {{"A", { &callback }}};
	ReanimationSave::PendingReads pending;
	auto syncExtra = [&](SaveGameContext& ctx) {
		SyncObjectExtraClassData(&ctx, &array, mgr.getReanimationExtraClass(), handlers,
			ObjectSaveFormat::Original, &pending);
	};
	bytes.clear();
	syncExtra(save);
	int oldDef = first + 1; // Different from the animation's own type.
	save.SyncInt(oldDef);
	instance.mDefinition = (ReanimatorDefinition*)1;
	instance.mTrackInstances = (ReanimatorTrackInstance*)1;
	read = Reader();
	syncExtra(read);
	CHECK(!read.mFailed && !callback.calls && pending.size() == 3);
	ReanimationSave::ReadDefinition(&read, &instance, defs, first + 3, [](int) {}, types, missing, slot.mID);
	CHECK(!read.mFailed && instance.mDefinition == callback.expected && instance.mReanimationType == first + 2);
	CHECK(!instance.mTrackInstances && instance.mFrameStart == 3);
	instance.mTrackInstances = trackInstances;
	array.mBlock[1].mID += 1 << DATA_ARRAY_KEY_SHIFT;
	array.mBlock[2].mID += 1 << DATA_ARRAY_KEY_SHIFT;
	ReanimationSave::FinishRead(&read, array, pending);
	CHECK(callback.calls == 1 && pending.empty());
	bytes = savedTypes;
	// B was uninstalled. Its previously used type is now A's type.
	mods.resize(1);
	mods[0].mNewReanimationStartType = first;
	animations = { &b, &a };
	defs[first].mTrackCount = 4;
	defs[first + 1].mTrackCount = 3;
	acceptCleanup = false;
	cleanupPrompts = 0;
	HasWarning::Reset();
	read = Reader();
	CHECK(!sync(read) && HasWarning::Cancelled() && cleanupPrompts == 1);
	acceptCleanup = true;
	HasWarning::Reset();
	read = Reader();
	CHECK(sync(read) && missing.at(first + 2) == 5);
	for (int i = 0; i < 3; i++) array.mBlock[i].mItem.mReanimationType = (ReanimationType)(first + i);
	ReanimationSave::MarkRemoved(array, missing);
	syncObjects(read);
	CHECK(!read.mFailed && array.mBlock[0].mItem.mReanimationType == first + 1);
	bytes.clear();
	int removed = first + 2;
	save.SyncInt(removed);
	save.SyncBytes(trackInstances, sizeof(trackInstances));
	Sexy::Image* imgA = (Sexy::Image*)11;
	Sexy::Image* imgB = (Sexy::Image*)12;
	Sexy::Image* restored = nullptr;
	std::vector<NewImage> images = {{false, "B", "same", &imgB}, {false, "A", "same", &imgA}};
	auto writeImage = [&](int imageId) {
		CHECK(!SyncModImage(&save, restored, images));
		save.SyncInt(imageId);
	};
	for (int id : {626, 627, 3, 628, 626}) writeImage(id);
	int retained = first;
	save.SyncInt(retained);
	writeImage(628);
	writeImage(627);
	mgr.getNewImages() = {images[1]};
	read = Reader();
	auto& gone = array.mBlock[2];
	ReanimationSave::ReadDefinition(&read, &gone.mItem, defs, first + 2, [](int) {}, types, missing, gone.mID);
	CHECK(!read.mFailed && gone.mItem.mDead && !gone.mItem.mTrackInstances);
	ReanimationSave::ReadDefinition(&read, &instance, defs, first + 2, [](int) {}, types, missing, slot.mID);
	CHECK(!read.mFailed && instance.mDefinition == defs + first + 1);
	CHECK(SyncModImage(&read, restored, mgr.getNewImages()) && restored == imgA);
	CHECK(SyncModImage(&read, restored, mgr.getNewImages()) && !restored);
	CHECK(!read.mFailed && read.mBuffer.mReadBitPos == read.mBuffer.mDataBitSize && cleanupPrompts == 2);
	ReanimationSave::FinishRead(&read, array, pending);
	CHECK(array.mSize == 2 && !(gone.mID >> 16) && array.mFreeListHead == 2);
	CHECK(array.CanAlloc() && !HasWarning::Cancelled());
	// A malformed image table must not resolve an ID left over from a previous track.
	bytes.clear();
	int invalid = -1;
	save.SyncInt(invalid);
	read = Reader();
	CHECK(SyncModImage(&read, restored, mgr.getNewImages()) && read.mFailed && !restored);
	bytes.clear();
	save.SyncInt(removed);
	int trackSize = sizeof(trackInstances);
	save.SyncInt(trackSize);
	bytes.resize(11);
	read = Reader();
	ReanimationSave::ReadDefinition(&read, &instance, defs, first + 2, [](int) {}, types, missing, slot.mID);
	CHECK(read.mFailed && !instance.mTrackInstances);
	mgr.getNewImages().clear();
	HasWarning::Reset();
	puts("PASS: actual definition rebind, deferred callbacks, unloaded animations, track and image alignment");
	bytes = savedTypes;
	animations = { &c, &b, &a };
	mods.resize(2);
	mods[0].mNewReanimationStartType = first + 1;
	mods[1].mModId = "B";
	mods[1].mNewReanimationStartType = first;
	mods[1].mNewReanimationCount = 1;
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

struct DefinitionGame : INewMiniGame
{
	MiniGameDefinition definition;
	MiniGameDefinition GetMiniGameDefinition() override { return definition; }
};

static void TestMiniGameCovers()
{
	struct CoverGame : DefinitionGame
	{
		const char* id = nullptr;
		Sexy::Image* image = nullptr;
		const char* GetLevelId() override { return id; }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			auto d = definition;
			d.mCoverImage = image;
			return d;
		}
	} game;

	CHECK(gMiniGames.empty());
	game.definition.mName = "Late image";
	game.definition.mIconIndex = 6;
	NewImage pending(true, "Test", "images/cover.jpg", &game.image);
	CHECK(ModResourceManager::RegisterNewMiniGame(&game, nullptr) == NUM_GAME_MODES);
	CHECK(!gMiniGames[0].GetCoverImage() && gMiniGames[0].mIconIndex == 6);

	// LoadImageHook fills the registered variable after the game has been registered.
	auto first = (Sexy::Image*)11;
	auto second = (Sexy::Image*)12;
	*pending.mReturnNewImage = first;
	game.definition.mIconIndex = 2;
	CHECK(gMiniGames[0].GetCoverImage() == first && gMiniGames[0].mIconIndex == 6);
	*pending.mReturnNewImage = second;
	CHECK(gMiniGames[0].GetCoverImage() == second);

	game.id = "another";
	CHECK(ModResourceManager::RegisterNewMiniGame(&game, nullptr) == NUM_GAME_MODES + 1);
	CHECK(!gMiniGames[0].GetCoverImage());
	game.image = nullptr;
	CHECK(gMiniGames[1].GetCoverImage() == second);

	game.id = "stable";
	CHECK(ModResourceManager::RegisterNewMiniGame(&game, nullptr) == NUM_GAME_MODES + 2);
	game.definition.mName = "Updated title";
	game.image = first;
	CHECK(gMiniGames[2].GetCoverImage() == first && gMiniGames[2].mName == "Late image");
	gMiniGames.clear();
	puts("PASS: delayed mini-game covers, fallback icon, shared definitions and stable level IDs");
}

struct Game : DefinitionGame, IMiniGameSave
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
	MiniGameResult result = MINIGAME_WIN;
	bool manualAward = false;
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
	MiniGameResult Update(Board* b) override
	{
		updates++;
		if (manualAward) b->mChallenge->SpawnLevelAward(4, 2);
		return result;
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
#include "CursorTests.inl"
#include "PVZArrayTests.inl"
#include "DataArrayTests.inl"
#include "MiniGameMapTests.inl"
#include "ObjectDefinitionTests.inl"
#include "HighGroundTests.inl"
#include "TerraceTests.inl"

struct TestBackground : NamedType<INewBackground>
{
	using NamedType::NamedType;
	BackgroundSettings settings;
	void GetBackgroundSettings(BackgroundSettings& s) override { s = settings; }
	Sexy::Image* image = nullptr;
	Sexy::Image* GetImage() override { return image; }
	int GetOffsetX() override { return -135; }
	int GetOffsetY() override { return 11; }
};

static void TestMapPriority(ModManager& mgr)
{
	struct Stream : TestBackground
	{
		PlantRowType rows[5] = { PLANTROW_NORMAL, PLANTROW_POOL, PLANTROW_NORMAL, PLANTROW_POOL, PLANTROW_NORMAL };
		int cols = 0, draws = 0, backdrops = 0, version = 5;
		int bottoms = 0, tops = 0;
		void DrawHouseDoorBottom(Board*, IMiniGameMap*, Sexy::Graphics*) override { ++bottoms; }
		void DrawHouseDoorTop(Board*, IMiniGameMap* map, Sexy::Graphics* g) override
		{
			++tops;
			CHECK(map && g->mScaleX == map->GetZoom());
			g->mTransY += 99;
		}
		int GetVTableVersion() override { return version; }
		bool DrawMapBackdrop(Board*, IMiniGameMap*, Sexy::Graphics*) override
		{
			++backdrops;
			return true;
		}
		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			static const int hill[11] = { 0, 10, 20, 10 };
			d.mColumns = cols;
			d.mPlantRows = rows;
			d.mElevation = hill;
			return true;
		}
		void DrawMap(Board*, IMiniGameMap* map, Sexy::Graphics*) override
		{
			CHECK(map->GetColumns() == 10 && map->GetRows() == 5);
			++draws;
		}
	} stream;
	struct Level : DefinitionGame
	{
		int cols = 0, draws = 0, ready = 0, backdrops = 0, version = 6;
		int bottoms = 0, tops = 0;
		float x = 0, y = 0;
		bool DrawHouseDoorBottom(Board*, IMiniGameMap* map, Sexy::Graphics* g) override
		{
			++bottoms;
			CHECK(map && g->mScaleX == map->GetZoom() && g->mScaleY == g->mScaleX);
			x = g->mTransX;
			y = g->mTransY;
			g->mTransX += 42;
			return true;
		}
		bool DrawHouseDoorTop(Board*, IMiniGameMap*, Sexy::Graphics* g) override
		{
			++tops;
			CHECK(std::abs(x - g->mTransX) < 0.001f && std::abs(y - g->mTransY) < 0.001f);
			g->mScaleX = 9;
			return false;
		}
		bool replace = false;
		int GetVTableVersion() override { return version; }
		bool DrawMapBackdrop(Board*, IMiniGameMap*, Sexy::Graphics*) override
		{
			++backdrops;
			return replace;
		}
		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			d.mColumns = cols;
			d.mRows = 7;
			return cols != 0;
		}
		void OnMapReady(Board*, IMiniGameMap*, bool) override { ++ready; }
		void DrawMap(Board*, IMiniGameMap*, Sexy::Graphics*) override { ++draws; }
	} inherited, custom;

	ModInformation mod;
	mod.mModId = "StreamMod";
	mod.mNewBackgroundStartType = NUM_BACKGROUND_TYPES;
	stream.id = "stream";
	stream.settings.mTerrain = BACKGROUND_CUSTOM;
	stream.settings.mIsNight = true;
	CHECK(ModResourceManager::RegisterNewBackground(&stream, &mod) == -1);
	stream.cols = 10;
	int type = ModResourceManager::RegisterNewBackground(&stream, &mod);
	CHECK(type == NUM_BACKGROUND_TYPES && ModResourceManager::GetTerrain(type) == BACKGROUND_2_NIGHT);
	stream.rows[1] = PLANTROW_NORMAL; // The background already owns a copy.
	DefinitionGame plain;
	plain.definition.mName = "Static";
	plain.definition.mBackground = type;
	int fixed = ModResourceManager::RegisterNewMiniGame(&plain, &mod);
	CHECK(fixed == NUM_GAME_MODES && gMiniGames.back().mMapBackground == &stream);
	inherited.definition.mName = "Inherited";
	inherited.definition.mBackground = type;
	int fallback = ModResourceManager::RegisterNewMiniGame(&inherited, &mod);
	CHECK(fallback == fixed + 1 && gMiniGames.back().mMapBackground == &stream);
	CHECK(!gMiniGames.back().mSettings.mFog && !gMiniGames.back().mSettings.mGraveStones);
	custom.definition.mName = "Override";
	custom.definition.mBackground = type;
	custom.cols = -1;
	CHECK(ModResourceManager::RegisterNewMiniGame(&custom, &mod) == -1);
	custom.cols = 12;
	int overrideMode = ModResourceManager::RegisterNewMiniGame(&custom, &mod);
	CHECK(overrideMode == fixed + 2 && !gMiniGames.back().mMapBackground);
	struct Legacy : Level
	{
		int GetVTableVersion() override { return 2; }
		bool GetMapDefinition(LawnMapDefinition&) override { CHECK(false); return false; }
		bool MapMouseDown(Board*, IMiniGameMap*, const MiniGameCell&, int) override { CHECK(false); return false; }
	} legacy;
	legacy.definition.mName = "Legacy";
	legacy.definition.mBackground = type;
	int legacyMode = ModResourceManager::RegisterNewMiniGame(&legacy, &mod);
	CHECK(legacyMode == fixed + 3 && !gMiniGames.back().mMapCallbacks);

	registered.clear();
	ModResourceManager::Init();
	CHECK(MiniGameManager::InitHooks());
	auto b = (Board*)calloc(1, sizeof(Board));
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto c = (Challenge*)calloc(1, sizeof(Challenge));
	auto canvas = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	b->mChallenge = c;
	c->mBoard = b;
	b->mApp = app;
	app->mBoard = b;
	Register reg = {};
	int frame[20] = {};
	auto fire = [&](int site) {
		reg.esp = (int)frame;
		reg.eip = 0;
		registered.at(site)(reg);
	};
	auto start = [&](int mode) {
		app->mGameMode = (GameMode)mode;
		frame[1] = (int)b;
		fire(0x40AF90);
		reg.esi = (int)b;
		fire(0x40A635);
		reg.ebp = (int)b;
		fire(0x40B00D);
		reg.edi = (int)b;
		fire(0x40BE2E);
		CHECK(b->mBackground == type);
		int renderFrame[] = { 0, 0, (int)b, (int)canvas };
		reg.ebp = (int)renderFrame;
		fire(0x4172CC);
		CHECK(graphicsStack.empty());
	};
	auto waterTerrain = [&]() {
		reg.eax = type;
		fire(0x41C0D0);
		return reg.eax;
	};
	auto& map = gGame.mMap;
	start(fixed);
	CHECK(stream.draws == 1 && map.Row(1) == PLANTROW_POOL && b->mPlantRow[1] == PLANTROW_POOL);
	CHECK(map.GetRowY(0, 0) == 20 && map.HasPool() && waterTerrain() == BACKGROUND_4_FOG);
	reg.eax = type;
	fire(0x41653F);
	CHECK(reg.eax == BACKGROUND_2_NIGHT);
	frame[1] = VK_RIGHT;
	reg.ecx = (int)b;
	fire(0x41B820);
	CHECK(map.GetCameraX() == 40);
	CHECK(map.SetTile(0, 0, { 1, GRIDSQUARE_DIRT, false }));
	reg.ecx = (int)c;
	reg.ebx = reg.edi = 0;
	frame[1] = SEED_PEASHOOTER;
	fire(0x425550);
	CHECK(reg.eip && reg.eax == PLANTING_NOT_HERE);

	bytes.clear();
	SaveGameContext save = {};
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && bytes.size() >= 24);
	CHECK(gMiniGames.front().mSaveVersion == 1 && !gMiniGames.front().mSave);
	// Old definition-only MG02 files used version 0 with no custom payload.
	int legacyVersion = 0;
	memcpy(bytes.data() + 2 * sizeof(int), &legacyVersion, sizeof(int));
	start(fixed);
	CHECK(map.GetCameraX() == 0 && map.Tile(0, 0).mCanPlant);
	reg.ebp = (int)app;
	fire(0x44F804);
	auto load = Reader();
	MiniGameManager::SyncGame(&load, b);
	CHECK(!load.mFailed && load.mBuffer.mReadBitPos == bytes.size() * 8);
	fire(0x44F817);
	CHECK(b->mBackground == type && map.GetCameraX() == 40 && !map.Tile(0, 0).mCanPlant);

	start(fallback);
	CHECK(stream.draws == 3 && inherited.ready == 1 && inherited.draws == 1);
	CHECK(map.GetCameraX() == 0 && map.Tile(0, 0).mCanPlant && map.Row(1) == PLANTROW_POOL);
	// Try the level first, then its inherited background. Older vtables lack this slot.
	CHECK(MiniGameManager::DrawMapBackdrop(b, canvas));
	CHECK(inherited.backdrops == 1 && stream.backdrops == 1);
	inherited.replace = true;
	CHECK(MiniGameManager::DrawMapBackdrop(b, canvas));
	CHECK(inherited.backdrops == 2 && stream.backdrops == 1);
	// Both layers must skip stock art on old vtables, without calling a missing slot.
	auto door = [&](int address, int resume) {
		reg.ecx = (int)b;
		reg.eax = (int)canvas;
		fire(address);
		CHECK(reg.eip == resume);
	};
	door(0x41653A, 0x41653F);
	door(0x4172D9, 0x4172DE);
	CHECK(!inherited.bottoms && !inherited.tops && !stream.bottoms && !stream.tops);
	inherited.version = 7;
	stream.version = 6;
	canvas->mScaleX = canvas->mScaleY = 1;
	canvas->mTransX = 220;
	canvas->mTransY = 7;
	for (float zoom : { 0.65f, 1.0f, 1.75f })
	{
		map.SetZoom(zoom, 350, 250);
		map.SetCamera(37, 51);
		int renderFrame[] = { 0, 0, (int)b, (int)canvas };
		RenderItem item{};
		reg.ebp = (int)renderFrame;
		reg.ebx = (int)&item.mGameObject;
		item.mRenderObjectType = RENDER_ITEM_BACKDROP;
		fire(0x416FA0);
		door(0x41653A, 0x41653F);
		CHECK(std::abs(inherited.x - (220 + map.ViewLeft() / zoom - map.GetCameraX())) < 0.001f);
		CHECK(std::abs(inherited.y - (7 + map.ViewTop() / zoom - map.GetCameraY())) < 0.001f);
		CHECK((gMapGraphics == canvas) == (zoom != 1));
		if (gMapGraphics) { gMapGraphics = nullptr; canvas->PopState(); }
		item.mRenderObjectType = RENDER_ITEM_DOOR_MASK;
		fire(0x416FA0);
		door(0x4172D9, 0x4172DE);
		fire(0x41732E);
		CHECK(!gMapGraphics && graphicsStack.empty());
		CHECK(canvas->mTransX == 220 && canvas->mTransY == 7 && canvas->mScaleX == 1);
	}
	CHECK(inherited.bottoms == 3 && inherited.tops == 3 && stream.bottoms == 0 && stream.tops == 3);
	puts("PASS: independent house door layers, level priority, legacy slots and matched zoom/pan");
	inherited.version = 5;
	stream.version = 4;
	CHECK(!MiniGameManager::DrawMapBackdrop(b, canvas));
	CHECK(inherited.backdrops == 2 && stream.backdrops == 1 && graphicsStack.empty());
	stream.version = 5;
	start(overrideMode);
	CHECK(!MiniGameManager::DrawMapBackdrop(b, canvas));
	CHECK(custom.backdrops == 1 && stream.backdrops == 1 && graphicsStack.empty());
	CHECK(stream.draws == 3 && custom.ready == 1 && custom.draws == 1);
	CHECK(map.GetColumns() == 12 && map.GetRows() == 7 && map.GetRowY(0, 0) == 0);
	CHECK(!map.HasPool() && waterTerrain() == BACKGROUND_2_NIGHT);
	CHECK(map.SetTile(0, 0, { 0, GRIDSQUARE_POOL, true }) && waterTerrain() == BACKGROUND_4_FOG);
	CHECK(map.SetTile(0, 0, {}) && waterTerrain() == BACKGROUND_2_NIGHT);
	start(legacyMode);
	CHECK(stream.draws == 4 && legacy.ready == 0 && legacy.draws == 0);
	frame[1] = (int)c;
	frame[2] = 100;
	frame[3] = 150;
	frame[4] = 1;
	fire(0x421F10);
	CHECK(!reg.eip);
	reg.edi = (int)app;
	fire(0x44F380);
	gMiniGames.clear();
	gRegistrationClosed = false;
	gBackgroundSettings.clear();
	mgr.getINewBackgrounds().clear();
	registered.clear();
	bytes.clear();
	free(canvas);
	free(c);
	free(app);
	free(b);
	puts("PASS: custom terrain, inherited and overridden maps, independent water, drawing, input and MG02");
}

static void TestBackgroundRules(ModManager& mgr)
{
	struct RulesGame : DefinitionGame
	{
		int music = MUSIC_TUNE_NONE;
		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			d.mRows = 8;
			d.mColumns = 12;
			return true;
		}
		void GetLevelSettings(MiniGameSettings& s) override
		{
			s.mMusicTune = music;
			s.mGraveStones = 0;
			s.mFog = 0;
			s.mSuperMowerMode = 0;
			s.mSunCountDown = 0;
		}
	} game;
	ModInformation mod;
	mod.mModId = "Rules";
	mod.mNewBackgroundStartType = NUM_BACKGROUND_TYPES;
	TestBackground invalid("invalid");
	invalid.settings.mTerrain = BACKGROUND_GREENHOUSE;
	CHECK(ModResourceManager::RegisterNewBackground(&invalid, &mod) == -1);
	invalid.settings = {};
	invalid.settings.mFlags = MINIGAME_MANUAL_SPAWN;
	CHECK(ModResourceManager::RegisterNewBackground(&invalid, &mod) == -1);
	invalid.settings = {};
	invalid.settings.mMusicTune = 0;
	CHECK(ModResourceManager::RegisterNewBackground(&invalid, &mod) == -1);
	invalid.settings.mMusicTune = NUM_MUSIC_TUNES;
	CHECK(ModResourceManager::RegisterNewBackground(&invalid, &mod) == -1);
	auto song = testAudio.AddMusic(&mod, "music/run.ogg", true, 0);
	CHECK(song && song->mTune == NUM_MUSIC_TUNES);
	TestBackground types[6];
	for (int i = 0; i < 6; ++i)
	{
		auto& type = types[i];
		type.id = "terrain" + std::to_string(i);
		type.settings.mTerrain = (BackgroundType)i;
		if (i == 0 || i == 1) type.settings.mMusicTune = song->mTune;
		game.music = i == 1 ? MUSIC_TUNE_CONVEYER : MUSIC_TUNE_NONE;
		if (i == BACKGROUND_4_FOG)
		{
			type.settings.mStartingSun = 150;
			type.settings.mMusicTune = 4;
			type.settings.mGraveStones = 1;
			type.settings.mFog = 1;
			type.settings.mSuperMowerMode = 1;
			type.settings.mSunCountDown = 80;
			type.settings.mFogBlownCountDown = 250;
			type.settings.mFlags = MINIGAME_NO_SUN;
		}
		int number = ModResourceManager::RegisterNewBackground(&type, &mod);
		CHECK(number == NUM_BACKGROUND_TYPES + i);
		type.settings = {}; // registration takes a snapshot
		auto& d = game.definition;
		d.mName = type.id.c_str();
		d.mBackground = number;
		d.mStartingSun = 0;
		CHECK(ModResourceManager::RegisterNewMiniGame(&game, &mod) == NUM_GAME_MODES + i);
		const auto& info = gMiniGames.back();
		if (i == 0) CHECK(info.mSettings.mMusicTune == song->mTune);
		if (i == 1) CHECK(info.mSettings.mMusicTune == MUSIC_TUNE_CONVEYER);
		bool pool = i == BACKGROUND_3_POOL || i == BACKGROUND_4_FOG;
		bool roof = i == BACKGROUND_5_ROOF || i == BACKGROUND_6_BOSS;
		CHECK(info.mMap.Row(2) == (pool ? PLANTROW_POOL : PLANTROW_NORMAL));
		CHECK(info.mMap.Ground(4, 3) == (pool ? GRIDSQUARE_POOL : GRIDSQUARE_GRASS));
		CHECK(info.mMap.GetRowY(0, 0) == (roof ? 100 : 0));
		CHECK(info.mMap.GetRowY(400, 1) == (pool || roof ? 85 : 100));
		CHECK(!info.mStartingSun && !info.mSettings.mFog && !info.mSettings.mGraveStones);
		CHECK(!info.mSettings.mSuperMowerMode && !info.mSettings.mSunCountDown);
	}
	struct Legacy : TestBackground { int GetVTableVersion() override { return 1; } } legacy;
	legacy.settings.mTerrain = BACKGROUND_5_ROOF;
	int old = ModResourceManager::RegisterNewBackground(&legacy, &mod);
	CHECK(old == NUM_BACKGROUND_TYPES + 6 && ModResourceManager::GetTerrain(old) == BACKGROUND_1_DAY);
	DefinitionGame plain;
	auto& d = plain.definition;
	d.mName = "static";
	d.mBackground = NUM_BACKGROUND_TYPES + BACKGROUND_4_FOG;
	d.mFlags = MINIGAME_NO_MOWERS;
	CHECK(ModResourceManager::RegisterNewMiniGame(&plain, &mod) == NUM_GAME_MODES + 6);
	const auto& info = gMiniGames.back();
	CHECK(info.mStartingSun == 150 && info.mSettings.mMusicTune == 4 && info.mSettings.mFog == 1);
	CHECK(info.mSettings.mGraveStones == 1 && info.mSettings.mSuperMowerMode == 1);
	CHECK(info.mSettings.mSunCountDown == 80 && info.mSettings.mFogBlownCountDown == 250);
	CHECK(info.mFlags == (MINIGAME_NO_SUN | MINIGAME_NO_MOWERS));
	registered.clear();
	ModResourceManager::Init();
	CHECK(MiniGameManager::InitHooks());
	auto b = (Board*)calloc(1, sizeof(Board));
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	app->mBoard = b;
	b->mApp = app;
	app->mMusic = (Music*)calloc(1, sizeof(Music));
	app->mMusic->mApp = app;
	int frame[] = { 0, (int)b };
	int fallback[] = { 0x4162DB, 0x4162E3, 0x4162EB, 0x4162F3, 0x4162FB, 0x416303 };
	for (int i = 0; i < 6; ++i)
	{
		Register reg = {};
		reg.esp = (int)frame;
		app->mGameMode = (GameMode)(NUM_GAME_MODES + i);
		registered.at(0x40AF90)(reg);
		if (i < 2)
		{
			Register music = {};
			music.eax = (int)app->mMusic;
			registered.at(0x45B770)(music);
			CHECK(requestedMusic == (i == 0 ? song->mTune : MUSIC_TUNE_CONVEYER));
			CHECK(music.eip == (i == 0 ? 0 : 100)); // Missing file leaves the native fallback intact.
			testAudio.FindFile(song->mFile)->mLoaded = true;
			registered.at(0x45B770)(music);
			CHECK(music.eip == 100);
			app->mGameMode = GAMEMODE_ADVENTURE;
			b->mBackground = (BackgroundType)NUM_BACKGROUND_TYPES;
			music.eip = 0;
			registered.at(0x45B770)(music);
			CHECK(music.eip == 100 && requestedMusic == song->mTune);
			b->mBackground = BACKGROUND_1_DAY;
			music.eip = 0;
			registered.at(0x45B770)(music);
			CHECK(music.eip == 0 && requestedMusic == MUSIC_TUNE_NONE);
			app->mGameMode = (GameMode)(NUM_GAME_MODES + i);
		}
		reg.esi = (int)b;
		registered.at(0x40A635)(reg);
		CHECK(b->mBackground == i && gGame.mNativeBackground == i);
		reg.ebp = (int)b;
		registered.at(0x40B00D)(reg);
		int actual = NUM_BACKGROUND_TYPES + i;
		CHECK(b->mBackground == actual);
		registered.at(0x40A175)(reg);
		CHECK(reg.eax == i && reg.eip == 0x40A17B);
		reg.eax = actual;
		registered.at(0x4162D2)(reg);
		CHECK(reg.eip == fallback[i]);
		for (int site : { 0x41C010, 0x41C0B0, 0x41C0D0, 0x41C6CA, 0x41653F, 0x45807D })
		{
			reg.eax = actual;
			registered.at(site)(reg);
			CHECK(reg.eax == i && b->mBackground == actual);
		}
		reg.eflags = 0x243;
		registered.at(0x40B93D)(reg);
		CHECK(reg.eflags == 0x203); // explicit mFog = 0 even on fog terrain
		reg.edi = (int)app;
		registered.at(0x44F380)(reg);
	}
	Register reg = {};
	reg.ebp = (int)b;
	app->mGameMode = (GameMode)info.mGameMode;
	b->mBackground = (BackgroundType)info.mBackground;
	registered.at(0x40B93D)(reg);
	CHECK(reg.eflags & 0x40);
	reg.esi = (int)b;
	reg.eflags = 0;
	registered.at(0x40A89E)(reg);
	CHECK(reg.eflags & 0x40);
	ApplySettings(b, info);
	CHECK(b->mSunMoney == 150 && b->mSunCountDown == 80 && b->mSuperMowerMode && b->mFogBlownCountDown == 250);
	free(b);
	free(app->mMusic);
	testAudio = {};
	free(app);
	gMiniGames.clear();
	gBackgroundSettings.clear();
	mgr.getINewBackgrounds().clear();
	registered.clear();
	gRegistrationClosed = false;
	puts("PASS: six terrain presets, map defaults, fallback, level overrides, fog, graves, flags and v1");
}

static void TestBackgroundTypes(ModManager& mgr)
{
	const int first = NUM_BACKGROUND_TYPES;
	auto& mods = mgr.getMods();
	mods.resize(2);
	mods[0].mModId = "A";
	mods[0].mNewBackgroundStartType = first;
	mods[1].mModId = "B";
	mods[1].mNewBackgroundStartType = first + 2;
	TestBackground meadow("meadow"), dusk("dusk"), other("meadow");
	dusk.settings.mTerrain = BACKGROUND_2_NIGHT;
	TestBackground tooLong;
	tooLong.id.assign(MAX_SYNCED_MOD_ID_SIZE, 'a');
	CHECK(ModResourceManager::RegisterNewBackground(&tooLong, &mods[0]) == -1);
	CHECK(ModResourceManager::RegisterNewBackground(nullptr, &mods[0]) == -1);
	CHECK(ModResourceManager::RegisterNewBackground(&meadow, &mods[0]) == first);
	CHECK(ModResourceManager::RegisterNewBackground(&other, &mods[0]) == -1);
	CHECK(ModResourceManager::RegisterNewBackground(&dusk, &mods[0]) == first + 1);
	CHECK(ModResourceManager::RegisterNewBackground(&other, &mods[1]) == first + 2);
	mods[0].mNewBackgroundCount = 2;
	mods[1].mNewBackgroundCount = 1;
	DefinitionGame plain;
	auto& level = plain.definition;
	level.mName = "Background";
	level.mBackground = first + 3;
	CHECK(ModResourceManager::RegisterNewMiniGame(&plain, &mods[0]) == -1);
	level.mBackground = first;
	CHECK(ModResourceManager::RegisterNewMiniGame(&plain, &mods[0]) == NUM_GAME_MODES);
	registered.clear();
	ModResourceManager::Init();
	CHECK(ModResourceManager::RegisterNewBackground(&other, &mods[1]) == -1);
	CHECK(MiniGameManager::InitHooks());
	auto b = (Board*)calloc(1, sizeof(Board));
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto canvas = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	app->mBoard = b;
	b->mApp = app;
	app->mGameMode = (GameMode)NUM_GAME_MODES;
	Register reg = {};
	int frame[] = { 0, (int)b };
	auto fire = [&](int site) {
		reg.esp = (int)frame;
		reg.eip = 0;
		registered.at(site)(reg);
	};
	fire(0x40AF90);
	reg.esi = (int)b;
	fire(0x40A635);
	CHECK(b->mBackground == BACKGROUND_1_DAY);
	reg.ebp = (int)b;
	fire(0x40B00D);
	CHECK(b->mBackground == first);
	fire(0x40A175);
	CHECK(reg.eip == 0x40A17B && reg.eax == BACKGROUND_1_DAY && b->mBackground == first);
	// A static custom background has no map and still defaults to no door.
	reg.ecx = (int)b;
	reg.eax = (int)canvas;
	fire(0x41653A);
	CHECK(reg.eip == 0x41653F);
	fire(0x4172D9);
	CHECK(reg.eip == 0x4172DE);
	for (int stock = BACKGROUND_1_DAY; stock <= BACKGROUND_6_BOSS; ++stock)
	{
		b->mBackground = (BackgroundType)stock;
		fire(0x41653A);
		CHECK(!reg.eip);
		fire(0x4172D9);
		CHECK(!reg.eip);
	}
	b->mBackground = (BackgroundType)first;
	CHECK(graphicsStack.empty());
	reg.ebp = (int)canvas;
	reg.eax = BACKGROUND_4_FOG;
	fire(0x4162D2);
	CHECK(!reg.eip);
	reg.eax = first;
	fire(0x4162D2);
	CHECK(reg.eip == 0x4162DB);
	meadow.image = (Sexy::Image*)1234;
	fire(0x4162D2);
	CHECK(reg.eip == 0x416527 && drawnBackground == meadow.image && backgroundX == -135 && backgroundY == 11);
	reg.eax = INT_MAX;
	fire(0x4162D2);
	CHECK(reg.eip == 0x4162DB);
	int temporary = ModResourceManager::RegisterNewBackground(meadow.image, -12, &mods[1]);
	CHECK(temporary == first + 3 && mgr.getINewBackgrounds().size() == 3);
	reg.eax = temporary;
	fire(0x4162D2);
	CHECK(reg.eip == 0x416527 && drawnBackground == meadow.image && backgroundX == -12 && !backgroundY);
	b->mBackground = (BackgroundType)temporary;
	SaveGameContext transient = {};
	bytes.clear();
	CHECK(BoardTypeSave::SyncTypes(&transient, b) && bytes.empty());
	gTemporaryBackgrounds.clear();
	// Switch away from the level default, then change both Mod order and local order.
	b->mBackground = (BackgroundType)(first + 1);
	bytes.clear();
	SaveGameContext save = {};
	CHECK(BoardTypeSave::SyncTypes(&save, b));
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && !bytes.empty());
	reg.edi = (int)app;
	fire(0x44F380);
	// Simulate registration in a new process, with B before A and one extra type.
	TestBackground extra("extra");
	gRegistrationClosed = false;
	mgr.getINewBackgrounds().clear();
	gBackgroundSettings.clear();
	mods[1].mNewBackgroundStartType = first;
	mods[1].mNewBackgroundCount = 2;
	mods[0].mNewBackgroundStartType = first + 2;
	CHECK(ModResourceManager::RegisterNewBackground(&other, &mods[1]) == first);
	CHECK(ModResourceManager::RegisterNewBackground(&extra, &mods[1]) == first + 1);
	CHECK(ModResourceManager::RegisterNewBackground(&dusk, &mods[0]) == first + 2);
	CHECK(ModResourceManager::RegisterNewBackground(&meadow, &mods[0]) == first + 3);
	gRegistrationClosed = true;
	gMiniGames.front().mBackground = first + 3;
	reg.ebp = (int)app;
	fire(0x44F804);
	auto load = Reader();
	CHECK(BoardTypeSave::SyncTypes(&load, b));
	MiniGameManager::SyncGame(&load, b);
	CHECK(!load.mFailed && load.mBuffer.mReadBitPos == load.mBuffer.mDataBitSize);
	BoardTypeSave::RestoreBackground(&load, b);
	CHECK(!load.mFailed && b->mBackground == first + 2);
	reg.ebp = (int)b;
	reg.ebx = (int)&load;
	fire(0x481C57);
	CHECK(b->mBackground == BACKGROUND_2_NIGHT);
	reg.ebp = (int)app;
	fire(0x44F817);
	CHECK(ModResourceManager::GetBackground(b->mBackground) == &dusk);
	CHECK(gGame.mNativeBackground == BACKGROUND_2_NIGHT);
	fire(0x44F380);
	mods.erase(mods.begin());
	mgr.getINewBackgrounds().resize(2);
	acceptCleanup = false;
	HasWarning::Reset();
	load = Reader();
	CHECK(!BoardTypeSave::SyncTypes(&load, b) && HasWarning::Cancelled());
	acceptCleanup = true;
	HasWarning::Reset();
	load = Reader();
	CHECK(BoardTypeSave::SyncTypes(&load, b));
	b->mBackground = (BackgroundType)(first + 1);
	BoardTypeSave::RestoreBackground(&load, b);
	CHECK(!load.mFailed && b->mBackground == BACKGROUND_1_DAY);
	HasWarning::Reset();
	acceptCleanup = false;
	gMiniGames.clear();
	gRegistrationClosed = false;
	gBackgroundSettings.clear();
	registered.clear();
	mods.clear();
	mgr.getINewBackgrounds().clear();
	bytes.clear();
	free(canvas);
	free(b);
	free(app);
	puts("PASS: BackgroundType allocation, delayed image, draw fallback, reordered TID2, level and missing Mod");
}

static void TestLoadFailureChoices()
{
	registered.clear();
	HasWarning::InitHook(); // Also installed with no mod minigames.
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto music = app->mMusic = (Music*)calloc(1, sizeof(Music));
	music->mApp = app;
	music->mMusicInterface = (Sexy::MusicInterface*)0x12340000;
	music->mCurMusicTune = MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME;
	music->mFadeOutDuration = 137;
	SaveGameContext save = {};
	Register r = {};
	r.ebx = (int)&save;
	r.ebp = (int)app;
	r.esi = r.edi = (int)app;
	auto fire = [&](int site) { r.eip = 0; registered.at(site)(r); };
	testChallengeTable[GAMEMODE_CHALLENGE_WAR_AND_PEAS - 1].mPage = CHALLENGE_PAGE_PUZZLE;
	for (auto mode : { GAMEMODE_ADVENTURE, GAMEMODE_CHALLENGE_WAR_AND_PEAS, (GameMode)(NUM_GAME_MODES + 120) })
		for (bool repairFirst : { false, true })
			for (bool yes : { false, true })
			{
				app->mGameMode = mode;
				TestGameCalls::returnPage = -1;
				acceptCleanup = yes;
				cleanupPrompts = 0;
				fire(0x44F7FD);
				if (repairFirst)
				{
					fire(0x4819D0);
					CHECK(HasWarning::ConfirmCleanup() == yes && HasWarning::ConfirmCleanup() == yes);
					save.mReading = save.mFailed = true;
					r.eax = (int)music;
					fire(0x481C50);
					CHECK(r.eax && r.eax != (int)music);
					memset((void*)r.eax, 0, sizeof(Music)); // failed SyncBytes in 1051
				}
				fire(0x44F851);
				CHECK(music->mApp == app && music->mMusicInterface == (Sexy::MusicInterface*)0x12340000);
				CHECK(music->mCurMusicTune == MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME && music->mFadeOutDuration == 137);
				fire(0x44F593);
				int page = mode == GAMEMODE_ADVENTURE ? -2 :
					mode == GAMEMODE_CHALLENGE_WAR_AND_PEAS ? CHALLENGE_PAGE_PUZZLE : CHALLENGE_PAGE_CHALLENGE;
				CHECK(cleanupPrompts == 1 && r.eip == (yes ? 0 : 0x44F5DE));
				CHECK(TestGameCalls::returnPage == (yes ? -1 : page) && app->mGameMode == mode);
				CHECK(!HasWarning::Cleaning() && !HasWarning::Cancelled());
				fire(0x44F593); // no file or explicit restart
				CHECK(!r.eip && cleanupPrompts == 1);
			}
	// Successful load after repeated failures. Ignore stale pointer values in the saved block.
	fire(0x4819D0);
	save.mReading = true;
	save.mFailed = false;
	r.eax = (int)music;
	fire(0x481C50);
	CHECK(r.eax && r.eax != (int)music);
	memset((void*)r.eax, 0, sizeof(Music));
	MusicTune restored = MUSIC_TUNE_FOG_RIGORMORMIST;
	memcpy((unsigned char*)r.eax + offsetof(Music, mCurMusicTune), &restored, sizeof(restored));
	CHECK(music->mCurMusicTune == MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
	fire(0x482073);
	CHECK(music->mApp == app && music->mMusicInterface == (Sexy::MusicInterface*)0x12340000);
	CHECK(music->mCurMusicTune == restored && !music->mFadeOutDuration);
	save.mReading = false;
	r.eax = (int)music;
	fire(0x481C50);
	CHECK(r.eax == (int)music);
	free(music);
	free(app);
	registered.clear();
	acceptCleanup = false;
	puts("PASS: failed load never clears live Music, commit playback only after success, native save layout");
	puts("PASS: restart or keep save, one prompt per attempt, adventure, challenge and custom level");
}


#include "ModExtensionsTests.inl"
#include "EventStageTests.inl"
#include "CrazyDaveDialogTests.inl"
#include "TypeQueryTests.inl"
#include "ExtendedStateTests.inl"
#include "SeedPacketTests.inl"
#include "SeedBankTests.inl"
#include "ExtensionObjectTests.inl"
#include "ShadowTests.inl"
#include "AlmanacDemoTests.inl"
#include "ProjectileEffectTests.inl"
#include "MusicSaveTests.inl"

Sexy::Image* Sexy::GetImageById(ResourceId id)
{
	if (id == IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL_ID) return ProjectileEffectTests::ball;
	CHECK(id == IMAGE_PLANTSHADOW2_ID);
	return (Sexy::Image*)1;
}

int main()
{
	AlmanacDemoTests::Run();
	ShadowTests::Run();
	ProjectileEffectTests::Run();
	TestSeedPackets();
	TestSeedBankPages();
	TestTypeQueries();
	StateTests::Run();
	ExtensionTest::Run();
	TestDynamicDataArray();
	TestDataArrayHandles();
	TestRestoredPools();
	TestRenderQueue();
	TestLoadFailureChoices();
	TestMusicSave();
	ModManager mgr;
	gModManager = &mgr;
	EventStageTests::Run(mgr);
	CrazyDaveDialogTests::Run();
	ExtensionObjectTests::Run();
	TestCursors();
	TestProjectileExtraClass(mgr);
	TestAnimations(mgr);
	TestObjectDefinitions(mgr);
	TestBoardTypes(mgr);
	TestModResourceFiles();
	TestHighGround(mgr);
	TestTerraces();
	TestMiniGameCovers();
	TestMapPriority(mgr);
	TestBackgroundRules(mgr);
	TestBackgroundTypes(mgr);
	TestBackground resumed("legacy");
	mgr.getINewBackgrounds().push_back(&resumed);
	mgr.getINewZombies().resize(100);
	gZombieTypeCount = NUM_ZOMBIE_TYPES + 100;
	ArrayTest::TestPicker();
	ArrayTest::TestBoard();
	ArrayTest::TestOtherFields();
	{
		auto aBoard = (Board*)calloc(1, sizeof(Board));
		auto aChallenge = (Challenge*)calloc(1, sizeof(Challenge));
		aChallenge->mBoard = aBoard;
		aBoard->mZombieAllowed[ZOMBIE_FLAG] = true;
		ZombieType aList[] = { ZOMBIE_INVALID, ZOMBIE_NORMAL, (ZombieType)99, (ZombieType)100,
			(ZombieType)132, (ZombieType)133, (ZombieType)0x7FFFFFFF };
		aChallenge->InitZombieWavesFromList(nullptr, 1);
		aChallenge->InitZombieWavesFromList(aList, _countof(aList));
		CHECK(aBoard->mZombieAllowed[ZOMBIE_NORMAL] && aBoard->mZombieAllowed[ZOMBIE_FLAG] && aBoard->mZombieAllowed[99]);
		const auto& anExtra = NewZombieManager::GetExtraZombieAllowed(aBoard);
		CHECK(anExtra.size() == 33 && anExtra[0] && !anExtra[1] && anExtra[32]);
		CHECK(std::count(anExtra.begin(), anExtra.end(), 1) == 2);
		NewZombieManager::FreeExtraZombieAllowed(aBoard);
		free(aChallenge);
		free(aBoard);
	}
	struct UnsupportedGame : DefinitionGame
	{
		int GetVTableVersion() override { return INewMiniGame::VTableVersion + 1; }
		MiniGameDefinition GetMiniGameDefinition() override { CHECK(false); return {}; }
	} unsupported;
	CHECK(ModResourceManager::RegisterNewMiniGame(nullptr, nullptr) == -1);
	CHECK(ModResourceManager::RegisterNewMiniGame(&unsupported, nullptr) == -1);
	Game g;
	int pool[] = {120}, seeds[] = {SEED_PEASHOOTER, SEED_SUNFLOWER};
	auto& def = g.definition;
	def.mName = "test";
	def.mWaveCount = 101;
	def.mZombieTypes = pool;
	def.mZombieTypeCount = 1;
	def.mConveyorBelt = 1;
	def.mStartingSun = 800;
	def.mSeedTypes = seeds;
	def.mSeedCount = 2;
	def.mFlags = MINIGAME_NO_SUN;
	auto add = [&]() { return ModResourceManager::RegisterNewMiniGame(&g, nullptr); };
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
	app->mGameMode = GAMEMODE_CHALLENGE_WAR_AND_PEAS;
	app->mGameScene = SCENE_PLAYING;
	b->mChallenge = c;
	c->mBoard = b;
	b->mSeedBank = bank;
	HasWarning::InitHook();
	CHECK(MiniGameManager::InitHooks());
	int frame[10] = {0, (int)b};
	Register r = {};
	auto fire = [&](int a) {
		r.esp = (int)frame;
		r.eip = 0;
		registered.at(a)(r);
	};
	CHECK(MiniGameManager::GetCurrentMiniGame(b) == -1);
	ChallengeDefinition vanilla[NUM_CHALLENGE_MODES] = {};
	vanilla[15].mChallengeName = "War and Peas";
	ChallengeDefinitions defs;
	defs.Build(vanilla, ModResourceManager::GetMiniGames());
	auto table = defs.GetDefinitions();
	CHECK(!strcmp(table[15].mChallengeName, "War and Peas"));
	CHECK(defs.GetModPageCount() == 8);
	CHECK(!ModResourceManager::GetMiniGame(NUM_GAME_MODES - 1));
	CHECK(!ModResourceManager::GetMiniGame(NUM_GAME_MODES + 151));
	for (int i = 0; i < 151; ++i)
	{
		auto mode = NUM_GAME_MODES + i;
		auto info = ModResourceManager::GetMiniGame(mode);
		CHECK(info && info->mGameMode == mode && table[mode - 1].mChallengeMode == mode);
		CHECK(info->mName == table[mode - 1].mChallengeName);
		CHECK(defs.GetEntryIndex(i / 20, i % 20) == i);
	}
	auto placements = ModResourceManager::GetMiniGames();
	placements[0].mPage = 9;
	placements[0].mRow = 3;
	placements[0].mCol = 4;
	placements[1].mPage = 9;
	placements[1].mRow = 3;
	placements[1].mCol = 4;
	ChallengeDefinitions positioned;
	positioned.Build(vanilla, placements);
	CHECK(positioned.GetModPageCount() == 10 && positioned.GetEntryIndex(9, 19) == 0);
	CHECK(positioned.GetEntryIndex(9, 0) == 1 && positioned.GetEntryIndex(0, 0) == 2);
	CHECK(positioned.GetEntryIndex(8, 20) == -1 && positioned.GetEntryIndex(9, -1) == -1);
	const auto& placed = positioned.GetDefinitions()[NUM_CHALLENGE_MODES];
	CHECK(placed.mPage == 13 && placed.mRow == 3 && placed.mCol == 4);

	// A rejected load must return to the actual tab, including collision fallback and custom tabs.
	auto cancelLoad = [&](ChallengeDefinitions& pages, int mode, int expected) {
		testDefs = pages.GetDefinitions();
		app->mGameMode = (GameMode)mode;
		acceptCleanup = false;
		cleanupPrompts = 0;
		r.esi = (int)app;
		fire(0x44F7FD);
		fire(0x44F851);
		fire(0x44F593);
		CHECK(r.eip == 0x44F5DE && cleanupPrompts == 1 && TestGameCalls::returnPage == expected);
		testDefs = testChallengeTable;
	};
	cancelLoad(positioned, NUM_GAME_MODES, 13);
	cancelLoad(positioned, NUM_GAME_MODES + 1, 13);
	cancelLoad(defs, NUM_GAME_MODES + 150, MAX_CHALLANGE_PAGES + 7);
	placements[0].mRegisteredPage = true;
	placements[0].mPage = MAX_CHALLANGE_PAGES + 1;
	ChallengeDefinitions custom;
	custom.Build(vanilla, placements, 2);
	cancelLoad(custom, NUM_GAME_MODES, MAX_CHALLANGE_PAGES + 1);
	cancelLoad(custom, INT_MAX, CHALLENGE_PAGE_CHALLENGE);
	puts("PASS: cancelled load returns to registered, positioned, overflow and automatic challenge tabs");

	auto launch = [&](int index) {
		app->mChallengeScreen = (ChallengeScreen*)1;
		MiniGameManager::StartGame(app, index);
		CHECK(app->mGameMode == NUM_GAME_MODES + index);
		fire(0x40af90);
		CHECK(MiniGameManager::GetCurrentMiniGame(b) == app->mGameMode);
	};
	launch(150);
	CHECK(!strcmp(table[app->mGameMode - 1].mChallengeName, "150"));
	r.esi = (int)b;
	b->mBackground = BACKGROUND_5_ROOF;
	fire(0x40a635);
	CHECK(b->mBackground == BACKGROUND_1_DAY);
	PlayerInfo* player = (PlayerInfo*)calloc(1, sizeof(PlayerInfo));
	app->mPlayerInfo = player;
	player->mChallengeRecords[99] = 123;
	auto recordRoot = ArrayTest::TestRecords(player);
	gRecords[GetRecordKey(app->mPlayerInfo, *gGame.mInfo)] = true;
	r.ecx = (int)app;
	r.eax = app->mGameMode;
	fire(0x454120);
	CHECK(r.eip && r.eax);
	r.eax = (int)app;
	fire(0x452310);
	CHECK(r.eip && !r.eax && player->mChallengeRecords[99] == 123);
	app->mPlayerInfo = nullptr;
	r.edi = (int)app;
	fire(0x44f380);
	app->mGameMode = GAMEMODE_CHALLENGE_WAR_AND_PEAS;
	fire(0x40af90);
	CHECK(MiniGameManager::GetCurrentMiniGame(b) == -1);
	r.eax = app->mGameMode;
	fire(0x454120);
	CHECK(!r.eip && r.eax == GAMEMODE_CHALLENGE_WAR_AND_PEAS);
	r.eax = (int)app;
	fire(0x452310);
	CHECK(!r.eip);
	r.ecx = (int)b;
	frame[2] = COIN_AWARD_GOLD_SUNFLOWER;
	fire(0x424BC8);
	fire(0x530156);
	CHECK(frame[2] == COIN_AWARD_GOLD_SUNFLOWER);
	puts("PASS: native GameMode 73..223, title table, high ID records, vanilla fallback");
	launch(0);
	CHECK(MiniGameManager::GetCurrentMiniGame(b) == NUM_GAME_MODES);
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
	CHECK(!save.mFailed && g.freed == 2 && bytes.size() >= 8);
	int legacyHeader[2];
	memcpy(legacyHeader, bytes.data(), sizeof(legacyHeader));
	CHECK(legacyHeader[0] == 0x3130474D && legacyHeader[1] == GAMEMODE_CHALLENGE_WAR_AND_PEAS);
	frame[0] = 0;
	frame[1] = 7;
	frame[2] = GAMEMODE_CHALLENGE_WAR_AND_PEAS;
	fire(0x4568fd);
	CHECK(frame[0] == 0 && frame[2] == GAMEMODE_CHALLENGE_WAR_AND_PEAS);
	frame[2] = game.mGameMode;
	fire(0x4568fd);
	CHECK(!strcmp((const char*)frame[0], "userdata\\fudimo_%d_%s.dat"));
	CHECK(frame[1] == 7 && (const char*)frame[2] == game.mSaveId);
	frame[0] = 0;
	r.edi = (int)app;
	fire(0x44f380);
	CHECK(!gGame.mInfo);
	g.ticks = 0;
	auto& changed = gMiniGames[8];
	changed = game;
	changed.mGameMode += 8;
	changed.mBackground = NUM_BACKGROUND_TYPES;
	changed.mName = "renamed";
	defs.Build(vanilla, ModResourceManager::GetMiniGames());
	CHECK(!strcmp(defs.GetDefinitions()[changed.mGameMode - 1].mChallengeName, "renamed"));
	app->mGameMode = (GameMode)changed.mGameMode;
	frame[1] = 7;
	frame[2] = changed.mGameMode;
	fire(0x4568fd);
	CHECK((const char*)frame[2] == game.mSaveId);
	frame[0] = 0;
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
	fire(0x44f380);
	CHECK(!gLoad.mBoard && !g.restored);
	acceptCleanup = false;
	cleanupPrompts = 0;
	r.esi = (int)app;
	testDefs = defs.GetDefinitions();
	fire(0x44f593);
	CHECK(r.eip == 0x44F5DE && TestGameCalls::returnPage == testDefs[changed.mGameMode - 1].mPage && cleanupPrompts == 1);
	testDefs = testChallengeTable;
	bytes.push_back(last);
	fire(0x44f804);
	read = Reader();
	CHECK(BoardTypeSave::SyncTypes(&read, b) && !read.mBuffer.mReadBitPos);
	MiniGameManager::SyncGame(&read, b);
	CHECK(!read.mFailed && !g.restored && read.mBuffer.mReadBitPos == read.mBuffer.mDataBitSize);
	r.ebp = (int)b;
	r.ebx = (int)&read;
	BoardTypeSave::RestoreBackground(&read, b);
	CHECK(b->mBackground == BACKGROUND_1_DAY);
	BoardTypeSave::RestoreCards(&read, b);
	fire(0x481c57);
	CHECK(!read.mFailed && bank->mSeedPackets[0].mPacketType == SEED_ZOMBIE_IMP + 5);
	CHECK(b->mBackground == BACKGROUND_3_POOL);
	r.ebp = (int)app;
	fire(0x44f817);
	CHECK(g.restored == 1 && g.loaded == 1 && g.started == 1 && g.ticks == 2579);
	CHECK(gGame.mStarted && gGame.mSeedIndex == 1 && !gLoad.mInfo && !gLoad.mBoard);
	CHECK((int)b->mBackground == changed.mBackground);
	CHECK(MiniGameManager::GetCurrentMiniGame(b) == changed.mGameMode);
	CHECK(app->mGameMode == changed.mGameMode);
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
	// A different player has never won this same level. Pickup must precede credit.
	app->mPlayerInfo = player;
	player->mId = 73;
	b->mBoardFadeOutCounter = -1;
	fire(0x415b2f);
	CHECK(g.updates == 1 && !b->mLevelComplete && b->mLevelAwardSpawned && r.eip == 0x415D2A);
	CHECK(awardDrops == 1 && lastAward == COIN_TROPHY && !gGame.mWon && !profileWrites);
	fire(0x415b2f);
	CHECK(g.updates == 1 && awardDrops == 1);
	r.eax = (int)b;
	fire(0x408da0);
	CHECK(r.eax && r.eip);
	frame[1] = (int)b;
	fire(0x408c30);
	CHECK(!r.eip);
	r.eax = (int)app;
	fire(0x452310);
	CHECK(!MiniGameManager::HasBeaten(app, 8) && !gGame.mWon && !profileWrites);
	b->mBoardFadeOutCounter = 0;
	b->mLevelComplete = true;
	r.esi = (int)app;
	fire(0x452510);
	CHECK(gGame.mWon && r.eip == 0x452620 && profileWrites == 1);
	gRecords.clear();
	CHECK(MiniGameManager::HasBeaten(app, 8) && MiniGameManager::HasBeaten(app, 0));
	r.edi = (int)app;
	fire(0x44f380);
	CHECK(g.won == 1 && !gGame.mInfo);

	// The callback can already have dropped the award. Do not issue another one.
	player->mId = 0;
	b->mLevelComplete = b->mLevelAwardSpawned = false;
	b->mBoardFadeOutCounter = -1;
	launch(0);
	r.edi = (int)b;
	fire(0x40be2e);
	g.manualAward = true;
	r.esi = (int)b;
	fire(0x415b2f);
	CHECK(g.updates == 2 && awardDrops == 2 && lastAward == COIN_AWARD_MONEY_BAG && !b->mLevelComplete);
	r.ecx = (int)b;
	frame[2] = COIN_AWARD_GOLD_SUNFLOWER;
	fire(0x530156);
	CHECK(frame[2] == COIN_TROPHY);
	frame[2] = COIN_AWARD_MONEY_BAG;
	fire(0x530156);
	CHECK(frame[2] == COIN_AWARD_MONEY_BAG);
	// Quitting during fade-out settles once and must not reset an existing score.
	b->mBoardFadeOutCounter = 540;
	auto prize = (Coin*)calloc(1, sizeof(Coin));
	prize->mBoard = b;
	prize->mCoinMotion = COIN_MOTION_FROM_PRESENT;
	r.edi = (int)prize;
	for (auto type : { COIN_GOLD, COIN_DIAMOND })
	{
		prize->mType = type;
		prize->mIsBeingCollected = false;
		fire(0x40C364);
		fire(0x40C364);
		CHECK(prize->mIsBeingCollected);
	}
	prize->mIsBeingCollected = false;
	prize->mType = COIN_SUN;
	fire(0x40C364);
	prize->mType = COIN_GOLD;
	prize->mDead = true;
	fire(0x40C364);
	prize->mDead = false;
	prize->mCoinMotion = COIN_MOTION_COIN;
	fire(0x40C364);
	CHECK(earlyCollections == 2 && !prize->mIsBeingCollected);
	free(prize);
	r.eax = (int)app;
	fire(0x452310);
	CHECK(!r.eax && gGame.mWon && BoardEvents::gWon && profileWrites == 2);
	r.eax = (int)app;
	fire(0x452310);
	fire(0x408c30);
	CHECK(r.eip && profileWrites == 2 && *MiniGameManager::GameRecord(player, 0, nullptr) == 4);
	r.edi = (int)app;
	fire(0x44f380);
	CHECK(g.won == 2 && player->mChallengeRecords[99] == 123);
	ArrayTest::CleanRecords(recordRoot);
	app->mPlayerInfo = nullptr;
	free(player);
	b->mLevelComplete = b->mLevelAwardSpawned = false;
	b->mBoardFadeOutCounter = -1;
	g.manualAward = false;
	g.result = MINIGAME_LOSE;
	puts("PASS: deferred trophy, replay bag, no double drop, score preservation, fade-out save and vanilla final trophy");
	app->mGameMode = (GameMode)game.mGameMode;
	frame[1] = (int)b;
	fire(0x40af90);
	frame[0] = 0x45151E;
	fire(0x44f380);
	CHECK(!gGame.mInfo && app->mGameMode == game.mGameMode);
	fire(0x40af90);
	CHECK(gGame.mInfo == &game && !gGame.mWon);
	b->mLevelComplete = false;
	r.edi = (int)b;
	fire(0x40be2e);
	r.esi = (int)b;
	fire(0x415b2f);
	fire(0x415b2f);
	CHECK(losses == 1 && !b->mLevelComplete && !b->mLevelAwardSpawned && awardDrops == 2 && profileWrites == 2);
	r.edi = (int)app;
	frame[0] = 0;
	fire(0x44f380);
	CHECK(!gGame.mInfo);
	app->mGameMode = GAMEMODE_CHALLENGE_WAR_AND_PEAS;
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
	auto& basic = gMiniGames[20];
	basic = game;
	basic.mGameMode += 20;
	app->mGameMode = (GameMode)basic.mGameMode;
	DefinitionGame plain;
	basic.mMiniGame = basic.mMapCallbacks = &plain;
	basic.mSave = nullptr;
	basic.mSaveVersion = plain.GetSaveVersion();
	gGame.mBoard = b;
	gGame.mInfo = &basic;
	MiniGameManager::SyncGame(&save, b);
	CHECK(!save.mFailed && !bytes.empty());
	gGame = {};
	r.ebp = (int)app;
	fire(0x44f804);
	read = Reader();
	MiniGameManager::SyncGame(&read, b);
	CHECK(!read.mFailed && gLoad.mData.empty());
	fire(0x44f817);
	CHECK(gGame.mInfo == &basic && gGame.mStarted && g.restored == 1);
	fire(0x44f380);
	TestMap(b, app);
	free(bank);
	free(c);
	free(b);
	free(app);
	puts("PASS: 151 games, ID 120, 100 waves x 50, conveyor, planting, pause/win/lose/exit/restart");
}
