#include <thread>
// 与 MiniGameTests 共用 1051 的寄存器、场地和存档替身。以下管理器均为实际实现。
#include "ModManager/ModIni.cpp"
#include "ModManager/ResourceUpdate.h"

ReanimAtlas::ReanimAtlas() : mImageArray{}, mImageCount(0), mMemoryImage(nullptr) {}
#include "ModManager/ModDependencies.cpp"
#include "ModManager/ModEventManager.cpp"
#include "ModManager/ModConfigManager.cpp"
#include "ModManager/ModDataManager.cpp"
#include "ModManager/ModLoot.h"
#include "ModManager/FudimoIModInformation.cpp"

std::vector<IZombieEvent*>& ModManager::getIZombieEvents() { return mZombieEvents; }
std::vector<IReanimationEvent*>& ModManager::getIReanimationEvents() { return mReanimationEvents; }
bool ModManager::Initialized() { return true; }
int Sexy::Rand(int range) { return range - 1; }

static Sexy::Image* testPeaImages[3];
Sexy::Image*& Sexy::IMAGE_PROJECTILEPEA = testPeaImages[0];
Sexy::Image*& Sexy::IMAGE_PROJECTILESNOWPEA = testPeaImages[1];
Sexy::Image*& Sexy::IMAGE_PROJECTILECACTUS = testPeaImages[2];
static PlantDefinition testPlants[SEED_ZOMBIE_IMP + 4];
static ProjectileDefinition testShots[NUM_PROJECTILES + 2];
static ZombieDefinition testZombies[NUM_ZOMBIE_TYPES + 2];
PlantDefinition* gPlantDefs = testPlants;
ProjectileDefinition* gProjectileDefinition = testShots;
ZombieDefinition& GetZombieDefinition(ZombieType type)
{
	CHECK((unsigned)type < std::size(testZombies));
	return testZombies[type];
}
static bool bankShown = false;
void Board::ShowCoinBank(int duration) { bankShown = duration > 0; }
void Board::AddSunMoney(int n) { mSunMoney += n; }
void PlayerInfo::AddCoins(int n) { mCoins += n; }
PlantingReason Board::CanPlantAt(int x, int y, SeedType seed)
{
	return ModEventManager::Consumed([&](IBoardEvent* e) { return !e->CanPlantAt(this, x, y, seed); }) ? PLANTING_NOT_HERE : PLANTING_OK;
}
GridItem::GridItem()
{
	mBoard = BoardEvents::gBoard;
	mApp = mBoard->mApp;
}
static std::vector<CoinType> drops;
Coin* Board::AddCoin(int x, int y, CoinType type, CoinMotion motion)
{
	CHECK((layoutSeed >= 0 ? x == 160 && y == 100 : x == 123 && y == 456) && motion == COIN_MOTION_COIN);
	drops.push_back(type);
	return (Coin*)mCoins.mBlock;
}

namespace ExtensionTest
{
	static void SaveFile(const std::string& path, const std::string& contents)
	{
		auto f = fopen(path.c_str(), "wb");
		CHECK(f && fwrite(contents.data(), 1, contents.size(), f) == contents.size());
		CHECK(!fclose(f));
	}

}

#include "PlayerSaveTests.inl"

namespace ExtensionTest
{
	static void EmptyWeight()
	{
		InitEmptyZombieChoice();
		for (auto site : { 0x40DABB, 0x40D84B })
		{
			HookAsm::Register r = {};
			r.eax = 100;
			registered.at(site)(r);
			CHECK(r.eax == 100 && !r.eip);
			for (int weight : { 0, -1, INT_MIN })
			{
				r.eip = 0;
				r.eax = weight;
				registered.at(site)(r);
				CHECK(r.eax == ZOMBIE_NORMAL && r.eip == (site == 0x40DABB ? 0x40DAE5 : 0x40D86D));
			}
		}
		uintptr_t offset;
		CHECK(ZombieDefinitionOffset(0x40D777, ORIGINAL_ZOMBIE_DEFS + 20, offset) && offset == 20);
		CHECK(!ZombieDefinitionOffset(0x40D777, 0, offset));
		CHECK(!ZombieDefinitionOffset(0x40D777, ORIGINAL_ZOMBIE_DEFS + 3, offset));
		CHECK(!ZombieDefinitionOffset(0x40D777, 0x69DE1C, offset));
		CHECK(!ZombieDefinitionOffset(0x45570C, ORIGINAL_ZOMBIE_DEFS, offset));
		CHECK(ZombieDefinitionOffset(0x4558FC, 0x69DE28, offset) && offset == sizeof(ZombieDefinition) * 33 + 12);
		registered.clear();
		puts("PASS: weighted spawn guards, positive weights preserved, table bounds and preload sentinels");
	}

	static void Dependencies()
	{
		std::vector<ModInformation> mods(4);
		mods[0].mModId = "A";
		mods[1].mModId = "B";
		mods[2].mModId = "C";
		mods[3].mModId = "D";
		mods[2].mModVersion = "1.10";
		mods[0].mDependModIds = { "C>=1.2", "?Missing", "B", "pvz:ModAPI>=1", "?pvz:ModAPI>=10" };
		std::vector<ModInformation*> order;
		std::string error;
		CHECK(ModDependencies::Resolve(mods, order, error));
		CHECK((order == std::vector<ModInformation*>{ &mods[2], &mods[1], &mods[0], &mods[3] }));
		CHECK(ModDependencies::Find(mods, "C@1.10.0") == &mods[2]);
		CHECK(ModDependencies::Find(mods, "pvz:ModAPI=9") && !ModDependencies::Find(mods, "pvz:ModAPI>=10"));
		mods[0].mDependModIds.push_back("pvz:ModAPI>=10");
		CHECK(!ModDependencies::Resolve(mods, order, error) && order.empty());
		mods[0].mDependModIds.pop_back();
		CHECK(!ModDependencies::Find(mods, "c") && !ModDependencies::Find(mods, "C>1.10"));
		mods[1].mDependModIds = { "A" };
		CHECK(!ModDependencies::Resolve(mods, order, error) && order.empty() && !error.empty());
		mods[1].mDependModIds = { "?A", "?D" };
		CHECK(ModDependencies::Resolve(mods, order, error));
		CHECK(order.back() == &mods[0] && order[2] == &mods[1]);
		mods[0].mDependModIds = { "C>=2" };
		CHECK(!ModDependencies::Resolve(mods, order, error));
		mods[3].mModId = "C>=2";
		CHECK(ModDependencies::Find(mods, "C>=2") == &mods[3]);
		CHECK(ModDependencies::Resolve(mods, order, error));
		mods[3].mModId = "C";
		CHECK(!ModDependencies::Resolve(mods, order, error));
		mods[3].mModId = "D";
	mods[0].mDependModIds = { "C[1.2,2)", "BEFORE:B", "AFTER:D", "!C[2,)", "!Missing" };
	mods[1].mDependModIds = { "AFTER:Missing", "BEFORE:C[2,3)" };
	CHECK(ModDependencies::Resolve(mods, order, error));
	CHECK(order[2] == &mods[0] && order[3] == &mods[1]);
	CHECK(ModDependencies::Find(mods, "C[1.10,1.10.0]") && ModDependencies::Find(mods, "C(,1.10]"));
	CHECK(!ModDependencies::Find(mods, "C(1.10,)") && !ModDependencies::Find(mods, "C[1,1.10)"));
	CHECK(!ModDependencies::Find(mods, "C[1,1.10") && !ModDependencies::Find(mods, "C(,)"));
	for (auto rule : { "BEFORE:A", "!C[1,2)", "?D[2,1)", "C[1,1.10)", "BEFORE:Missing[1,2,3)" })
	{
		mods[1].mDependModIds = { rule };
		CHECK(!ModDependencies::Resolve(mods, order, error) && order.empty() && !error.empty());
	}
	std::vector<ModInformation> chain(4096);
		for (int i = 0; i < (int)chain.size(); ++i)
		{
			chain[i].mModId = std::to_string(i);
			if (i) chain[i - 1].mDependModIds = { chain[i].mModId };
		}
		CHECK(ModDependencies::Resolve(chain, order, error) && order.front() == &chain.back() && order.back() == &chain.front());
		puts("PASS: exact ID, optional/versioned dependencies, cycles and 4096-deep dependency chain");
	}

	struct ModEvents : IModEvent
	{
		std::string id;
		std::string& log;
		ModEvents(const char* name, std::string& output) : id(name), log(output) {}
		void AfterRegistration(IModInformation* info) override
		{
			CHECK(ModResourceFiles::gOwner && ModResourceFiles::gOwner->mModId == id);
			CHECK(info->getType(ModType::Plant, "pvz:SEED_PEASHOOTER") == SEED_PEASHOOTER);
			log += id + "R";
			if (id == "A")
			{
				int value = 42;
				CHECK(ModEventManager::Send(nullptr, "B", "Reply", &value, sizeof(value)));
				value = 0;
			}
		}
		void OnMessage(const ModMessage& msg) override
		{
			CHECK(!strcmp(msg.mSender, "A") && id == "B" && ModResourceFiles::gOwner->mModId == "B");
			CHECK(!ModEventManager::Send(nullptr, "A", "Loop", nullptr, 0));
			if (!strcmp(msg.mKey, "Request")) CHECK(msg.mSize == 0 && !msg.mData);
			else
			{
				int value = 0;
				CHECK(!strcmp(msg.mKey, "Reply") && msg.mData && msg.mSize == 4);
				memcpy(&value, msg.mData, 4);
				CHECK(value == 42);
			}
			log += msg.mKey;
		}
		void AfterDefinitions(IModInformation* info) override
		{
			CHECK(info->getPlantDefinition(SEED_PEASHOOTER)->mSeedCost == 75);
			log += id + "D";
		}
		void LoadingCompleted(LawnApp*) override { log += id + "L"; }
		void Shutdown(LawnApp*) override { log += id + "S"; }
		int reloaded = 0;
		void OnDataReloaded() override
		{
			++reloaded;
			CHECK(ModResourceFiles::gOwner->mModId == id && !ModDataManager::Reload());
		}
		void OnConfigReloaded() override
		{
			log += id + "C";
			CHECK(!ModConfigManager::Reload());
		}
	};

	struct Provider : ICapabilityProvider
	{
		ModInterface* GetCapability(void* object) override
		{
			CHECK(ModResourceFiles::gOwner->mModId == "A");
			return object == this ? this : nullptr;
		}
	};

	struct Key : IKeyBinding
	{
		int count = 0;
		bool KeyDown(Board*, int key) override { CHECK(key == VK_F8); ++count; return true; }
	};

	struct Listener : IBoardEvent
	{
		int init = 0, setup = 0, start = 0, loaded = 0, update = 0, won = 0, waves = 0, wave = 0;
		int keys = 0, down = 0, up = 0, move = 0, drawn = 0;
		void Initialize(Board*) override { ++init; }
		void PickZombieWave(Board*, int index, MiniGameWave& w) override
		{
			++waves;
			CHECK(w.mCount == 1 && w.mZombies[0] == ZOMBIE_NORMAL);
			if (!index)
			{
				w.Clear();
				CHECK(w.Add(ZOMBIE_FLAG, 2));
				CHECK(w.Add((ZombieType)5000));
			}
		}
		void InitLevel(Board*, Challenge* c) override { CHECK(c); ++setup; }
		void StartLevel(Board*) override { ++start; }
		void OnLoaded(Board*) override { ++loaded; }
		void OnWave(Board*, int index) override { CHECK(index == 1); ++wave; }
		void Update(Board*) override { ++update; }
		void EndLevel(Board*, bool win) override { won += win ? 1 : -1; }
		bool CanPlantAt(Board*, int x, int, SeedType) override { return x != 3; }
		bool KeyDown(Board*, int key) override { ++keys; return key == VK_F7; }
		bool MouseDown(Board*, int x, int y, int clicks, HitResult*) override
		{
			CHECK(x == 111 && y == 222 && clicks == 1);
			++down;
			return true;
		}
		bool MouseUp(Board*) override { ++up; return true; }
		void MouseMove(Board*, int x, int y) override { CHECK(x == 7 && y == 9); ++move; }
		void AddSunMoney(Board*, int& amount) override { amount = amount == 25 ? 50 : -1; }
		void Draw(Board*, Sexy::Graphics* g) override { ++drawn; g->mTransX += 9; }
	};

	struct BoardData : IBoardSave
	{
		int value = 9, freed = 0, reads = 0;
		bool bad = false, enabled = true;
		bool ShouldSave(Board*) override { return enabled; }
		void SavingData(uint8_t*& data, int& size, Board*, IExtraClass*) override
		{
			data = new uint8_t[4];
			memcpy(data, &value, 4);
			size = bad ? INT_MAX : 4;
		}
		void SavingDataFree(uint8_t* data) override { delete[] data; ++freed; }
		void ReadingData(uint8_t* data, int size, Board*, IExtraClass*) override
		{
			CHECK(size == 4 && data);
			++reads;
			memcpy(&value, data, 4);
		}
	};

	struct Bonus : ILootModifier
	{
		int expected = 2;
		void ModifyLoot(Zombie*, ZombieLoot& aLoot) override
		{
			CHECK(aLoot.mCount == expected);
			aLoot.mSkipOriginal = true;
			CHECK(!aLoot.Add(COIN_NONE) && !aLoot.Add(COIN_SUN, 51));
			CHECK(aLoot.Add(COIN_GOLD) && aLoot.Add((CoinType)8888));
		}
	};

	static void SaveAndResume(Board* b, ModInformation* mod, BoardData& save, Listener& listener)
	{
		auto app = b->mApp;
		Register r = {};
		r.ebp = (int)app;
		r.edi = (int)app;
		CHECK(BoardSave::Register(mod, "Stats", 2, &save));
		CHECK(!BoardSave::Register(mod, "Stats", 2, &save) && !BoardSave::Register(mod, "Other", 0, &save));
		bytes.clear();
		SaveGameContext w = {};
		save.enabled = false;
		CHECK(BoardSave::Sync(&w, b) && bytes.empty() && !save.freed);
		save.enabled = true;
		CHECK(BoardSave::Sync(&w, b) && !w.mFailed && save.freed == 1);
		auto stored = bytes;
		save.value = 0;
		registered.at(0x44F804)(r);
		auto reader = Reader();
		CHECK(BoardSave::Sync(&reader, b) && save.reads == 0);
		CHECK(reader.mBuffer.mReadBitPos == (int)bytes.size() * 8);
		registered.at(0x44F817)(r);
		CHECK(save.reads == 1 && save.value == 9 && listener.loaded == 1);
		BoardSave::Restore(b);
		CHECK(save.reads == 1);
		registered.at(0x44F380)(r);

		auto handler = BoardSave::gSaves.begin()->second;
		BoardSave::gSaves.clear();
		HasWarning::Reset();
		acceptCleanup = false;
		int prompts = cleanupPrompts;
		reader = Reader();
		CHECK(!BoardSave::Sync(&reader, b) && HasWarning::Cancelled());
		CHECK(bytes == stored && cleanupPrompts == prompts + 1);
		HasWarning::Reset();
		acceptCleanup = true;
		reader = Reader();
		CHECK(BoardSave::Sync(&reader, b) && HasWarning::Cleaning());
		BoardSave::Restore(b);
		CHECK(save.reads == 1 && cleanupPrompts == prompts + 2);
		HasWarning::Reset();
		handler.mVersion = 3;
		BoardSave::gSaves.emplace(BoardSave::gOrder.front(), handler);
		reader = Reader();
		CHECK(BoardSave::Sync(&reader, b) && HasWarning::Cleaning());
		BoardSave::Restore(b);
		CHECK(save.reads == 1);

		HasWarning::Reset();
		acceptCleanup = false;
		bytes.pop_back();
		reader = Reader();
		CHECK(!BoardSave::Sync(&reader, b));
		bytes.clear();
		int next = 0x324E4152;
		w.SyncInt(next);
		reader = Reader();
		CHECK(BoardSave::Sync(&reader, b) && !reader.mBuffer.mReadBitPos);
		bytes.clear();
		save.bad = true;
		CHECK(!BoardSave::Sync(&w, b) && save.freed == 2);
		bytes.clear();
		BoardSave::gSaves.clear();
		BoardSave::gOrder.clear();
		cleanupPrompts = 0;
		puts("PASS: BRD1 deferred restore, missing/changed handler, cancel, clean, old, truncated and oversize saves");
	}

	static void BoardCallbacks(ModInformation* mod, Key& key)
	{
		auto b = (Board*)calloc(1, sizeof(Board));
		auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
		auto challenge = (Challenge*)calloc(1, sizeof(Challenge));
		app->mBoard = b;
		app->mGameMode = GAMEMODE_ADVENTURE;
		app->mGameScene = SCENE_PLAYING;
		b->mApp = app;
		b->mChallenge = challenge;
		challenge->mBoard = b;
		Listener listener;
		BoardData save;
		CHECK(ModEventManager::Register<IBoardEvent>(ModEventManager::gBoardEvents, mod, &listener));
		CHECK(!ModEventManager::Register<IBoardEvent>(ModEventManager::gBoardEvents, mod, &listener));
		CHECK(gMiniGames.empty() && MiniGameManager::NeedsBoardHooks());
		CHECK(MiniGameManager::InitHooks());
		int frame[10] = { 0, (int)b };
		Register r = {};
		auto fire = [&](int addr) {
			r.esp = (int)frame;
			r.eip = 0;
			registered.at(addr)(r);
		};
		fire(0x40AF90);
		r.ebp = (int)b;
		fire(0x40B00D);
		fire(0x40B9B0);
		r.edi = (int)b;
		b->mNumWaves = 2;
		for (int i = 0; i < 2; ++i)
		{
			b->mZombiesInWave[i][0] = ZOMBIE_NORMAL;
			b->mZombiesInWave[i][1] = ZOMBIE_INVALID;
		}
		fire(0x40ABF4);
		CHECK(listener.waves == 2 && b->mZombiesInWave[0][0] == ZOMBIE_FLAG);
		CHECK(b->mZombiesInWave[0][1] == ZOMBIE_FLAG && b->mZombiesInWave[0][2] == ZOMBIE_INVALID);
		CHECK(b->mZombiesInWave[1][0] == ZOMBIE_NORMAL && b->mZombiesInWave[1][1] == ZOMBIE_INVALID);
		r.esi = (int)b;
		fire(0x415B2F);
		CHECK(!listener.update);
		fire(0x40BE2E);
		CHECK(listener.init == 1 && listener.setup == 1 && listener.start == 1);
		b->mCurrentWave = 1;
		fire(0x412EE0);
		fire(0x415B2F);
		CHECK(listener.wave == 1 && listener.update == 1);
		b->mPaused = true;
		fire(0x415B2F);
		r.ecx = (int)b;
		frame[1] = VK_F8;
		fire(0x41B820);
		CHECK(!r.eip && !key.count && !listener.keys && listener.update == 1);
		b->mPaused = false;
		fire(0x41B820);
		CHECK(r.eip && key.count == 1 && !listener.keys);
		frame[1] = VK_F7;
		fire(0x41B820);
		CHECK(r.eip && listener.keys == 1);
		r.ecx = (int)challenge;
		r.ebx = 3;
		r.edi = 0;
		frame[1] = SEED_PEASHOOTER;
		fire(0x425550);
		CHECK(r.eip && r.eax == PLANTING_NOT_HERE);
		r.ebx = 1;
		fire(0x425550);
		CHECK(!r.eip);
		frame[1] = (int)challenge;
		frame[2] = 111;
		frame[3] = 222;
		frame[4] = 1;
		r.eax = 0;
		fire(0x421F10);
		CHECK(r.eip && r.eax == 1 && listener.down == 1);
		r.edi = (int)challenge;
		fire(0x4221E0);
		CHECK(r.eip && listener.up == 1);
		r.esi = (int)challenge;
		r.eax = 7;
		r.edx = 9;
		fire(0x421920);
		CHECK(listener.move == 1);
		for (auto address : { 0x41B960, 0x430A11 })
		{
			r.eax = (int)b;
			r.ecx = 25;
			fire(address);
			CHECK(r.ecx == 50);
			r.ecx = 15;
			fire(address);
			CHECK(r.ecx == 0);
		}
		r.esi = (int)b;
		auto g = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
		g->mTransX = 17;
		r.edi = (int)g;
		fire(0x41AE33);
		CHECK(listener.drawn == 1 && g->mTransX == 17 && graphicsStack.empty());
		free(g);
		r.esi = r.edi = (int)app;
		fire(0x452510);
		CHECK(!r.eip);
		fire(0x44F380);
		fire(0x44F380);
		CHECK(listener.won == 1 && !BoardEvents::gBoard);
		puts("PASS: original Adventure callbacks with no registered games, pause, key consumption, mouse, waves, sun and draw isolation");
		SaveAndResume(b, mod, save, listener);
		registered.clear();
		ModEventManager::gBoardEvents.clear();
		free(challenge);
		free(app);
		free(b);
	}

	struct Reader : IModDataReader
	{
		int calls = 0;
		bool ReadData(const ModDataSection& s) override
		{
			++calls;
			CHECK(!strcmp(s.mModId, "B") && !strcmp(s.mName, "A:Rewards"));
			CHECK(ModResourceFiles::gOwner->mModId == "A");
			CHECK(s.mCount == 2 && !strcmp(s.mValues[0].mKey, "Prize") && !strcmp(s.mValues[1].mValue, "B:Sun"));
			CHECK(s.mValues[1].mLine > s.mValues[0].mLine);
			CHECK(ModTypeManager::Find(ModType::GameMode, s.mValues[1].mValue) == NUM_GAME_MODES);
			return true;
		}
	};

	struct Damage : ModInterface
	{
		int value = 0;
		int GetVTableVersion() override { return 1; }
	};

	struct Custom : ICustomEvent
	{
		int digit;
		bool cancel;
		explicit Custom(int n, bool stop = false) : digit(n), cancel(stop) {}
		bool OnEvent(const char* name, ModInterface* data) override
		{
			auto& value = static_cast<Damage*>(data)->value;
			auto owner = ModResourceFiles::gOwner;
			CHECK(owner && ModEventManager::Post(name, data) == ModEventResult::Invalid);
			value = value * 10 + digit;
			if (digit == 1)
			{
				CHECK(owner->mModId == "A" && !strcmp(name, "A:Hit"));
				CHECK(ModEventManager::Post("B:Other", data) == ModEventResult::Continue);
				CHECK(ModResourceFiles::gOwner == owner);
			}
			if (digit == 2)
				CHECK(owner->mModId == "B" && ModEventManager::Post("A:Hit", data) == ModEventResult::Invalid);
			return cancel;
		}
	};

	static void ReloadGraphics()
	{
		const ResourceChange list[]{
			{ ResourceChangeKind::File, "pvz", "images\\_leaf.png", nullptr },
			{ ResourceChangeKind::File, "A", "compiled\\reanim\\cherry.reanim.compiled", "B" },
			{ ResourceChangeKind::File, "A", "sounds\\ding.ogg", "C" },
			{ ResourceChangeKind::Text, "A", "fake.jpg", "C" }
		};
		ResourceUpdate::Changes files({ 2, list, (int)std::size(list) });
		CHECK(files.Image("pvz", "images\\leaf") && files.Image("pvz", "images\\leaf.jpg"));
		CHECK(!files.Image("A", "images\\leaf") && !files.Image("A", "fake"));
		CHECK(files.Animation("A", "reanim\\cherry.reanim") && !files.Animation("pvz", "reanim\\cherry.reanim"));
		CHECK(files.Sound("A", "sounds\\ding") && !files.Sound("C", "sounds\\ding"));

		ReanimatorTransform before{}, after{};
		char existing[] = "name", temporary[] = "name";
		before.mText = existing;
		after.mText = temporary;
		after.mScaleX = 2.5f;
		after.mImage = reinterpret_cast<Sexy::Image*>(0x10004);
		ReanimatorTrack track{ "head", &before, 1 }, other{ "head", &after, 1 };
		ReanimAtlas atlas;
		atlas.mImageCount = 1;
		auto& rect = atlas.mImageArray[0];
		rect = { 1, 2, 2, 2, after.mImage };
		ReanimatorDefinition old{ &track, 1, 12.0f, &atlas }, next{ &other, 1, 24.0f, nullptr };
		CHECK(ResourceUpdate::Compatible(old, next));
		other.mTransformCount = 2;
		CHECK(!ResourceUpdate::Compatible(old, next));
		other.mTransformCount = 1;
		other.mName = "body";
		CHECK(!ResourceUpdate::Compatible(old, next));
		other.mName = "head";
		after.mText = "new";
		CHECK(!ResourceUpdate::Compatible(old, next) && old.mFPS == 12.0f);
		after.mText = temporary;
		ResourceUpdate::Apply(old, next);
		CHECK(old.mFPS == 24.0f && old.mTracks == &track && track.mTransforms == &before &&
			before.mScaleX == 2.5f && before.mImage == (Sexy::Image*)1 && before.mText == existing);
		unsigned long sheet[16]{};
		std::fill_n(sheet, 16, 8);
		CHECK(ResourceUpdate::Fits(rect, 4, 4) && !ResourceUpdate::Fits(rect, 4, 3));
		ResourceUpdate::Clear(sheet, 4, rect);
		CHECK(sheet[8] == 8 && sheet[9] == 0 && sheet[10] == 0 && sheet[11] == 8 &&
			sheet[12] == 8 && sheet[13] == 0 && sheet[14] == 0 && sheet[15] == 8);
		puts("PASS: image masks, compiled animations, sound names, stable frame pointers, atlas patch and incompatible layout rollback");
	}

	static void ResourcePacks(ModInformation& a, ModInformation& b, FudimoIModInformation& info)
	{
		using namespace ModResourcePacks;
		ReloadGraphics();
		auto dirA = a.mDllDirectory + "\\resources", dirB = b.mDllDirectory + "\\resources";
		auto mapA = dirA + "\\Fudimo.ini", mapB = dirB + "\\Fudimo.ini";
		auto imgA = dirA + "\\apple.png", imgB = dirB + "\\other.png";
		CHECK(CreateDirectoryA(dirA.c_str(), nullptr) && CreateDirectoryA(dirB.c_str(), nullptr));
		SaveFile(imgA, "index only"); SaveFile(imgB, "index only");
		SaveFile(mapA, "[pvz]\nimages/apple.png=apple.png\n[A]\nimages/foo.png=apple.png\n[Strings.pvz]\nHELP=First\n");
		SaveFile(mapB, "[pvz ? mod(A>=2)]\nimages/apple.png=other.png\n[Strings.pvz]\nHELP=Second\n");
		a.mResourcePriority = 10;
		Mount({ &a, &b });
		CHECK(info.getResourceRevision() == 1);
		CHECK(!strcmp(info.getResourceProvider("pvz:IMAGES/apple.png"), "A"));
		CHECK(!strcmp(ModResourcePacks::Provider(&a, "images/foo.png"), "A") && !ModResourcePacks::Provider(&b, "images/foo.png"));
		CHECK(Snapshot()->mText.at({ "pvz", "HELP" }).mValue == "First");
		std::shared_ptr<const Index> snapshot;
		std_string_PVZ key("Help"), bracketed("[HELP]");
		auto text = NewStringManager::PackText(&key, false, snapshot);
		CHECK(text && *text == "First" && NewStringManager::PackText(&bracketed, true, snapshot) == text);
		CHECK(!NewStringManager::PackText(&key, true, snapshot));
		auto& mods = gModManager->getMods();
		CHECK(!strcmp(ModResourceFiles::PakName("images/apple.png", mods), "__FUDIMO_PACK_FILE__"));
		CHECK(!strcmp(ModResourceFiles::PakName("images/apple.png", mods, &b), "images/apple.png"));
		CHECK(!strcmp(ModResourceFiles::PakName("mods\\A\\images\\foo.png", mods), "__FUDIMO_PACK_FILE__"));
		CHECK(!strcmp(ModResourceFiles::PakName("mods\\A\\images\\other.png", mods), "images\\other.png"));
		CHECK(ModResourceFiles::Resolve("images/apple.png", mods) == imgA);
		CHECK(ModResourceFiles::Resolve("mods/A/images/foo.png", mods, &b) == imgA);

		struct Watch : IResourceReloadListener
		{
			bool fail = true;
			int changes = 0, commits = 0, rollbacks = 0;
			bool Prepare(const ResourceReload& request) override
			{
				CHECK(!Reload() && !ModDataManager::Reload() && Revision() == request.mRevision);
				CHECK(ModResourceFiles::gOwner && ModResourceFiles::gOwner->mModId == "B");
				changes = request.mCount;
				return !fail;
			}
			void Commit() override { ++commits; }
			void Rollback() override { CHECK(Revision() == 1); ++rollbacks; }
		} watch;
		CHECK(ModResourcePacks::Register(&b, &watch) && !ModResourcePacks::Register(&b, &watch));
		for (auto bad : { "[pvz]\nimages/a.png=absent.png", "[pvz]\nimages/a.png=..\\apple.png",
			"[pvz]\n..\\a.png=apple.png", "[pvz]\nimages/a.png=C:\\a.png", "[Missing]\na.png=apple.png",
			"[pvz]\na.png=apple.png\nA.PNG=apple.png", "[pvz]\na.dll=apple.png", "[pvz]\na.ogg=apple.png" })
		{
			SaveFile(mapA, bad);
			CHECK(!Reload() && Revision() == 1 && !watch.rollbacks);
		}
		SaveFile(mapA, "");
		CHECK(!Reload() && watch.rollbacks == 1 && Revision() == 1 && !strcmp(ModResourcePacks::Provider(nullptr, "pvz:images/apple.png"), "A"));
		watch.fail = false;
		struct Runtime : IResourceReloadListener
		{
			int commits = 0, rollbacks = 0;
			bool Prepare(const ResourceReload&) override
			{
				if (rollbacks == 1) throw std::bad_alloc();
				return rollbacks >= 2;
			}
			void Commit() override { ++commits; }
			void Rollback() override { CHECK(Revision() == 1); ++rollbacks; }
		} runtime;
		gRuntime = &runtime;
		CHECK(!Reload() && !Reload() && runtime.rollbacks == 2 && watch.rollbacks == 3 && Revision() == 1);
		CHECK(Reload() && runtime.commits == 1 && watch.commits == 1 && watch.changes == 3 && Revision() == 2);
		CHECK(!strcmp(ModResourcePacks::Provider(nullptr, "pvz:images/apple.png"), "B") && !ModResourcePacks::Provider(&a, "images/foo.png"));
		CHECK(ModResourceFiles::Resolve("images/apple.png", mods) == imgB);
		CHECK(Snapshot()->mText.at({ "pvz", "HELP" }).mValue == "Second");
		SaveFile(mapB, "");
		CHECK(Reload() && watch.changes == 2 && !Active() && !ModResourcePacks::Provider(nullptr, "pvz:images/apple.png"));
		CHECK(!strcmp(ModResourceFiles::PakName("images/apple.png", mods), "images/apple.png"));
		gListeners.clear();
		gOrder.clear();
		gRuntime = nullptr;
		gPublished.store(nullptr);
		a.mResourcePriority = 0;
		for (auto& path : { mapA, mapB, imgA, imgB }) CHECK(RemoveTestPath(DeleteFileA, path.c_str()));
		for (auto& path : { dirA, dirB }) CHECK(RemoveTestPath(RemoveDirectoryA, path.c_str()));
		puts("PASS: explicit-only pack overrides, isolation, priorities, invalid paths, removal and transactional resource listeners");
	}

	static void EventSubscriptions(ModInformation& a, ModInformation& b, FudimoIModInformation& info)
	{
		using namespace ModEventManager;
		struct TestListener : IModEventListener
		{
			int calls = 0, results = 0;
			ModEventDecision received = ModEventDecision::Default;
			ModEventDecision response = ModEventDecision::Default;
			ModInformation* owner = nullptr;
			ModEventToken token = 0, remove = 0, added = 0;
			TestListener* next = nullptr;
			ModEventDecision OnEvent(const ModEventContext& e) override
			{
				++calls;
				received = e.mDecision;
				CHECK(&e == CurrentEvent() && ModResourceFiles::gOwner);
				if (e.mKind == ModEventKind::Custom)
				{
					CHECK(!e.GetPlantContext() && e.mData && Post(e.mName, e.mData) == ModEventResult::Invalid);
					if (next)
					{
						CHECK(Unsubscribe(owner, token) && Unsubscribe(owner, remove));
						ModEventSubscription sub;
						sub.mName = e.mName;
						added = Subscribe(owner, sub, next);
						CHECK(added);
					}
				}
				else if (e.mKind == ModEventKind::Plant)
				{
					CHECK(e.GetPlantContext() && e.GetPlantContext()->mStage == PlantEventStage::FireBeforeProjectile);
					CHECK(e.mType == SEED_PEASHOOTER && e.mObject && !e.GetBoardContext());
				}
				else if (e.mKind == ModEventKind::SeedPacket)
				{
					CHECK(!e.mObject && e.GetSeedPacketContext()->mValue);
					*e.GetSeedPacketContext()->mValue = 125;
				}
				return response;
			}
			void OnResult(const ModEventContext& e) override
			{
				++results;
				CHECK(&e == CurrentEvent());
				received = e.mDecision;
			}
		} allow, observer, ordinary, deny, mutation, added;
		Damage data;
		ModEventDecision result;
		ModEventSubscription sub;
		sub.mName = "A:Hit";
		sub.mPriority = EventPriority::Low;
		sub.mProfile = true;
		auto skipped = Subscribe(&b, sub, &ordinary);
		sub.mObserveResult = true;
		auto observing = Subscribe(&b, sub, &observer);
		CHECK(skipped && observing && !Unsubscribe(&a, observing));
		CHECK(Post("A:Hit", &data, &result) == ModEventResult::Cancelled && result == ModEventDecision::Deny);
		CHECK(data.value == 1234 && !ordinary.calls && !observer.calls && observer.results == 1 && observer.received == result);
		sub.mObserveResult = false;
		sub.mReceiveCancelled = true;
		allow.response = ModEventDecision::Allow;
		auto resume = Subscribe(&a, sub, &allow);
		data.value = 0;
		CHECK(Post("A:Hit", &data, &result) == ModEventResult::Continue && result == ModEventDecision::Allow);
		CHECK(data.value == 12345 && allow.received == ModEventDecision::Deny && !ordinary.calls);
		CHECK(observer.results == 2 && observer.received == result && !info.getCurrentEvent());
		ModEventStatistics stats;
		CHECK(!Statistics(&a, observing, stats, false) && Statistics(&b, observing, stats, true));
		CHECK(stats.mCalls == 2 && stats.mCancelled == 1 && stats.mMaxMicroseconds <= stats.mTotalMicroseconds);
		CHECK(Statistics(&b, observing, stats, false) && !stats.mCalls);
		CHECK(Unsubscribe(&a, resume) && Unsubscribe(&b, observing) && Unsubscribe(&b, skipped));
		CHECK(!Unsubscribe(&a, resume) && !Listening(ModEventKind::Custom));

		sub = {};
		sub.mName = "B:Change";
		mutation.owner = &b;
		mutation.next = &added;
		mutation.token = Subscribe(&b, sub, &mutation);
		mutation.remove = Subscribe(&b, sub, &ordinary);
		CHECK(Post("B:Change", &data, &result) == ModEventResult::Continue && result == ModEventDecision::Default);
		CHECK(mutation.calls == 1 && !added.calls && !ordinary.calls);
		CHECK(Post("B:Change", &data) == ModEventResult::Continue && added.calls == 1 && mutation.calls == 1);
		CHECK(Unsubscribe(&b, mutation.added) && !Listening(ModEventKind::Custom));

		sub = {};
		sub.mKind = ModEventKind::Plant;
		sub.mStage = (int)PlantEventStage::FireBeforeProjectile;
		sub.mType = SEED_PEASHOOTER;
		deny.response = ModEventDecision::Deny;
		auto firing = Subscribe(&a, sub, &deny);
		auto plant = (Plant*)calloc(1, sizeof(Plant));
		plant->mSeedType = SEED_SUNFLOWER;
		CHECK(!EventStages::Dispatch(plant, { PlantEventStage::FireBeforeProjectile }));
		plant->mSeedType = SEED_PEASHOOTER;
		CHECK(!EventStages::Dispatch(plant, { PlantEventStage::FireBegin }));
		CHECK(EventStages::Dispatch(plant, { PlantEventStage::FireBeforeProjectile }) && deny.calls == 1);
		sub.mPriority = EventPriority::Lowest;
		sub.mReceiveCancelled = true;
		auto restore = Subscribe(&b, sub, &allow);
		CHECK(!EventStages::Dispatch(plant, { PlantEventStage::FireBeforeProjectile }) && allow.calls == 2);
		CHECK(Unsubscribe(&a, firing) && Unsubscribe(&b, restore));
		free(plant);
		sub = {};
		sub.mKind = ModEventKind::SeedPacket;
		sub.mType = SEED_PEASHOOTER;
		auto cost = Subscribe(&b, sub, &deny);
		int value = 100;
		CHECK(EventStages::Dispatch((SeedPacket*)nullptr, { .mStage = SeedPacketEventStage::CostAfterBase,
			.mSeedType = SEED_PEASHOOTER, .mValue = &value }) && value == 125);
		CHECK(Unsubscribe(&b, cost) && !CurrentEvent() && !ModResourceFiles::gOwner);
		puts("PASS: receive-cancelled, allow/deny/default, observers, nested events, profile, safe mutation and staged plant / seed events");
	}

	static void PackMaps(ModManager& mgr, const std::string& file)
	{
		auto& pack = mgr.getMods()[1];
		gMiniGames.clear();
		ModDataManager::gGames.clear();
		CHECK(ModDataManager::ImagePath("images\\cliff.jpg") && ModDataManager::ImagePath("a/b/c.png"));
		for (auto path : { "../bad.jpg", "x/../a.png", "x\\.. \\test.png", "/root", "D:\\a.png", "\\\\network", "dir\\", "!bad.png", "x|y" })
			CHECK(!ModDataManager::ImagePath(path));
		SaveFile(file, "[NewBackground.Meadow]\nImage=images\\cliff.jpg\nOffsetX=-100\nOffsetY=3\nTerrain=pvz:BACKGROUND_3_POOL\n"
			"StartingSun=175\nNoMowers=true\nMap.Tile.2.0=Grass,40,20,false,42\nMap.Columns=4\nMap.Rows=6\nMap.Version=7\n"
			"Map.Elevation=0,0,10,20,20\nMap.ColumnWidths=50,60,70,80\nMap.RowHeights=70,72,74,76,78,80\n"
			"[NewBackground.Bad]\nImage=../broken.png\n[NewBackground.Huge]\nMap.Rows=2147483647\n"
			"[MiniGame.Inherit]\nName=Inherited\nBackground=B:Meadow\n"
			"[MiniGame.Own]\nName=Custom\nBackground=B:Meadow\nMap.Rows=7\nMap.Columns=12\nMap.PlantRows=Normal,Normal,Normal,Pool,Dirt,Normal,Normal\n"
			"Map.Tile.10.6=HighGround,30,-20,true,5\nMap.ViewY=60\nMap.ViewHeight=510\nMap.ScrollStep=35\n"
			"[MiniGame.Bad]\nName=Invalid widths\nBackground=B:Meadow\nMap.ColumnWidths=1,2\n"
			"[MiniGame.Bad2]\nName=Invalid tile\nMap.Tile.9.4=Grass\n"
			"[MiniGame.Bad3]\nName=Invalid slope\nMap.Tile.8.4=Grass,20,65537\n"
			"[MiniGame.Bad4]\nName=Duplicate\nMap.Tile.1.2=Grass\nMap.Tile.01.2=Pool\n"
			"[MiniGame.Bad5]\nName=Bad axis\nMap.Rows=1\nMap.RowHeights=0\n");
		pack.mNewBackgroundStartType = NUM_BACKGROUND_TYPES;
		auto data = ModDataManager::ReadObjects(pack);
		CHECK(data.mBackgrounds.size() == 1);
		auto bg = data.mBackgrounds[0];
		CHECK(bg->GetOffsetX() == -100 && bg->GetOffsetY() == 3 && !bg->GetImage());
		CHECK(ModResourceManager::RegisterNewBackground(bg, &pack) == NUM_BACKGROUND_TYPES);
		pack.mNewBackgroundCount = 1;
		ModTypeManager::Init();
		ModDataManager::Load({ &pack });
		CHECK(ModTypeManager::Find(ModType::Background, "B:Meadow") == NUM_BACKGROUND_TYPES && gMiniGames.size() == 2);
		auto& a = gMiniGames[0].mMap;
		auto& b = gMiniGames[1].mMap;
		CHECK(gMiniGames[0].mMapBackground == bg && gMiniGames[1].mMapBackground == nullptr);
		ModDataManager::DataMap inherited;
		CHECK(!inherited.Storage() && !inherited.Storage(BACKGROUND_1_DAY));
		CHECK(inherited.Storage(NUM_BACKGROUND_TYPES) == bg->Storage() && bg->Storage() > 0);
		auto used = ModDataManager::gPackMapBytes;
		CHECK(used > bg->Storage());
		ModDataManager::gPackMapBytes = ModDataManager::MAX_PACK_MAP_BYTES;
		ModDataManager::DataMiniGame full("NoSpace");
		ModIni::Entry title{ "MiniGame.NoSpace", "Name", "NoSpace" };
		ModIni::Entry terrain{ "MiniGame.NoSpace", "Background", "B:Meadow" };
		CHECK(full.Read(pack, { &title, &terrain }) && full.Register(&pack) < 0 && gMiniGames.size() == 2);
		ModDataManager::gPackMapBytes = used;
		CHECK(a.mVersion == 7 && a.GetColumns() == 4 && a.GetRows() == 6 && a.GetWidth() == 260);
		CHECK(a.Ground(2, 2) == GRIDSQUARE_POOL && a.Ground(1, 3) == GRIDSQUARE_POOL && a.Ground(0, 1) == GRIDSQUARE_GRASS);
		CHECK(a.Tile(2, 0).mGroundHeight == 40 && a.Tile(2, 0).mSlopeHeight == 20 && !a.Tile(2, 0).mCanPlant && a.Tile(2, 0).mType == 42);
		CHECK(b.GetColumns() == 12 && b.GetRows() == 7 && b.Ground(1, 4) == GRIDSQUARE_DIRT && b.Ground(0, 2) == GRIDSQUARE_GRASS);
		CHECK(b.Row(3) == PLANTROW_POOL && b.Tile(10, 6).mSlopeHeight == -20 && b.Tile(10, 6).mType == 5);
		const auto& settings = ModResourceManager::GetBackgroundSettings(NUM_BACKGROUND_TYPES);
		CHECK(settings.mStartingSun == 175 && (settings.mFlags & MINIGAME_NO_MOWERS));
		gMiniGames.clear();
		gBackgroundSettings.clear();
		mgr.getINewBackgrounds().clear();
		ModDataManager::gBackgrounds.clear();
		puts("PASS: data maps, pool defaults, slopes, background inheritance, level overrides, invalid lengths and paths");
	}

	static void LayoutAndRewards(ModManager& mgr, ModInformation& pack, ModDataManager::Objects& objects)
	{
		auto itemType = (GridItemType)pack.mNewGridItemStartType;
		auto mowerType = (LawnMowerType)pack.mNewLawnMowerStartType;
		auto coinType = (CoinType)pack.mNewCoinStartType;
		CHECK(ModTypeManager::Find(ModType::GridItem, "PeaWorkshop:Seal") == itemType);
		CHECK(ModTypeManager::Find(ModType::LawnMower, "PeaWorkshop:Sprinter") == mowerType);
		CHECK(ModTypeManager::Find(ModType::Coin, "PeaWorkshop:Spark") == coinType);
		NewObjectManager::InitDefinitions();
		const auto& seal = GetGridItemDefinition(itemType);
		CHECK(seal.mReanimationType == REANIM_PORTAL_CIRCLE && !strcmp(seal.mAnimTrack, "anim_pulse") && seal.mLifeTime == 900);
		CHECK(GetLawnMowerDefinition(mowerType).mSpeed == 5 && GetLawnMowerDefinition(mowerType).mAttackRect.mWidth == 55);
		CHECK(GetCoinDefinition(coinType).mReanimationType == REANIM_SUN && GetCoinDefinition(coinType).mScale == 1.2f);
		ModDataManager::Layout test;
		CHECK(!test.Read({ "", "Plant.1.1", "pvz:SEED_IMITATER" }));
		CHECK(!test.Read({ "", "GridItem.1.1", "pvz:GRIDITEM_SCARY_POT" }));
		CHECK(!test.Read({ "", "Coin.0.1", "pvz:COIN_TROPHY" }));
		CHECK(!test.Read({ "", "Mower.1", "pvz:LAWNMOWER_LAWN" }));
		CHECK(test.Read({ "", "Mower", "PeaWorkshop:Sprinter" }));
		CHECK(test.Read({ "", "Plant.11.6", "PeaWorkshop:CrystalPea" }));
		CHECK(!test.Read({ "", "Plant.011.06", "pvz:SEED_PEASHOOTER" }));
		ModDataManager::DataMap map;
		MiniGameDefinition level;
		CHECK(!test.Valid(level, map));
		CHECK(map.Read({ "", "Map.Columns", "12" }) && map.Read({ "", "Map.Rows", "7" }));
		CHECK(test.Valid(level, map));
		level.mFlags = MINIGAME_NO_MOWERS;
		CHECK(!test.Valid(level, map));

		auto b = (Board*)calloc(1, sizeof(Board));
		auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
		b->mApp = app;
		app->mBoard = b;
		app->mGameMode = (GameMode)gMiniGames[1].mGameMode;
		app->mPlayerInfo = (PlayerInfo*)calloc(1, sizeof(PlayerInfo));
		b->mPlants.DataArrayInitialize(2, "plants");
		b->mGridItems.DataArrayInitialize(2, "gridItems");
		b->mCoins.DataArrayInitialize(2, "coins");
		BoardEvents::Begin(b);
		LawnMower mower = {};
		mower.mBoard = b;
		mower.mMowerType = LAWNMOWER_LAWN;
		mower.mRow = 1;
		BoardEvents::ChooseLawnMower(&mower, mowerType + 1);
		CHECK(mower.mMowerType == LAWNMOWER_LAWN);
		mower.mRow = 2;
		BoardEvents::ChooseLawnMower(&mower, mowerType);
		CHECK(mower.mMowerType == LAWNMOWER_LAWN);
		BoardEvents::ChooseLawnMower(&mower, mowerType + 1);
		CHECK(mower.mMowerType == mowerType);
		layoutSeed = pack.mNewPlantStartType;
		drops.clear();
		BoardEvents::Start(b);
		BoardEvents::Start(b);
		CHECK(b->mGridItems.mSize == 1 && placedSeeds == 1 && drops == std::vector<CoinType>{ coinType });
		auto item = (GridItem*)b->mGridItems.mBlock;
		CHECK(item->mGridItemType == itemType && item->mGridX == 5 && item->mGridY == 2);
		CHECK(item->mPosX == 354 && item->mPosY == 135 && item->mGridItemCounter == 900);
		CHECK(b->CanPlantAt(5, 2, SEED_PEASHOOTER) == PLANTING_NOT_HERE);
		item->mDead = true;
		CHECK(b->CanPlantAt(5, 2, SEED_PEASHOOTER) == PLANTING_OK);
		BoardEvents::Begin(b);
		BoardEvents::Loaded(b);
		BoardEvents::Start(b);
		CHECK(b->mGridItems.mSize == 1 && placedSeeds == 1 && drops.size() == 1);

		auto supply = objects.mCards.front();
		testPeaImages[1] = (Sexy::Image*)0x1234;
		auto def = supply->GetCardDef();
		CHECK(!supply->IsShowInSeedPacket() && def.mImage == testPeaImages[1] && def.mRefreshTime == 2000);
		CHECK(def.mSunMoney == 0 && def.mImageOffset.x == 9 && def.mImageScale.y == 1.2f);
		CHECK(supply->OnPlanting(b, 2, 1) && drops.size() == 2 && drops.back() == coinType);

		ModDataManager::DataSpecialSeedCard sealCard("sealCard");
		CHECK(sealCard.Read({ "", "Name", "Seal" }) && sealCard.Read({ "", "GridItem", "PeaWorkshop:Seal" }));
		CHECK(!sealCard.Read({ "", "Coin", "PeaWorkshop:Spark" }) && sealCard.Read({ "", "ShowInSeedPacket", "true" }));
		CHECK(sealCard.Valid() && !sealCard.IsShowInSeedPacket() && !sealCard.OnPlanting(b, 5, 2));
		sealCard.Resolve();
		CHECK(sealCard.IsShowInSeedPacket() && sealCard.OnPlanting(b, 5, 2));
		CHECK(!sealCard.OnPlanting(b, 5, 2) && b->mGridItems.mSize == 2);
		ModDataManager::DataProjectile custom("custom");
		CHECK(!custom.Read({ "", "Image", "..\\escape.png" }) && !custom.Read({ "", "Image", "pvz:BAD" }));
		CHECK(custom.Read({ "", "Image", "icons/pea.png" }) && custom.mImage.mPath == "icons/pea.png");
		custom.mImage.mImage = (Sexy::Image*)0x7788;
		CHECK(custom.GetProjectileImage(nullptr, nullptr) == custom.mImage.mImage);
		puts("PASS: data cards, coin and obstacle placement, forward links, duplicate prevention, relative images");
		BoardEvents::End(b);
		layoutSeed = -1;
		drops.clear();

		auto coin = (Coin*)calloc(1, sizeof(Coin));
		coin->mBoard = b;
		coin->mApp = app;
		coin->mType = coinType;
		auto spark = objects.mCoins.front();
		float x = 0, y = 0;
		spark->Collect(coin, nullptr);
		spark->GetCollectTarget(coin, nullptr, x, y);
		CHECK(x == 15 && y == 0 && b->mSunMoney == 0);
		spark->ScoreCoin(coin, nullptr);
		CHECK(b->mSunMoney == 50);
		ModDataManager::DataCoin money("Money");
		CHECK(!money.Valid() && money.Read({ "", "Coins", "3" }) && money.Valid());
		money.Collect(coin, nullptr);
		money.GetCollectTarget(coin, nullptr, x, y);
		CHECK(bankShown && x == 39 && y == 558 && !app->mPlayerInfo->mCoins);
		money.ScoreCoin(coin, nullptr);
		CHECK(b->mCoinsCollected == 3 && app->mPlayerInfo->mCoins == 3);
		CHECK(money.Read({ "", "Sun", "50" }) && !money.Valid());
		free(coin);
		b->mGridItems.DataArrayDispose();
		b->mPlants.DataArrayDispose();
		b->mCoins.DataArrayDispose();
		free(app->mPlayerInfo);
		free(app);
		free(b);
		puts("PASS: per-row mowers, opening plants, timed obstacles and pickups, inherited map bounds, no respawn on resume");
	}

	static void PackObjects(ModManager& mgr, const std::string& theFile)
	{
		auto& mods = mgr.getMods();
		auto& pack = mods[1];
		auto& plants = mgr.getINewPlants();
		auto& shots = mgr.getINewProjectiles();
		auto& zombies = mgr.getINewZombies();
		pack.mNewPlantStartType = SEED_ZOMBIE_IMP + 1 + (int)plants.size();
		pack.mNewProjectileStartType = NUM_PROJECTILES + (int)shots.size();
		pack.mNewZombieStartType = NUM_ZOMBIE_TYPES + (int)zombies.size();

		SaveFile(theFile, "[Alias.Plant]\nOldNut=Nut\nOlderNut=OldNut\nForeign=B:Shooter\n"
			"[Alias.GameMode]\nOldLevel=Sun\n[Alias.Projectile]\nOldCrystal=Crystal\n"
			"[NewPlant.Nut]\nBase=pvz:SEED_WALLNUT\nHealth=5172\n"
			"[NewPlant.NoShot]\nBase=pvz:SEED_WALLNUT\nProjectile=B:Crystal\n"
			"[NewPlant.Bad]\nHealth=-2\n[NewProjectile.Bad]\nScale=nan\n"
			"[NewPlant.Double]\nHealth=100\nHealth=200\n[NewZombie.Bad]\nHelmHealth=100\n"
			"[NewPlant.Shooter]\nCost=110\nLaunchRate=135\nShowInSeedPacket=false\nProjectile=B:Crystal\nNameKey=CRYSTAL\n"
			"[NewZombie.Guard]\nBase=pvz:ZOMBIE_PAIL\nHelmHealth=800\nHealth=333\n"
			"[NewProjectile.Crystal]\nDamage=33\nScale=1.3\nImage=pvz:PROJECTILE_SPIKE\n"
			"[Plant.LaunchRate]\npvz:SEED_SUNFLOWER=120\npvz:SEED_PEASHOOTER=4\n"
			"[Projectile.Damage]\nB:Crystal=42\n");
		auto objects = ModDataManager::ReadObjects(pack);
		CHECK(objects.mPlants.size() == 2 && objects.mProjectiles.size() == 1 && objects.mZombies.size() == 1);
		plants.insert(plants.end(), objects.mPlants.begin(), objects.mPlants.end());
		shots.push_back(objects.mProjectiles.front());
		zombies.push_back(objects.mZombies.front());
		pack.mNewPlantCount = 2;
		pack.mNewProjectileCount = 1;
		pack.mNewZombieCount = 1;
		ModTypeManager::Init();
		ModDataManager::Load({ &pack });
		int seedType = (int)pack.mNewPlantStartType + 1;
		CHECK(ModTypeManager::Find(ModType::Plant, "B:Shooter") == seedType);
		CHECK(ModTypeManager::Find(ModType::Plant, "B:OldNut") == seedType - 1);
		CHECK(!strcmp(ModTypeManager::GetName(ModType::Plant, seedType - 1), "B:Nut"));
		CHECK(ModTypeManager::Find(ModType::Plant, "B:OlderNut") < 0 && ModTypeManager::Find(ModType::Plant, "B:Foreign") < 0);
		CHECK(!ModTypeManager::GetAlias(ModType::GameMode, "B", "OldLevel"));
		auto old = ModTypeManager::GetAlias(ModType::Projectile, "B", "OldCrystal");
		CHECK(old && *old == "Crystal");
		CHECK(ModTypeManager::Find(ModType::Projectile, "B:Crystal") == NUM_PROJECTILES);
		CHECK(ModTypeManager::Find(ModType::Zombie, "B:Guard") == NUM_ZOMBIE_TYPES);
		CHECK(!plants.back()->IsShowInSeedPacket() && plants.back()->GetFireProjectileType(nullptr, nullptr) == NUM_PROJECTILES);
		testPlants[SEED_CACTUS].mReanimationType = REANIM_CACTUS;
		auto def = plants.back()->GetPlantDef();
		CHECK(def.mReanimationType == REANIM_CACTUS && def.mSeedCost == 110 && def.mLaunchRate == 135 && !strcmp(def.mPlantName, "CRYSTAL"));
		auto plant = (Plant*)calloc(1, sizeof(Plant));
		objects.mPlants[0]->Initialize(plant, nullptr);
		CHECK(plant->mPlantMaxHealth == 5172 && plant->mPlantHealth == 5172);
		free(plant);
		auto zombie = (Zombie*)calloc(1, sizeof(Zombie));
		zombies.back()->Initialize(zombie, nullptr);
		CHECK(zombie->mBodyMaxHealth == 333 && zombie->mHelmHealth == 800);
		CHECK(ModDataManager::GetZombieHelm(NUM_ZOMBIE_TYPES) == HELMTYPE_PAIL);
		CHECK(ModDataManager::GetZombieHelm(ZOMBIE_PAIL) == HELMTYPE_NONE);
		CHECK(ModDataManager::GetZombieHelm(NUM_ZOMBIE_TYPES + 1) == HELMTYPE_NONE);
		free(zombie);
		auto shot = shots.back();
		testShots[NUM_PROJECTILES] = shot->GetProjectileDef();
		CHECK(testShots[NUM_PROJECTILES].mDamage == 33);
		float scale = 1;
		bool mirror = false;
		shot->OverrideScaleAndMirror(nullptr, nullptr, scale, mirror);
		testPeaImages[2] = (Sexy::Image*)0x1234;
		CHECK(shot->GetProjectileImage(nullptr, nullptr) == testPeaImages[2] && scale == 1.3f && !mirror);
		ModDataManager::ApplyDefinitions();
		CHECK(testShots[NUM_PROJECTILES].mDamage == 42 && !testPlants[SEED_SUNFLOWER].mLaunchRate && !testPlants[SEED_PEASHOOTER].mLaunchRate);
		ModDataManager::gOverrides.clear();
		puts("PASS: new plant, zombie and projectile definitions, invalid fields, forward links, scale and damage override");

		if (GetFileAttributesA("..\\Examples") == INVALID_FILE_ATTRIBUTES) return;
		// 与另一个 Mod 一起启用，三个新类型的起始编号都不是各自的原版上限。
		mods.emplace_back();
		mods.emplace_back();
		auto& patrol = mods[2];
		auto& factory = mods[3];
		patrol.mDllDirectory = "..\\Examples\\LawnPatrol";
		factory.mDllDirectory = "..\\Examples\\PeaWorkshop";
		CHECK(ModDataManager::ReadManifest(patrol) == ModIni::Result::Ok && patrol.mDataOnly);
		CHECK(ModDataManager::ReadManifest(factory) == ModIni::Result::Ok && factory.mDataOnly);
		factory.mNewSpecialSeedCardStartType = 0;
		factory.mNewPlantStartType = SEED_ZOMBIE_IMP + 1 + (int)plants.size();
		factory.mNewProjectileStartType = NUM_PROJECTILES + (int)shots.size();
		factory.mNewZombieStartType = NUM_ZOMBIE_TYPES + (int)zombies.size();
		factory.mNewBackgroundStartType = NUM_BACKGROUND_TYPES;
		factory.mNewGridItemStartType = GRIDITEM_IZOMBIE_BRAIN + 1;
		factory.mNewLawnMowerStartType = NUM_MOWER_TYPES;
		factory.mNewCoinStartType = COIN_PRESENT_SURVIVAL_MODE + 1;
		ModDataManager::ReadObjects(patrol);
		auto data = ModDataManager::ReadObjects(factory);
		CHECK(data.mPlants.size() == 2 && data.mProjectiles.size() == 1 && data.mZombies.size() == 1);
		CHECK(data.mBackgrounds.size() == 1);
		CHECK(ModResourceManager::RegisterNewBackground(data.mBackgrounds.front(), &factory) == NUM_BACKGROUND_TYPES);
		factory.mNewBackgroundCount = 1;
		CHECK(data.mGridItems.size() == 1 && data.mLawnMowers.size() == 1 && data.mCoins.size() == 1);
		mgr.getINewGridItems() = data.mGridItems;
		mgr.getINewLawnMowers() = data.mLawnMowers;
		mgr.getINewCoins() = data.mCoins;
		factory.mNewGridItemCount = factory.mNewCoinCount = factory.mNewLawnMowerCount = 1;
		plants.insert(plants.end(), data.mPlants.begin(), data.mPlants.end());
		shots.push_back(data.mProjectiles.front());
		zombies.push_back(data.mZombies.front());
		factory.mNewPlantCount = 2;
		CHECK(data.mCards.size() == 1 && data.mImages.empty());
		mgr.getINewSpecialSeedCards() = data.mCards;
		factory.mNewSpecialSeedCardCount = 1;
		factory.mNewSpecialSeedCardStartType = SEED_ZOMBIE_IMP + 1 + (int)plants.size();
		factory.mNewProjectileCount = 1;
		factory.mNewZombieCount = 1;
		ModTypeManager::Init();
		ModDataManager::Load({ &patrol, &factory });
		CHECK(gMiniGames.size() == 2);
		CHECK(gMiniGames[0].mWaveCount == 10 && gMiniGames[0].mSettings.mWavesPerFlag == 5);
		CHECK(gMiniGames[1].mWaveCount == 5 && gMiniGames[1].mSeedTypes[1] == factory.mNewPlantStartType);
		CHECK(gMiniGames[1].mSeedTypes.size() == 6 && gMiniGames[1].mSeedTypes[5] == factory.mNewSpecialSeedCardStartType);
		CHECK(ModTypeManager::Find(ModType::SpecialSeedCard, "PeaWorkshop:Supply") == factory.mNewSpecialSeedCardStartType);
		CHECK(gMiniGames[1].mStartingSun == 350 && gMiniGames[1].mMapBackground == data.mBackgrounds.front());
		CHECK(gMiniGames[1].mMap.GetWidth() == 720 && gMiniGames[1].mMap.GetHeight() == 500);
		CHECK(data.mPlants[0]->GetFireProjectileType(nullptr, nullptr) == factory.mNewProjectileStartType);
		CHECK(!data.mZombies[0]->GetZombieDefinition().mPickWeight);
		MiniGameWave wave = {};
		gMiniGames[1].mMiniGame->PickZombieWave(nullptr, 4, wave);
		CHECK(wave.mCount == 10 && wave.mZombies[1] == factory.mNewZombieStartType);
		gBackgroundSettings.clear();
		LayoutAndRewards(mgr, factory, data);
		factory.mNewSpecialSeedCardCount = 0;
		mgr.getINewSpecialSeedCards().clear();
		factory.mNewGridItemCount = factory.mNewCoinCount = factory.mNewLawnMowerCount = 0;
		mgr.getINewCoins().clear();
		mgr.getINewGridItems().clear();
		mgr.getINewLawnMowers().clear();
		ModEventManager::gBoardEvents.clear();
		factory.mNewBackgroundCount = 0;
		mgr.getINewBackgrounds().clear();
		puts("PASS: both shipped data packs, shifted seed, projectile and zombie IDs, levels and final wave");
	}

	static void Run()
	{
		Dependencies();
		EmptyWeight();
		ModManager mgr;
		gModManager = &mgr;
		auto& mods = mgr.getMods();
		mods.reserve(4);
		mods.resize(2);
		auto& a = mods[0];
		auto& b = mods[1];
		a.mModId = "A";
		a.mModVersion = "2";
		char temp[MAX_PATH] = {};
		CHECK(GetTempPathA(MAX_PATH, temp));
		std::string root = temp + std::string("FudimoTest_") + std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
		a.mDllDirectory = root + "\\A";
		b.mDllDirectory = root + "\\B";
		auto data = b.mDllDirectory + "\\data";
		for (const auto& path : { root, a.mDllDirectory, b.mDllDirectory, data }) CHECK(CreateDirectoryA(path.c_str(), nullptr));
		auto manifest = b.mDllDirectory + "\\FudimoPack.ini";
		CHECK(ModDataManager::ReadManifest(b) == ModIni::Result::Missing);
		for (auto text : { "ModId=bad:id", "ModId=pvz", "ModId=B\nMODID=C", "ModId=B\nDependModCount=1", "ModId=B\nFoo=X", "\xFF" })
		{
			SaveFile(manifest, text);
			ModInformation test;
			test.mDllDirectory = b.mDllDirectory;
			CHECK(ModDataManager::ReadManifest(test) == ModIni::Result::Invalid);
		}
		SaveFile(manifest, "\xef\xbb\xbfModId=B\r\nModDescription=Test\\nPack\r\nDependModCount=1\r\nDependModId=A>=1.5\r\n");
		CHECK(ModDataManager::ReadManifest(b) == ModIni::Result::Ok && b.mDataOnly && !b.mModuleHandle);
		CHECK(b.mModName == "B" && b.mModDescription == "Test\nPack" && b.mDependModIds[0] == "A>=1.5");

		FudimoIModInformation info;
		CHECK(info.isDataPack("B") && !info.isDataPack("A") && info.isModLoaded("A>=2"));
		CHECK(!info.isModLoaded("A>=3") && !info.getModName(2) && !info.getModId(-1));
		CHECK(info.hasModExtensions() && info.isModLoaded("pvz:ModAPI>=1") && info.hasObjectExtensions() && info.hasStateExtensions() && info.hasShadowExtensions() && info.hasAlmanacDemos() && !info.isAlmanacDemo() && info.hasBoardExtensions() && !info.isModLoaded("pvz:ModAPI>9"));
		CHECK(info.getModCount() == 2 && !info.isDataPack("pvz:ModAPI"));
		struct V6Information final : FudimoIModInformation
		{
			int GetVTableVersion() override { return 6; }
			IMemory64Api* QueryMemory64Api() override { CHECK(false); return nullptr; }
		} oldInfo;
		CHECK(!oldInfo.getIMemory64Api());
		CHECK(info.getIMemory64Api() && !info.getIMemory64Api()->GetMemory64());
		CHECK(!info.getPlantDefinition(0) && !info.getZombieDefinition(0) && !info.getProjectileDefinition(0));
		bool feature = true;
		int rate = 5;
		float factor = 1.125f;
		char name[12] = "initial";
		Key key;
		CHECK(ModConfigManager::RegisterBool(&a, "Feature", feature));
		CHECK(!ModConfigManager::RegisterBool(&a, "Feature", feature));
		CHECK(!ModConfigManager::RegisterInt(&a, "Rate", rate, 6, 10));
		CHECK(!ModConfigManager::RegisterInt(&a, "Rate", rate, 1, 10, "bad\nvalue"));
		CHECK(ModConfigManager::RegisterInt(&a, "Rate", rate, 1, 10, "Example rate"));
		CHECK(ModConfigManager::RegisterFloat(&b, "Factor", factor, 0, 2));
		CHECK(ModConfigManager::RegisterString(&b, "Name", name, sizeof(name)));
		CHECK(ModConfigManager::RegisterKey(&a, "Help", VK_F8, &key, EventPriority::Normal));
		CHECK(!ModConfigManager::RegisterKey(&a, "Help", VK_F9, &key, EventPriority::High));
		auto defaults = ModConfigManager::Defaults(ModConfigManager::gSettings.at(&a));
		CHECK(defaults.find("; @Label Example rate\r\n; @Fudimo Rate int 1 10 5\r\nRate=5") != std::string::npos);
		CHECK(defaults.find("; @Fudimo Help key 0 255 119") != std::string::npos);
		// 头部声明和实际值都包含默认字符串，超长时只保留一次。
		ModInformation large;
		large.mDllDirectory = root;
		std::string text(36000, 'x');
		CHECK(ModConfigManager::RegisterString(&large, "Value", text.data(), (int)text.size() + 1));
		ModConfigManager::Init();
		std::vector<ModIni::Entry> values;
		auto largeFile = large.mDllDirectory + "\\FudimoConfig.ini";
		CHECK(ModIni::Read(largeFile, values) == ModIni::Result::Ok && values.size() == 1 && values[0].mValue == text);
		CHECK(RemoveTestPath(DeleteFileA, largeFile.c_str()));
		ModConfigManager::gSettings.erase(&large);
		auto cfgA = a.mDllDirectory + "\\FudimoConfig.ini", cfgB = b.mDllDirectory + "\\FudimoConfig.ini";
		CHECK(!ModConfigManager::Reload() && info.getKeyBinding("A:Help") == VK_F8 && info.getKeyBinding("B:Help") == -1);
		std::vector<ModIni::Entry> config;
		CHECK(ModIni::Read(cfgA, config) == ModIni::Result::Ok && config.size() == 3);
		BoardCallbacks(&a, key);
		PlayerProfiles(root, a, b);

		NamedType<INewPlant> old("Old"), current("Rose");
		constexpr int first = SEED_ZOMBIE_IMP + 1;
		mgr.getINewPlants().push_back(&old);
		a.mNewPlantCount = 1;
		a.mNewPlantStartType = first;
		PottedPlant plant = {};
		plant.mSeedType = (SeedType)first;
		auto stored = *BoardTypeSave::PreparePottedPlant(&plant);
		CHECK(stored.mSeedType == SEED_MARIGOLD && stored.mFutureAttribute[0]);
		mgr.getINewPlants()[0] = &current;
		CHECK(ModTypeManager::RegisterAlias(&a, ModType::Plant, "Old", "Rose"));
		CHECK(!ModTypeManager::RegisterAlias(&a, ModType::Plant, "Other:Old", "Rose"));
		CHECK(ModTypeManager::RegisterAlias(&b, ModType::GameMode, "PreviousLevel", "Sun"));
		int liveSound = -1;
		ModTypeManager::AddSound("A:Chime", &liveSound);
		CHECK(ModTypeManager::RegisterAlias(&a, ModType::Sound, "Bell", "Chime"));
		ModTypeReference byName, bySound, byGame, optional;
		CHECK(ModTypeManager::Bind(&b, ModType::Plant, "A:Rose", byName, true));
		CHECK(ModTypeManager::Bind(&a, ModType::Sound, "A:Bell", bySound, true));
		CHECK(ModTypeManager::Bind(&a, ModType::GameMode, "B:PreviousLevel", byGame, true));
		CHECK(ModTypeManager::Bind(&b, ModType::Plant, "A:Absent", optional, false));
		CHECK(!ModTypeManager::Bind(&a, ModType::Plant, "A:Rose", bySound, true));
		CHECK(!ModTypeManager::Bind(&a, ModType::Plant, "MissingColon", bySound, true));
		CHECK(ModTypeManager::RegisterAlias(&a, ModType::Plant, "Gone", "Old"));
		ModTypeManager::Init();
		BoardTypeSave::RestorePottedPlant(&stored);
		CHECK(stored.mSeedType == first && !stored.mFutureAttribute[0]);
		CHECK(info.getType(ModType::Plant, "A:Old") == first && info.getType(ModType::Plant, "A:Gone") == -1);
		CHECK(!strcmp(info.getTypeName(ModType::Plant, first), "A:Rose"));
		CHECK(info.getNewPlantType("A", "Old") == first && info.getNewPlantType("A:Rose") == first);
		CHECK(info.getNewPlantType("A", "A:Old") == -1 && info.getNewPlantType("missing", "Rose") == -1);
		CHECK(ModTypeManager::RegisterTag(ModType::Plant, "shared:all", "#shared:peas"));
		CHECK(ModTypeManager::RegisterTag(ModType::Plant, "shared:all", "?Optional:Absent"));
		CHECK(ModTypeManager::RegisterTag(ModType::Plant, "shared:all", "A:Old"));
		CHECK(ModTypeManager::RegisterTag(ModType::Plant, "shared:loop", "#shared:other"));
		CHECK(ModTypeManager::RegisterTag(ModType::Plant, "shared:other", "#shared:loop"));
		CHECK(!ModTypeManager::RegisterTag(ModType::Plant, "invalid", "A:Rose"));

		Reader reader;
		CHECK(ModDataManager::RegisterReader(&a, "Rewards", &reader));
		struct CostReader : IReloadableDataReader
		{
			int value = -1, pending = -1, undo = 0;
			bool Begin() override { pending = 0; return true; }
			bool ReadData(const ModDataRecord& record) override
			{
				CHECK(!strcmp(record.mName, "A:Live") && ModResourceFiles::gOwner->mModId == "A");
				CHECK(record.Get("Power")->mLine > 0 && !record.Get("Missing"));
				pending = record.Get("Power")->mInt;
				if (auto plant = record.Get("Seed")) CHECK(plant->mInt == SEED_PEASHOOTER);
				if (pending == 17) throw std::bad_alloc();
				return pending != 13;
			}
			bool Validate() override { return pending != 12; }
			void Commit() override { value = pending; }
			void Rollback() override { ++undo; pending = value; }
		} live;
		ModDataField schema[] = {
			{ "Power", ModDataType::Integer, true, 1, 100 },
			{ "Seed", ModDataType::Type, false, 0, 0, ModType::Plant }
		};
		CHECK(!ModDataManager::RegisterReloadable(&a, "Rewards", &live, schema, 2));
		CHECK(ModDataManager::RegisterReloadable(&a, "Live", &live, schema, 2));
		CHECK(!ModDataManager::RegisterReader(&a, "Live", &reader));
		ModDecodedValue decoded;
		char encoded[64] = "unchanged";
		CHECK(info.DecodeDataValue(schema[1], "pvz:SEED_PEASHOOTER", decoded));
		CHECK(!info.EncodeDataValue(schema[1], decoded, encoded, 1) && !strcmp(encoded, "unchanged"));
		CHECK(info.EncodeDataValue(schema[1], decoded, encoded, sizeof(encoded)) && !strcmp(encoded, "pvz:SEED_PEASHOOTER"));
		CHECK(!info.DecodeDataValue(schema[0], "9999999999999", decoded));
		for (auto kind : { ModDataType::Real, ModDataType::Boolean, ModDataType::Text })
		{
			ModDataField field{ "Test", kind };
			auto input = kind == ModDataType::Real ? "2.5" : kind == ModDataType::Boolean ? "true" : "test";
			CHECK(info.DecodeDataValue(field, input, decoded));
			CHECK(info.EncodeDataValue(field, decoded, encoded, sizeof(encoded)) && !strcmp(input, encoded));
		}
		CHECK(!info.DecodeDataValue({ "Test", ModDataType::Real }, "nan", decoded));
		CHECK(!ModDataManager::RegisterReader(&a, "Rewards", &reader));
		CHECK(!ModDataManager::RegisterReader(&b, "A:Rewards", &reader));
		auto file = data + "\\Fudimo.ini";
		auto dataA = a.mDllDirectory + "\\data", fileA = dataA + "\\Fudimo.ini";
		CHECK(CreateDirectoryA(dataA.c_str(), nullptr));
		SaveFile(fileA, "[Plant.Cost]\npvz:SEED_PEASHOOTER=25\n[A:Live ? mod(\"A[2,3)\") && !mod(Missing)]\nPower=9\n"
			"[NewPlant.Unused ? false || !pack(B)]\nBad=123\n");
		ModDataManager::ReadObjects(a);
		const std::string rules = "[A:Rewards]\nPrize=First\n[Tag.Plant]\nshared:peas=pvz:SEED_PEASHOOTER,A:Rose,pvz:SEED_PEASHOOTER\n"
			"[Tag.Zombie]\nshared:walkers=pvz:ZOMBIE_NORMAL,pvz:ZOMBIE_FLAG\n"
			"[Tag.GameMode]\nshared:games=B:Sun\n[Plant.Cost]\n#shared:all=75\nA:Old=90\npvz:SEED_PEASHOOTER=-9\n"
			"[Plant.Recharge]\npvz:SEED_PEASHOOTER=30\n[Plant.LaunchRate]\nA:Rose=77\n"
			"[Projectile.Damage]\npvz:PROJECTILE_PEA=32\n[Zombie.Weight]\n#shared:walkers=400\n"
			"[Zombie.Value]\npvz:ZOMBIE_NORMAL=4\n[Zombie.FirstWave]\npvz:ZOMBIE_FLAG=2\n"
			"[Loot]\n#shared:walkers=pvz:COIN_SILVER,10000,2\npvz:ZOMBIE_NORMAL=pvz:COIN_TROPHY\n"
			"[MiniGame.Sun]\nName=Sun Test\nSeeds=#shared:peas\nZombies=#shared:walkers\nStartingSun=425\n"
			"Background=pvz:BACKGROUND_1_DAY\nShowShovel=true\nWaveCount=3\nWavesPerFlag=2\nWave.2=pvz:ZOMBIE_NORMAL*3,pvz:ZOMBIE_FLAG\n"
			"[MiniGame.Invalid]\nName=Invalid\nWaveCount=1\nWave.1=pvz:ZOMBIE_NORMAL*51\n"
			"[A:Rewards]\nPrize=B:Sun\n[MiniGame.Invalid2]\nName=Invalid2\nSeeds=Unknown:Rose\n";
		SaveFile(file, rules);
		ModDataManager::ReadObjects(b);
		ModInformation latePack;
		latePack.mModId = "Late";
		latePack.mDllDirectory = root;
		latePack.mDataPriority = 100;
		ModDataManager::ReadObjects(latePack);
		ModDataManager::Load({ &a, &b, &latePack });
		CHECK(reader.calls == 1 && live.value == 9);
		CHECK(info.getTagCount(ModType::Plant, "shared:loop") == 0);
		CHECK(info.getTagCount(ModType::Plant, "shared:all") == 2 && info.isInTag(ModType::Plant, "shared:all", first));
		CHECK(info.getTagType(ModType::Plant, "shared:all", 0) == SEED_PEASHOOTER && info.getTagType(ModType::Plant, "shared:all", -1) == -1);
		CHECK(info.getType(ModType::Zombie, "A:Old") == -1 && info.getType(ModType::Plant, "a:Rose") == -1);
		CHECK(info.getTypeCount(ModType::Zombie) == NUM_ZOMBIE_TYPES && info.getTypeAt(ModType::Zombie, 0) == ZOMBIE_NORMAL);
		CHECK(info.getTypeAt(ModType::Zombie, NUM_ZOMBIE_TYPES) < 0);
		for (int i = 0; i <= (int)ModType::GameMode; ++i)
		{
			auto kind = (ModType)i;
			for (int j = 0; j < info.getTypeCount(kind); ++j)
			{
				int type = info.getTypeAt(kind, j);
				CHECK(type >= 0 && info.getType(kind, info.getTypeName(kind, type)) == type);
			}
		}
		CHECK(gMiniGames.size() == 1 && info.getType(ModType::GameMode, "B:Sun") == NUM_GAME_MODES);
		CHECK(info.isInTag(ModType::GameMode, "shared:games", NUM_GAME_MODES));
		CHECK(ModTypeManager::ResolveBindings());
		CHECK(byName.Get() == first && byGame.Get() == NUM_GAME_MODES && !bySound.IsAvailable() && !optional.IsAvailable());
		CHECK(ModTypeManager::FindSoundKey("A:Bell") == ModTypeManager::FindSoundKey("A:Chime"));
		liveSound = 180;
		CHECK(bySound.Get() == 180 && info.getType(ModType::Sound, "A:Bell") == 180);
		CHECK(!strcmp(info.getTypeName(ModType::Sound, 180), "A:Chime"));
		CHECK(ModTypeManager::Bind(&a, ModType::Plant, "A:Missing", optional, true));
		CHECK(!ModTypeManager::ResolveBindings() && !optional.IsAvailable());
		struct Migration : IMissingMappingEvent
		{
			int calls = 0;
			const char* Remap(const MissingMapping& m) override
			{
				++calls;
				CHECK(ModResourceFiles::gOwner && ModResourceFiles::gOwner->mModId == "A");
				if (!strcmp(m.mOldName, "A:Flower")) return "A:Rose";
				if (!strcmp(m.mOldName, "A:Jump")) return "B:Sun";
				return nullptr;
			}
		} migration;
		CHECK(ModTypeManager::OnMissing(&a, &migration) && !ModTypeManager::OnMissing(&a, &migration));
		CHECK(ModTypeManager::FindSaved(ModType::Plant, "A:Old") == first);
		CHECK(ModTypeManager::FindSaved(ModType::Plant, "A:Rose") == first && !migration.calls);
		CHECK(ModTypeManager::FindSaved(ModType::Plant, "A:Flower") == first && migration.calls == 1);
		CHECK(ModTypeManager::FindSaved(ModType::GameMode, "A:Jump") < 0 && migration.calls == 2);
		CHECK(ModTypeManager::Find(ModType::Plant, "A:Flower") < 0 && !ModResourceFiles::gOwner);
		ModTypeManager::gMissingEvents.clear();

		auto dir = data + "\\userdata";
		CHECK(CreateDirectoryA(dir.c_str(), nullptr));
		auto& level = gMiniGames.front();
		auto previous = ModResourceManager::GameSaveId("B", "PreviousLevel");
		auto currentFile = dir + "\\fudimo_4_" + level.mSaveId + ".dat";
		auto previousFile = dir + "\\fudimo_4_" + previous + ".dat";
		SaveFile(previousFile, "keep");
		CHECK(SelectLevelSaveId(level, 4, data) == previous && SelectLevelSaveId(level, 5, data) == level.mSaveId);
		SaveFile(currentFile, "new");
		CHECK(SelectLevelSaveId(level, 4, data) == level.mSaveId);
		CHECK(RemoveTestPath(DeleteFileA, currentFile.c_str()) && RemoveTestPath(DeleteFileA, previousFile.c_str()));
		CHECK(RemoveTestPath(RemoveDirectoryA, dir.c_str()));
		puts("PASS: forward references, sound remap before device init, missing mapping fallback and renamed level save path");
		auto& game = gMiniGames.front();
		CHECK(game.mStartingSun == 425 && game.mSettings.mWavesPerFlag == 2 && game.mSettings.mShowShovel == 1);
		CHECK(game.mSeedTypes.size() == 2 && game.mSeedTypes[1] == first && game.mZombieTypes.size() == 2);
		MiniGameWave wave = {};
		wave.Add(ZOMBIE_FLAG);
		game.mMiniGame->PickZombieWave(nullptr, 0, wave);
		CHECK(wave.mCount == 1 && wave.mZombies[0] == ZOMBIE_FLAG);
		game.mMiniGame->PickZombieWave(nullptr, 1, wave);
		CHECK(wave.mCount == 4 && wave.mZombies[2] == ZOMBIE_NORMAL && wave.mZombies[3] == ZOMBIE_FLAG);
		puts("PASS: pack parsing, native and Mod IDs, aliases, tag cycles, optional entries, 3-wave game and invalid levels");

		std::string log;
		ModEvents modA("A", log), modB("B", log);
		Provider provider;
		CHECK(ModEventManager::Register<IModEvent>(ModEventManager::gModEvents, &a, &modA));
		CHECK(ModEventManager::Register<IModEvent>(ModEventManager::gModEvents, &b, &modB));
		CHECK(ModEventManager::RegisterInterface(&a, "Service", &provider));
		CHECK(!ModEventManager::RegisterInterface(&a, "Service", &modB));
		CHECK(info.getModInterface("A:Service", 1) == &provider && !info.getModInterface("A:Service", 2));
		CHECK(ModEventManager::RegisterCapability(&a, CapabilityTarget::Plant, "Extra", &provider));
		CHECK(info.getCapability(CapabilityTarget::Plant, &provider, "A:Extra", 1) == &provider);
		CHECK(!info.getCapability(CapabilityTarget::Plant, &a, "A:Extra", 1));
		CHECK(!info.getCapability(CapabilityTarget::Zombie, &provider, "A:Extra", 1));
		CHECK(!info.getCapability(CapabilityTarget::Plant, nullptr, "A:Extra", 1));
		CHECK(ModEventManager::Send(&a, "B", "Request", nullptr, 0));
		CHECK(!ModEventManager::Send(&a, "C", "Request", nullptr, 0) && !ModEventManager::Send(&a, "B", "Request", nullptr, 1));
		IPlantEvent firstEvent, secondEvent, thirdEvent;
		auto& plants = mgr.getIPlantEvents();
		plants = { &firstEvent, &secondEvent, &thirdEvent };
		for (auto p : plants) ModEventManager::Track(&a, p);
		CHECK(!ModEventManager::SetPriority(&b, &firstEvent, EventPriority::High));
		CHECK(ModEventManager::SetPriority(&a, &thirdEvent, EventPriority::High));
		Bonus bonus;
		CHECK(ModEventManager::Register<ILootModifier>(ModEventManager::gLootModifiers, &a, &bonus, EventPriority::Lowest));
		Damage damage, other;
		CHECK(ModEventManager::RegisterEntry(&a, "A:Rules", "Same", &damage));
		CHECK(ModEventManager::RegisterEntry(&b, "A:Rules", "Same", &other));
		CHECK(!ModEventManager::RegisterEntry(&b, "A:Rules", "Same", &other));
		CHECK(!ModEventManager::RegisterEntry(&b, "Invalid", "Same", &other));
		CHECK(!ModEventManager::RegisterEntry(&b, "A:Rules", "A:Spoof", &other));
		CHECK(info.getModEntryCount("A:Rules") == 2 && !strcmp(info.getModEntryName("A:Rules", 1), "B:Same"));
		CHECK(!info.getModEntryName("A:Rules", -1) && !info.getModEntryName("A:Rules", 2));
		CHECK(info.getModEntry("A:Rules", "A:Same", 1) == &damage && !info.getModEntry("A:Rules", "A:Same", 2));
		CHECK(info.getModEntry("A:Rules", "B:Same", 1) == &other && info.getModEntryCount("pvz:interfaces") == 1);
		Custom one(1), two(2), three(3), four(4, true), ignored(5), newer(6);
		CHECK(ModEventManager::RegisterCustom(&a, "A:Hit", &ignored, 1, EventPriority::Lowest));
		CHECK(ModEventManager::RegisterCustom(&b, "B:Other", &two, 1, EventPriority::Normal));
		CHECK(ModEventManager::RegisterCustom(&a, "A:Hit", &newer, 2, EventPriority::Highest));
		CHECK(ModEventManager::RegisterCustom(&b, "A:Hit", &three, 1, EventPriority::Normal));
		CHECK(ModEventManager::RegisterCustom(&a, "A:Hit", &four, 1, EventPriority::Normal));
		CHECK(ModEventManager::RegisterCustom(&a, "A:Hit", &one, 1, EventPriority::High));
		CHECK(!ModEventManager::RegisterCustom(&a, "A:Hit", &one, 1, EventPriority::Normal));
		CHECK(ModEventManager::Post("A:Hit", &damage) == ModEventResult::Invalid);
		ModEventManager::AfterRegistration(&info);
		CHECK(log == "ARBRRequestReply" && !ModResourceFiles::gOwner);
		CHECK(plants[0] == &thirdEvent && plants[1] == &firstEvent && plants[2] == &secondEvent);
		int origDamage = gProjectileDefinition[PROJECTILE_PEA].mDamage;
		int origCost = gPlantDefs[SEED_PEASHOOTER].mSeedCost, origLaunch = gPlantDefs[first].mLaunchRate;
		CHECK(!ModDataManager::Reload());
		ModDataManager::ApplyDefinitions();
		ModEventManager::AfterDefinitions(&info);
		CHECK(info.getPlantDefinition(first)->mSeedCost == 90 && info.getPlantDefinition(first)->mLaunchRate == 77);
		CHECK(info.getPlantDefinition(SEED_PEASHOOTER)->mRefreshTime == 30 && !info.getPlantDefinition(NUM_SEED_TYPES));
		CHECK(info.getProjectileDefinition(PROJECTILE_PEA)->mDamage == 32 && !info.getProjectileDefinition(NUM_PROJECTILES));
		CHECK(info.getZombieDefinition(ZOMBIE_FLAG)->mPickWeight == 400 && info.getZombieDefinition(ZOMBIE_FLAG)->mFirstAllowedWave == 2);
		CHECK(info.getZombieDefinition(ZOMBIE_NORMAL)->mZombieValue == 4 && !info.getZombieDefinition(-1));
		auto z = (Zombie*)calloc(1, sizeof(Zombie));
		z->mBoard = (Board*)calloc(1, sizeof(Board));
		// 原版 AddCoin 在对象池不可用时不能调用。
		CHECK(ModLoot::Drop(z, 123, 456) && drops.empty());
		z->mBoard->mCoins.DataArrayInitialize(1, "drops");
		CHECK(ModLoot::Drop(z, 123, 456));
		CHECK((drops == std::vector<CoinType>{ COIN_SILVER, COIN_SILVER, COIN_GOLD }));
		z->mBoard->mCoins.DataArrayDispose();
		free(z->mBoard);
		free(z);
		ModEventManager::LoadingCompleted(nullptr);
		CHECK(ModEventManager::Post("A:Hit", &damage) == ModEventResult::Cancelled && damage.value == 1234);
		CHECK(ModEventManager::Post("A:Unused", &damage) == ModEventResult::Continue);
		CHECK(ModEventManager::Post("A:Hit", nullptr) == ModEventResult::Invalid && !ModResourceFiles::gOwner);
		EventSubscriptions(a, b, info);
		puts("PASS: per-owner custom entries, data sections, nested events, cancellation and minimum versions");
		CHECK(log == "ARBRRequestReplyADBDALBL");
		CHECK(ModConfigManager::Reload() && feature && rate == 5 && factor == 1.125f);
		SaveFile(cfgA, "[Config]\nRate=9\nFeature=false\n[Keys]\nHelp=0\n");
		for (auto text : { "[Config]\nFactor=nan\n", "[Config]\nFactor=3\n", "[Config]\nFactor=1\nFactor=0\n",
			"[Config]\nName=Text too long\n", "broken" })
		{
			SaveFile(cfgB, text);
			CHECK(!ModConfigManager::Reload());
			CHECK(feature && rate == 5 && factor == 1.125f && info.getKeyBinding("A:Help") == VK_F8);
		}
		SaveFile(cfgB, "[Config]\nFactor=0.5\nName=changed\nUnknown=ignored\n");
		CHECK(ModConfigManager::Reload() && !feature && rate == 9 && factor == 0.5f && !strcmp(name, "changed"));
		CHECK(info.getKeyBinding("A:Help") == 0 && log == "ARBRRequestReplyADBDALBLACBCACBC");

		// 允许改数值和掉落，不允许在局内重新分配类型、关卡或调用 Mod 的数据段读取器。
		auto cost = [&] { return info.getPlantDefinition(SEED_PEASHOOTER)->mSeedCost; };
		auto damageValue = [&] { return info.getProjectileDefinition(PROJECTILE_PEA)->mDamage; };
		auto expectDrops = [&](std::vector<CoinType> coins) {
			bonus.expected = (int)coins.size() - 1;
			drops.clear();
			auto zombie = (Zombie*)calloc(1, sizeof(Zombie));
			zombie->mBoard = (Board*)calloc(1, sizeof(Board));
			zombie->mBoard->mCoins.DataArrayInitialize(1, "drops");
			CHECK(ModLoot::Drop(zombie, 123, 456) && drops == coins);
			zombie->mBoard->mCoins.DataArrayDispose();
			free(zombie->mBoard);
			free(zombie);
		};
		CHECK(!ModDataManager::Reload());
		const auto fixed = rules.substr(0, rules.find("[Plant.Cost]")) + rules.substr(rules.find("[MiniGame.Sun]"));
		const auto changes = "[Plant.Cost]\n#shared:peas=110\n[Projectile.Damage]\npvz:PROJECTILE_PEA=44\n";
		SaveFile(fileA, "[Plant.Cost]\npvz:SEED_PEASHOOTER=45\n[Loot]\npvz:ZOMBIE_NORMAL=pvz:COIN_SUN,10000,1\n");
		for (auto bad : { "broken\n", "[Plant.Cost]\npvz:SEED_PEASHOOTER=-1\n",
			"[Loot]\npvz:ZOMBIE_NORMAL=pvz:COIN_TROPHY\n", "[Tag.Plant]\nB:more=A:Rose\n",
			"[MiniGame.X]\nName=Foo\n", "[NewPlant.Foo]\nCost=1\n", "[A:Rewards]\nPrize=X\n" })
		{
			SaveFile(file, fixed + changes + bad);
			CHECK(!ModDataManager::Reload() && cost() == 75 && damageValue() == 32);
			CHECK(modA.reloaded == 0 && modB.reloaded == 0);
		}
		CHECK(RemoveTestPath(DeleteFileA, file.c_str()) && !ModDataManager::Reload());
		expectDrops({ COIN_SILVER, COIN_SILVER, COIN_GOLD });
		SaveFile(file, "; comment\n" + fixed + changes);
		bool threadOK = true;
		std::thread worker([&] { threadOK = ModDataManager::Reload(); });
		worker.join();
		CHECK(!threadOK && cost() == 75);
		gPlantDefs[SEED_PEASHOOTER].mSeedCost = 101; // 模拟其他 DLL 修改
		CHECK(!ModDataManager::Reload() && damageValue() == 32 && cost() == 101);
		gPlantDefs[SEED_PEASHOOTER].mSeedCost = 75;
		CHECK(ModDataManager::Reload() && cost() == 110 && damageValue() == 44);
		CHECK(info.getPlantDefinition(first)->mSeedCost == 110 && info.getPlantDefinition(first)->mLaunchRate == origLaunch);
		expectDrops({ COIN_SUN, COIN_GOLD });
		SaveFile(file, fixed);
		CHECK(ModDataManager::Reload() && cost() == 45 && damageValue() == origDamage);
		SaveFile(fileA, "[Zombie.Value]\npvz:ZOMBIE_FLAG=9\n");
		int before = info.getZombieDefinition(ZOMBIE_FLAG)->mZombieValue;
		CHECK(ModDataManager::Reload() && cost() == origCost && info.getZombieDefinition(ZOMBIE_FLAG)->mZombieValue == 9);
		SaveFile(fileA, "");
		CHECK(ModDataManager::Reload() && info.getZombieDefinition(ZOMBIE_FLAG)->mZombieValue == before);
		CHECK(modA.reloaded == 4 && modB.reloaded == 4 && reader.calls == 1 && gMiniGames.size() == 1);
		CHECK(live.value == 0);
		a.mDataPriority = 25;
		SaveFile(fileA, "[Plant.Cost]\npvz:SEED_PEASHOOTER=85\n[A:Live]\nPower=5\nSeed=pvz:SEED_PEASHOOTER\n");
		SaveFile(file, fixed + "[A:Live]\nPower=8\n" + changes);
		CHECK(ModDataManager::Reload() && live.value == 5 && cost() == 85);
		a.mDataPriority = 0;
		CHECK(ModDataManager::Reload() && live.value == 8 && cost() == 110);
		for (auto bad : { "Power=101", "Power=7x", "Power=0", "Power=12", "Power=13", "Power=17", "Power=4\nPower=2",
			"Power=6\nSeed=A:Absent", "Unknown=2", "Seed=pvz:SEED_PEASHOOTER", "Power=3\n[Zombie.Value ? x(]\nFoo=0",
			"Power=4\n[Zombie.Value ? false && mod(\"A[9,1)\")]\nFoo=2" })
		{
			auto undo = live.undo;
			SaveFile(file, fixed + "[A:Live]\n" + bad + "\n");
			CHECK(!ModDataManager::Reload() && live.value == 8 && cost() == 110 && live.undo == undo + 1);
		}
		SaveFile(file, fixed);
		SaveFile(fileA, "");
		CHECK(ModDataManager::Reload() && !live.value && cost() == origCost);
		auto lateData = root + "\\data", lateFile = lateData + "\\Fudimo.ini";
		CHECK(CreateDirectoryA(lateData.c_str(), nullptr));
		SaveFile(lateFile, "[NewPlant.Late]\nBase=pvz:SEED_PEASHOOTER\n");
		CHECK(!ModDataManager::Reload() && !live.value && cost() == origCost);
		CHECK(RemoveTestPath(DeleteFileA, lateFile.c_str()) && ModDataManager::Reload());
		SaveFile(lateFile, "[Plant.Cost]\npvz:SEED_PEASHOOTER=58\n[A:Live]\nPower=14\n");
		CHECK(ModDataManager::Reload() && live.value == 14 && cost() == 58);
		CHECK(RemoveTestPath(DeleteFileA, lateFile.c_str()) && !ModDataManager::Reload() && live.value == 14 && cost() == 58);
		SaveFile(lateFile, "");
		CHECK(ModDataManager::Reload() && !live.value && cost() == origCost);
		CHECK(RemoveTestPath(DeleteFileA, lateFile.c_str()) && RemoveTestPath(RemoveDirectoryA, lateData.c_str()));
		ModDataManager::gLiveReaders.clear();
		puts("PASS: typed data codecs, nested conditions, priorities, custom validation, reload rollback and removal");
		expectDrops({ COIN_GOLD });
		CHECK(RemoveTestPath(DeleteFileA, fileA.c_str()) && RemoveTestPath(RemoveDirectoryA, dataA.c_str()));
		puts("PASS: transactional data reload across two packs, rollback, conflict, original fields, loot, restart and thread checks");
		ResourcePacks(a, b, info);
		ModEventManager::Shutdown(nullptr);
		CHECK(!ModDataManager::Reload());
		CHECK(ModEventManager::Post("A:Hit", &damage) == ModEventResult::Invalid);
		CHECK(log.ends_with("BSAS") && !ModConfigManager::Reload());
		puts("PASS: IMC copy/order, lifecycle, priorities, capabilities, loot, definition overlays, atomic config and bindings");

		gMiniGames.clear();
		ModDataManager::gGames.clear();
		ModDataManager::gOverrides.clear();
		PackObjects(mgr, file);
		PackMaps(mgr, file);

		for (const auto& p : { cfgA, cfgB, file, manifest }) CHECK(RemoveTestPath(DeleteFileA, p.c_str()));
		for (const auto& p : { data, a.mDllDirectory, b.mDllDirectory, root }) CHECK(RemoveTestPath(RemoveDirectoryA, p.c_str()));
		gMiniGames.clear();
		ModDataManager::gGames.clear();
		ModDataManager::gOverrides.clear();
		ModDataManager::gRules.clear();
		ModDataManager::gGridItems.clear();
		ModDataManager::gCards.clear();
		ModDataManager::gLawnMowers.clear();
		ModDataManager::gCoins.clear();
		ModDataManager::gOriginal.clear();
		ModDataManager::gPlants.clear();
		ModDataManager::gZombies.clear();
		ModDataManager::gProjectiles.clear();
		ModEventManager::gModEvents.clear();
		ModEventManager::gLootModifiers.clear();
		ModRegistry<Damage> typed{ "A:DamageTable", "A:Damage" };
		CHECK(!info.IsRegistryFrozen());
		CHECK(ModEventManager::RegisterEntry(&b, typed.mName, "Hit", &damage, typed.mContract));
		CHECK(!info.getRegistryEntry(typed, "B:Hit"));
		CHECK(!ModEventManager::CreateRegistry(&b, typed.mName, typed.mContract, 1));
		CHECK(ModEventManager::CreateRegistry(&a, typed.mName, typed.mContract, 1));
		CHECK(!ModEventManager::CreateRegistry(&a, typed.mName, typed.mContract, 1));
		CHECK(!ModEventManager::RegisterEntry(&a, typed.mName, "Bad", &damage, "A:Wrong"));
		CHECK(!ModEventManager::RegisterEntry(&a, typed.mName, "Raw", &damage));
		CHECK(!ModEventManager::FindEntry(typed.mName, "B:Hit", 1, "A:Wrong"));
		CHECK(!ModEventManager::FindEntry(typed.mName, "B:Hit", 2, typed.mContract));
		CHECK(ModEventManager::FreezeRegistry() && info.IsRegistryFrozen());
		CHECK(info.getRegistryEntry(typed, "B:Hit") == &damage);
		CHECK(!ModEventManager::RegisterEntry(&b, typed.mName, "Late", &damage, typed.mContract));
		ModEventManager::gFrozen = false;
		ModEventManager::gShuttingDown = false;
		ModEventManager::gObjectEvents.clear();
		ModEventManager::gGroups.clear();
		ModTypeManager::gSoundKeys.clear();
		ModTypeManager::gSoundIds.clear();
		ModTypeManager::gSoundIndex.clear();
		ModEventManager::gCustom.clear();
		ModDataManager::gReaders.clear();
		ModEventManager::gProviders.clear();
		ModTypeManager::gAliases.clear();
		ModTypeManager::gOldNames.clear();
		ModTypeManager::gTagEntries.clear();
		ModTypeManager::gTags.clear();
		ModTypeManager::gDefinitionsReady = false;
		ModConfigManager::gSettings.clear();
		ModConfigManager::gBindings.clear();
		ModConfigManager::gKeys.clear();
		gModManager = nullptr;
	}
}

#ifdef PVZ_TEST_ARRAY_DLL
extern "C" __declspec(dllexport) void RunPlantBindingTest(void (*client)(IModInformation*, ReanimatorCache*))
{
	ModManager mgr;
	gModManager = &mgr;
	auto& mod = mgr.getMods().emplace_back();
	mod.mModId = "ExampleMod";
	mod.mNewPlantStartType = SEED_ZOMBIE_IMP + 1;
	mod.mNewPlantCount = 2;
	NamedType<INewPlant> first("Other"), second("BoundPea");
	mgr.getINewPlants() = { &first, &second };
	auto cache = (ReanimatorCache*)calloc(1, sizeof(ReanimatorCache));
	auto& images = ReanimatorCacheHook::mFrames[cache].mPlants;
	images.resize(2);
	ModTypeManager::Init();
	FudimoIModInformation info;
	client(&info, cache);
	CHECK(!images[0] && images[1] == (Sexy::MemoryImage*)0x2468);
	ReanimatorCacheHook::mFrames.erase(cache);
	free(cache);
	gModManager = nullptr;
}
#endif
