// The loader keeps raw arrays. Use the SDK views directly over the same 1051 storage.
#include "ModManager/PVZArray.cpp"
#include "ModManager/ChallengePageTabs.h"
static ChallengePageTabs testPageTabs(10);
static Sexy::ButtonWidget* testExtraTabs[ChallengePageTabs::MOD_TABS_PER_GROUP - MAX_CHALLANGE_PAGES];
Sexy::ButtonWidget** ChallengeHook::GetPageButton(ChallengeScreen* screen, int page)
{
	int i = testPageTabs.GetButtonIndex(page);
	if (i < 0) return nullptr;
	return i < MAX_CHALLANGE_PAGES ? &screen->mPageButton[i] : &testExtraTabs[i - MAX_CHALLANGE_PAGES];
}
int SeedChooserScreenHook::GetSeedCount() { return SEED_ZOMBIE_IMP + 4; }
int ChallengeHook::GetModButtonIndex(ChallengeScreen*, int i) { return i == 40 ? 15 : -1; }
FudimoIModResource* ModManager::getIModResource() { return nullptr; }
int FudimoIModResource::GetFoleyCapacity(const TodFoley*) const { return MAX_FOLEY_TYPES; }

static unsigned char* testSourcePage;
void* ModSoundManager::GetSourcePage(Sexy::DSoundManager* manager, int i)
{
	if (i < 256) return manager;
	return i < 512 ? testSourcePage : nullptr;
}

namespace ArrayTest
{
	using PVZArray::Member;

	static void TestSharedFrames(ReanimatorCache* cache)
	{
		using Cache = ReanimatorCacheHook;
		struct PlantArt : INewPlant
		{
			int calls = 0;
			PlantDefinition GetPlantDef() override { return {}; }
			Sexy::Image* GetCachedImage(SeedType type, DrawVariation variation) override
			{
				++calls;
				CHECK(type == SEED_ZOMBIE_IMP + 1);
				return variation == VARIATION_NORMAL ? (Sexy::Image*)111 : nullptr;
			}
		} plant;
		struct ZombieArt : INewZombie
		{
			int calls = 0, version = 4;
			ZombieDefinition GetZombieDefinition() override { return {}; }
			int GetVTableVersion() override { return version; }
			Sexy::Image* GetCachedImage(ZombieType type) override
			{
				++calls;
				return type == 34 ? (Sexy::Image*)222 : nullptr;
			}
		} art, legacy;
		struct MowerArt : INewLawnMower
		{
			int calls = 0;
			Sexy::Image* GetCachedImage(LawnMowerType type) override
			{
				++calls;
				CHECK(type == NUM_MOWER_TYPES);
				return (Sexy::Image*)333;
			}
		} mower;
		legacy.version = 3;
		std::vector<INewPlant*> plants{ &plant };
		std::vector<INewZombie*> zombies{ &legacy, &art, &art };
		std::vector<INewLawnMower*> mowers{ &mower };
		auto type = (SeedType)(SEED_ZOMBIE_IMP + 1);
		for (int i = 0; i < 3; ++i)
		{
			auto p = Cache::Resolve(Cache::GetImage(cache, Member::PlantImages, type), [&] {
				CHECK(Cache::CustomImage(plants, SEED_ZOMBIE_IMP + 1, type, VARIATION_NORMAL) == (Sexy::Image*)111);
				return (Sexy::MemoryImage*)112;
			});
			auto m = Cache::Resolve(Cache::GetImage(cache, Member::LawnMowerImages, NUM_MOWER_TYPES), [&] {
				CHECK(Cache::CustomImage(mowers, NUM_MOWER_TYPES, NUM_MOWER_TYPES) == (Sexy::Image*)333);
				return (Sexy::MemoryImage*)334;
			});
			CHECK(p == (Sexy::MemoryImage*)112 && m == (Sexy::MemoryImage*)334);
		}
		CHECK(plant.calls == 1 && mower.calls == 1);
		struct NestedArt : INewPlant
		{
			std::vector<INewPlant*> providers;
			int calls = 0;
			PlantDefinition GetPlantDef() override { return {}; }
			Sexy::Image* GetCachedImage(SeedType id, DrawVariation variation) override
			{
				CHECK(++calls <= 2 && Cache::IsRequested(id, variation));
				CHECK(!Cache::CustomImage(providers, SEED_ZOMBIE_IMP + 1, id, VARIATION_NORMAL));
				CHECK(!Cache::IsRequested((ZombieType)id));
				if (variation == VARIATION_NORMAL)
					return Cache::CustomImage(providers, SEED_ZOMBIE_IMP + 1, id, VARIATION_IMITATER);
				return (Sexy::Image*)555;
			}
		} nested;
		nested.providers.push_back(&nested);
		CHECK(Cache::CustomImage(nested.providers, SEED_ZOMBIE_IMP + 1, type, VARIATION_NORMAL) == (Sexy::Image*)555);
		CHECK(nested.calls == 2 && !Cache::IsRequested(type) && !Cache::IsRequested(type, VARIATION_IMITATER));
		CHECK(!Cache::CustomImage(plants, SEED_ZOMBIE_IMP + 1, type, VARIATION_IMITATER) && plant.calls == 2);
		CHECK(Cache::IsPolePose(34, 36, 0x403176) && !Cache::IsPolePose(34, 36, 0));
		CHECK(Cache::IsPolePose(34, 34, 0) && !Cache::IsPolePose(33, 36, 0x403176));
		auto get = [&](int id) { return Cache::CustomImage(zombies, NUM_ZOMBIE_TYPES, (ZombieType)id); };
		CHECK(!get(32) && !get(33) && !get(35) && !get(36));
		CHECK(!legacy.calls && art.calls == 1);
		auto other = (ReanimatorCache*)calloc(1, sizeof(ReanimatorCache));
		CHECK(!Cache::GetImage(other, Member::ZombieImages, 34, false));
		constexpr int count = 70003;
		Cache::mFrames[other].Resize(count, count, count);
		CHECK(Cache::GetImage(other, Member::PlantImages, SEED_ZOMBIE_IMP + count));
		CHECK(Cache::GetImage(other, Member::LawnMowerImages, NUM_MOWER_TYPES + count - 1));
		CHECK(Cache::GetImage(other, Member::ZombieImages, NUM_ZOMBIE_TYPES + count - 1));
		CHECK(!Cache::GetImage(other, Member::ZombieImages, NUM_ZOMBIE_TYPES + count));
		for (int i = 0; i < 2; ++i)
			CHECK(Cache::Resolve(Cache::GetImage(other, Member::ZombieImages, 34, false), [&] {
				CHECK(get(34) == (Sexy::Image*)222);
				return (Sexy::MemoryImage*)223;
			}) == (Sexy::MemoryImage*)223);
		CHECK(art.calls == 2 && !other->mZombieImages[34]);
		Cache::mFrames.erase(other);
		free(other);

		for (int initial : { -1, 0, 4, 34, 12345 })
		{
			ZombieDefinition def{};
			ZombieAllowedLevels levels{};
			def.mZombieType = (ZombieType)initial;
			def.mReanimationType = (ReanimationType)NUM_REANIMS;
			def.mPickWeight = 73;
			PrepareZombieDefinition((ZombieType)34, def, levels, NUM_REANIMS + 1);
			CHECK(def.mZombieType == 34 && levels.mZombieType == 34 && def.mPickWeight == 73);
			CHECK(def.mReanimationType == NUM_REANIMS && def.mZombieValue == 1);
			for (auto allowed : levels.mAllowedOnLevel) CHECK(allowed == 1);
			PrepareZombieDefinition((ZombieType)34, def, levels, NUM_REANIMS);
			CHECK(def.mReanimationType == REANIM_ZOMBIE);
			def.mReanimationType = REANIM_NONE;
			PrepareZombieDefinition((ZombieType)34, def, levels, NUM_REANIMS);
			CHECK(def.mReanimationType == REANIM_NONE);
		}
		auto saved = std::move(gAlmanacZombies);
		gAlmanacZombies.clear();
		for (int i = 0; i < 100; ++i)
			if (i != 1) gAlmanacZombies.push_back((ZombieType)(NUM_ZOMBIE_TYPES + i));
		CHECK(NewZombieManager::GetRegisteredCount() == 99);
		CHECK(NewZombieManager::GetRegisteredType(0) == 33 && NewZombieManager::GetRegisteredType(25) == 59);
		CHECK(NewZombieManager::GetRegisteredType(98) == 132 && NewZombieManager::GetRegisteredType(99) == ZOMBIE_INVALID);
		gAlmanacZombies = std::move(saved);
	}

	template<Member M, class T, int N>
	static auto& List(T (&items)[N])
	{
		using View = PVZArray::ListView<M, T, N>;
		static_assert(sizeof(View) == sizeof(items) && alignof(View) == alignof(T));
		return *reinterpret_cast<View*>(items);
	}

	template<Member M, class T, int X, int Y>
	static auto& Grid(T (&items)[X][Y])
	{
		using View = PVZArray::GridView<M, T, X, Y>;
		static_assert(sizeof(View) == sizeof(items) && alignof(View) == alignof(T));
		return *reinterpret_cast<View*>(items);
	}

	static void TestPicker()
	{
		struct GuardedPicker
		{
			int before = -10;
			ZombiePicker picker;
			int after = -20;
		} local;
		auto& p = local.picker;
		auto& wave = List<Member::ZombieTypeCount>(p.mZombieTypeCount);
		auto& all = List<Member::AllWavesZombieTypeCount>(p.mAllWavesZombieTypeCount);
		int count = gZombieTypeCount;
		gZombieTypeCount = NUM_ZOMBIE_TYPES;
		PVZArray::InitModZombiePicker(&p, nullptr);
		CHECK(PVZArray::PrepareZombiePicker(&p) == &p && !wave.Contains(NUM_ZOMBIE_TYPES));
		wave[0] = 1;
		all[32] = 2;
		p.mZombieCount = 3;
		p.mZombiePoints = 4;
		gZombieTypeCount = count;
		CHECK(wave[0] == 1 && all[32] == 2 && !wave[33] && !all[33]);
		wave[count - 1] = 5;
		all[count - 1] = 6;
		all[0] = 7;
		wave[count] = 8;
		CHECK(!all.Contains(count) && all[0] == 7);
		auto buffer = (int*)PVZArray::PrepareZombiePicker(&p);
		CHECK(buffer != (int*)&p && buffer[0] == 3 && buffer[1] == 4);
		CHECK(buffer[1 + count] == 5 && buffer[1 + 2 * count] == 6 && buffer[2 + count] == 7);
		ZombiePicker copy;
		PVZArray::InitModZombiePicker(&copy, nullptr);
		PVZArray::InitModZombiePicker(&copy, &p);
		CHECK(copy.mZombiePoints == 4 && List<Member::ZombieTypeCount>(copy.mZombieTypeCount)[count - 1] == 5);
		List<Member::AllWavesZombieTypeCount>(copy.mAllWavesZombieTypeCount)[0] = 888;
		CHECK(all[0] == 7);
		ResetPickerWave(&p);
		CHECK(!p.mZombieCount && !p.mZombiePoints && !wave[count - 1] && all[0] == 7);
		ResetPickerTotals(&p);
		CHECK(!all[0] && !all[count - 1] && local.before == -10 && local.after == -20);
		PVZArray::FreeModZombiePicker(&copy);
		PVZArray::FreeModZombiePicker(&p);
		CHECK(gModPickers.empty());

		// Game-side callers already use an expanded stack. Never allocate another copy.
		std::vector<int> packed(2 + 2 * count);
		auto native = reinterpret_cast<ZombiePicker*>(packed.data());
		List<Member::ZombieTypeCount>(native->mZombieTypeCount)[count - 1] = 9;
		List<Member::AllWavesZombieTypeCount>(native->mAllWavesZombieTypeCount)[0] = 10;
		CHECK(PVZArray::PrepareZombiePicker(native) == native && packed[1 + count] == 9 && packed[2 + count] == 10);
		CHECK(gModPickers.empty());
		puts("PASS: 33/133 zombie picker counts, game stack, Mod stack guards, copy and per-wave reset");
	}

	static void TestBoard()
	{
		auto b = (Board*)calloc(1, sizeof(Board));
		auto& ground = Grid<Member::GridSquareType>(b->mGridSquareType);
		auto& look = Grid<Member::GridCelLook>(b->mGridCelLook);
		auto& offset = Grid<Member::GridCelOffset>(b->mGridCelOffset);
		auto& fog = Grid<Member::GridCelFog>(b->mGridCelFog);
		auto& row = List<Member::PlantRow>(b->mPlantRow);
		auto& pick = List<Member::RowPickingArray>(b->mRowPickingArray);
		auto& allowed = List<Member::ZombieAllowed>(b->mZombieAllowed);
		CHECK(ground.Contains(8, 5) && !ground.Contains(0, 6) && !ground.Contains(9, 0));
		ground[1][0] = GRIDSQUARE_GRASS;
		ground[0][6] = GRIDSQUARE_POOL;
		ground[9][0] = GRIDSQUARE_HIGH_GROUND;
		look[9][0] = 1;
		look[-1][0] = 2;
		CHECK(b->mGridSquareType[1][0] == GRIDSQUARE_GRASS && !look[0][0] && !offset[0][0][0]);
		CHECK(ground[0][6] == GRIDSQUARE_NONE && !look[-1][0]);
		CHECK(fog.Contains(0, 6) && !fog.Contains(0, 7));
		for (int i : { 0, 99, 100, 132 }) allowed[i] = true;
		allowed[133] = true;
		CHECK(allowed[0] && b->mZombieAllowed[99] && !allowed[133]);
		CHECK(NewZombieManager::GetExtraZombieAllowed(b)[32]);
		allowed[100] = false;
		allowed[101] = allowed[132];
		CHECK(!allowed[100] && allowed[101] && !allowed.Contains(INT_MAX));
		NewZombieManager::FreeExtraZombieAllowed(b);

		ModMiniGameInfo info;
		LawnMapDefinition def;
		def.mRows = 8;
		def.mColumns = 12;
		CHECK(info.mMap.Build(def, BACKGROUND_1_DAY));
		gGame.mInfo = &info;
		gGame.mBoard = b;
		auto& map = gGame.mMap;
		map = info.mMap;
		map.Bind(b);
		const auto& readGround = ground;
		const auto& readOffset = offset;
		static_assert(std::is_same_v<decltype(readGround[0][0]), GridSquareType>);
		static_assert(std::is_same_v<decltype(readOffset[0][0][0]), const int&>);
		CHECK(!map.HasPool() && ground.Contains(0, 6) && !ground.Contains(12, 0));
		ground[0][6] = GRIDSQUARE_POOL;
		CHECK(map.HasPool() && readGround[1][0] == GRIDSQUARE_GRASS && map.Ground(0, 6) == GRIDSQUARE_POOL);
		ground[8][5] = ground[0][6];
		CHECK(b->mGridSquareType[8][5] == GRIDSQUARE_POOL);
		ground[0][6] = ground[8][5] = GRIDSQUARE_GRASS;
		CHECK(!map.HasPool());
		row[1] = PLANTROW_POOL;
		CHECK(map.HasPool() && b->mPlantRow[1] == PLANTROW_POOL);
		row[1] = PLANTROW_NORMAL;
		row[7] = PLANTROW_POOL;
		CHECK(map.HasPool() && map.Row(7) == PLANTROW_POOL);
		ground[11][7] = GRIDSQUARE_DIRT;
		auto t = map.Tile(11, 7);
		t.mType = 234;
		t.mCanPlant = false;
		CHECK(map.SetTile(11, 7, t));
		ground[11][7] = GRIDSQUARE_GRASS;
		CHECK(map.Tile(11, 7).mType == 234 && !map.Tile(11, 7).mCanPlant);
		for (int x = 0; x < 12; ++x)
		{
			for (int y = 0; y < 8; ++y)
			{
				look[x][y] = x * 8 + y;
				offset[x][y][0] = x;
				offset[x][y][1] = -y;
			}
			for (int y = 0; y <= 8; ++y) fog[x][y] = x * 9 + y;
		}
		CHECK(fog[0][6] == 6 && b->mGridCelFog[0][6] == 6 && fog[0][7] == 7);
		CHECK(fog.Contains(11, 8) && !fog.Contains(11, 9) && !offset.Contains(11, 8));
		fog[11][9] = 20;
		offset[12][0][1] = 300;
		List<Member::WaveRowGotLawnMowered>(b->mWaveRowGotLawnMowered)[7] = 6;
		List<Member::IceMinX>(b->mIceMinX)[7] = 499;
		List<Member::IceTimer>(b->mIceTimer)[7] = 15;
		List<Member::IceParticleID>(b->mIceParticleID)[7] = (ParticleSystemID)91;
		auto& flame = Grid<Member::FwooshID>(b->mFwooshID);
		flame[7][11] = (ReanimationID)92;
		CHECK(!flame.Contains(0, 12) && pick[7].mItem == 7);
		pick[0].mWeight = 0.25f;
		pick[7].mLastPicked = 3.75f;
		CHECK(map.mPicks[0].mWeight == 0.25f && map.mMowered[7] == 6);
		map.SetZoom(0.6f, 40, 80);
		bytes.clear();
		SaveGameContext save = {};
		MiniGameManager::SyncGame(&save, b);
		CHECK(!save.mFailed && *(int*)bytes.data() == MG05);
		gLoad.mInfo = &info;
		gLoad.mBoard = b;
		auto end = bytes.back();
		bytes.pop_back();
		auto load = Reader();
		MiniGameManager::SyncGame(&load, b);
		CHECK(load.mFailed);
		bytes.push_back(end);
		load = Reader();
		MiniGameManager::SyncGame(&load, b);
		CHECK(!load.mFailed && load.mBuffer.mReadBitPos == bytes.size() * 8);
		map = gLoad.mMap;
		map.Bind(b);
		CHECK(map.GetZoom() == 0.6f && row[7] == PLANTROW_POOL && map.HasPool());
		CHECK(map.IceTimer(7) == 15 && map.IceMinX(7) == 499 && (int)map.IceParticle(7) == 91);
		CHECK((int)flame[7][11] == 92 && pick[7].mLastPicked == 3.75f && pick[0].mWeight == 0.25f);
		for (int x = 0; x < 12; ++x)
			for (int y = 0; y <= 8; ++y)
			{
				CHECK(fog[x][y] == x * 9 + y);
				if (y == 8) continue;
				CHECK(look[x][y] == x * 8 + y && readOffset[x][y][0] == x && readOffset[x][y][1] == -y);
			}
		def.mRows = 2;
		def.mColumns = 3;
		CHECK(map.Build(def, BACKGROUND_1_DAY));
		map.Bind(b);
		CHECK(!ground.Contains(3, 0) && !row.Contains(2) && fog.Contains(2, 2) && !fog.Contains(2, 3));
		row[0] = PLANTROW_DIRT;
		row[1] = PLANTROW_DIRT;
		CHECK(row[0] == PLANTROW_DIRT && row[1] == PLANTROW_NORMAL && map.HasLane());
		CHECK(map.SetRow(1, PLANTROW_DIRT, true) && !map.HasLane());
		CHECK(map.SetRow(0, PLANTROW_NORMAL, true) && map.HasLane());
		def.mRows = 19;
		CHECK(map.Build(def, BACKGROUND_1_DAY));
		map.Bind(b);
		for (int i = 0; i < 19; ++i)
		{
			auto& timer = List<Member::IceTimer>(b->mIceTimer)[i];
			CHECK((uintptr_t)&timer - 0x18 == (uintptr_t)&map.IceMinX(i));
			CHECK((uintptr_t)&timer + 0x18 == (uintptr_t)&map.IceParticle(i));
			timer = i + 1;
			map.IceMinX(i) = 500 - i;
			map.IceParticle(i) = (ParticleSystemID)(200 + i);
		}
		for (int i = 0; i < 19; ++i)
			CHECK(map.IceTimer(i) == i + 1 && map.IceMinX(i) == 500 - i && (int)map.IceParticle(i) == 200 + i);
		gGame = {};
		gLoad = {};
		free(b);
		bytes.clear();
		puts("PASS: SDK views, native/small/12x8 maps, 108 fog cells, guards, row state, MG05 and truncation");
	}

	static std::string TestRecords(PlayerInfo* player)
	{
		// Run the real INI path in an isolated per-process directory.
		char temp[MAX_PATH] = {};
		CHECK(GetTempPathA(MAX_PATH, temp));
		std::string root = std::string(temp) + "PVZArray-" + std::to_string(GetCurrentProcessId()) +
			"-" + std::to_string(GetTickCount64());
		CHECK(CreateDirectoryA(root.c_str(), nullptr));
		CHECK(SetEnvironmentVariableA("LOCALAPPDATA", root.c_str()));
		std::string dir = root + "\\Fudimo_PVZModLoader";
		CHECK(GetRecordFile() == dir + "\\MiniGames.ini");
		auto& records = List<Member::ChallengeRecords>(player->mChallengeRecords);
		const int first = NUM_CHALLENGE_MODES, last = first + 150;
		CHECK(records.Contains(last) && !records.Contains(last + 1));
		records[first - 1] = 1;
		records[first] = 4;
		records[last] = 300;
		++records[last];
		records[99] = 9;
		records[last + 1] = 10;
		CHECK(player->mChallengeRecords[first - 1] == 1 && player->mChallengeRecords[99] == 123);
		gRecords.clear();
		CHECK(records[first] == 4 && records[99] == 9 && records[last] == 301 && !records[last + 1]);
		++player->mId;
		CHECK(!records[last]);
		records[last] = 8;
		--player->mId;
		records[last] = 0;
		gRecords.clear();
		CHECK(!records[last] && records[first] == 4);
		puts("PASS: per-player and per-level custom records, native indexes, score update, INI reload and reset");
		return root; // The level-award test uses the same isolated profile.
	}

	static void CleanRecords(const std::string& root)
	{
		std::string dir = root + "\\Fudimo_PVZModLoader";
		CHECK(GetRecordFile() == dir + "\\MiniGames.ini");
		CHECK(RemoveTestPath(DeleteFileA, GetRecordFile().c_str()));
		CHECK(RemoveTestPath(RemoveDirectoryA, dir.c_str()) && RemoveTestPath(RemoveDirectoryA, root.c_str()));
	}

	static void TestOtherFields()
	{
		auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
		auto screen = (SeedChooserScreen*)calloc(1, sizeof(SeedChooserScreen) +
			(SeedChooserScreenHook::GetSeedCount() - NUM_SEED_TYPES) * sizeof(ChosenSeed));
		auto& seeds = List<Member::ChosenSeeds>(screen->mChosenSeeds);
		CHECK(!seeds.Contains(NUM_SEED_TYPES));
		screen->mApp = app;
		app->mSeedChooserScreen = screen;
		seeds[NUM_SEED_TYPES].mX = 83;
		CHECK(((ChosenSeed*)(screen + 1))->mX == 83 && screen->mApp == app);
		CHECK(seeds.Contains(SEED_ZOMBIE_IMP + 3) && !seeds.Contains(SEED_ZOMBIE_IMP + 4));
		free(screen);
		free(app);
		auto cache = (ReanimatorCache*)calloc(1, sizeof(ReanimatorCache));
		auto& frames = ReanimatorCacheHook::mFrames[cache];
		frames.mPlants.resize(2);
		frames.mMowers.resize(2);
		frames.mZombies.resize(50);
		auto& images = List<Member::PlantImages>(cache->mPlantImages);
		images[SEED_ZOMBIE_IMP + 2] = (Sexy::MemoryImage*)123;
		CHECK(frames.mPlants[1] == (Sexy::MemoryImage*)123 && !images[NUM_SEED_TYPES]);
		CHECK(!images.Contains(SEED_ZOMBIE_IMP + 3));
		auto& mowers = List<Member::LawnMowerImages>(cache->mLawnMowers);
		auto& zombies = List<Member::ZombieImages>(cache->mZombieImages);
		mowers[NUM_MOWER_TYPES + 1] = (Sexy::MemoryImage*)234;
		CHECK(frames.mMowers[1] == (Sexy::MemoryImage*)234 && !mowers.Contains(NUM_MOWER_TYPES + 2));
		cache->mZombieImages[ZOMBIE_CACHED_POLEVAULTER_WITH_POLE] = (Sexy::MemoryImage*)345;
		zombies[NUM_ZOMBIE_TYPES + 1] = (Sexy::MemoryImage*)456;
		CHECK(frames.mZombies[1] == (Sexy::MemoryImage*)456 && !zombies.Contains(NUM_ZOMBIE_TYPES + 50));
		CHECK(cache->mZombieImages[ZOMBIE_CACHED_POLEVAULTER_WITH_POLE] == (Sexy::MemoryImage*)345);
		CHECK(zombies.Contains(NUM_ZOMBIE_TYPES + 49) && !zombies.Contains(-1));
		TestSharedFrames(cache);
		CHECK(frames.mZombies[1] == (Sexy::MemoryImage*)456 && cache->mZombieImages[34] == (Sexy::MemoryImage*)345);
		ReanimatorCacheHook::mFrames.erase(cache);
		CHECK(!images.Contains(SEED_ZOMBIE_IMP + 1) && !mowers.Contains(NUM_MOWER_TYPES));
		CHECK(zombies[ZOMBIE_CACHED_POLEVAULTER_WITH_POLE] == (Sexy::MemoryImage*)345);
		free(cache);
		auto challenges = (ChallengeScreen*)calloc(1, sizeof(ChallengeScreen));
		auto& buttons = List<Member::ChallengeButtons>(challenges->mChallengeButtons);
		auto& tabs = List<Member::ChallengePages>(challenges->mPageButton);
		challenges->mPageButton[0] = (Sexy::ButtonWidget*)123;
		testExtraTabs[2] = (Sexy::ButtonWidget*)456;
		CHECK(tabs[0] == challenges->mPageButton[0] && !tabs[4]);
		testPageTabs.Reveal(10);
		CHECK(!tabs[0] && tabs[4] == challenges->mPageButton[0] && tabs[10] == testExtraTabs[2]);
		testPageTabs.Scroll(1);
		CHECK(!tabs[10] && tabs[11] == challenges->mPageButton[0] && !tabs[14] && !tabs[-1]);
		testPageTabs.Reset();
		challenges->mChallengeButtons[15] = (Sexy::ButtonWidget*)345;
		CHECK(!buttons[NUM_CHALLENGE_MODES] && buttons[NUM_CHALLENGE_MODES + 40] == challenges->mChallengeButtons[15]);
		free(challenges);
		auto manager = (Sexy::DSoundManager*)calloc(1, sizeof(Sexy::DSoundManager));
		testSourcePage = (unsigned char*)calloc(1, sizeof(Sexy::DSoundManager));
		auto& pans = List<Member::BasePans>(manager->mBasePans);
		pans[0] = -7;
		pans[256] = 9;
		pans[512] = 1;
		List<Member::BaseVolumes>(manager->mBaseVolumes)[511] = 0.375;
		CHECK(manager->mBasePans[0] == -7 && pans[256] == 9 && pans[512] == 0);
		CHECK(((Sexy::DSoundManager*)testSourcePage)->mBaseVolumes[255] == 0.375);
		free(testSourcePage);
		free(manager);
		puts("PASS: chosen seeds, plant, mower and zombie caches, visible challenge buttons, sound page boundary");
	}
}

#ifdef PVZ_TEST_ARRAY_DLL
// This DLL uses the loader's actual array resolver. Its client is built in a different
// translation unit with the Mod project's public headers and a separate CRT.
extern "C" __declspec(dllexport) void RunPixelFieldTest(void (*client)(Sexy::MemoryImage*))
{
	auto image = static_cast<Sexy::MemoryImage*>(calloc(1, sizeof(Sexy::MemoryImage)));
	unsigned long pixels[] = { 0, 0x00FF0088, 0x4BEEFADE };
	image->mBits = pixels;
	image->mWidth = 2;
	image->mHeight = 1;
	LoadImageHook::mShareImages = true;
	LoadImageHook::mPixels.Track(image);
	client(image);
	CHECK(image->mBits == pixels && pixels[0] == 0xFEED);
	static bool eligible;
	eligible = false;
	auto& cache = LoadImageHook::mPixels;
	cache.SetStoreCheck([](Sexy::MemoryImage*) { eligible = true; return false; });
	for (unsigned i = 0; i < cache.IdleTicks; ++i) cache.Update();
	CHECK(!eligible);
	cache.Remove(image);
	// A new image at the same address without an SDK pointer must reach the store check.
	cache.Track(image);
	for (unsigned i = 0; i < cache.IdleTicks; ++i) cache.Update();
	CHECK(eligible);
	cache.Remove(image);
	cache.SetStoreCheck(nullptr);
	LoadImageHook::mShareImages = false;
	free(image);
}

extern "C" __declspec(dllexport) void RunModArrayTest(void (*client)(Board*, ZombiePicker*, int))
{
	auto b = (Board*)calloc(1, sizeof(Board));
	ModMiniGameInfo info;
	LawnMapDefinition def;
	def.mColumns = 12;
	def.mRows = 8;
	gGame.mBoard = b;
	gGame.mInfo = &info;
	auto& map = gGame.mMap;
	CHECK(map.Build(def, BACKGROUND_1_DAY));
	map.Bind(b);
	gZombieTypeCount = NUM_ZOMBIE_TYPES + 100;
	gNewZombieAllowedLevels.resize(gZombieTypeCount);
	gNewZombieAllowedLevels.back().mZombieType = (ZombieType)(gZombieTypeCount - 1);
	std::vector<int> stack(2 + 2 * gZombieTypeCount);
	stack[1 + gZombieTypeCount] = 22;
	stack[2 + gZombieTypeCount] = 33;
	auto bank = (SeedBank*)calloc(1, sizeof(SeedBank));
	b->mSeedBank = bank;
	bank->mNumPackets = 23;
	bank->mCutSceneDarken = 55;
	bank->mConveyorBeltCounter = 12;
	CHECK(SeedBankPages::InitHooks() && SeedBankPages::Prepare(b, bank->mNumPackets));
	SeedBankPages::ShowSlot(bank, 21);
	client(b, reinterpret_cast<ZombiePicker*>(stack.data()), gZombieTypeCount - 1);
	CHECK(bank->mSeedPackets[9].mPacketType == SEED_CACTUS);
	CHECK(SeedBankPages::Packet(bank, 10)->mPacketType == SEED_SNOWPEA);
	CHECK(SeedBankPages::Packet(bank, 22)->mRefreshCounter == 456);
	CHECK(bank->mCutSceneDarken == 55 && bank->mConveyorBeltCounter == 12);
	CHECK(SeedBankPages::First(bank) == 20);
	SeedBankPages::Clear(b);
	free(bank);
	b->mSeedBank = nullptr;
	CHECK(gModPickers.empty());
	CHECK(gNewZombieAllowedLevels.back().mAllowedOnLevel[49] == 1);
	gNewZombieAllowedLevels.clear();
	CHECK(stack[1 + gZombieTypeCount] == 23 && stack[2 + gZombieTypeCount] == 35);
	CHECK(map.Ground(11, 7) == GRIDSQUARE_POOL && map.HasPool());
	CHECK(map.Look(b, 11, 7) == 9 && map.Offset(b, 11, 7)[1] == -2 && map.Fog(b, 11, 8) == 230);
	CHECK(b->mGridSquareType[0][0] == GRIDSQUARE_DIRT && b->mGridCelLook[0][0] == 26);
	CHECK(map.Row(7) == PLANTROW_POOL && map.mPicks[7].mWeight == 1.5f);
	CHECK(NewZombieManager::GetExtraZombieAllowed(b).back());
	NewZombieManager::FreeExtraZombieAllowed(b);
	gGame = {};
	free(b);
}
#endif
