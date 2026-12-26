// The loader keeps raw arrays. Use the SDK views directly over the same 1051 storage.
#include "ModManager/PVZArray.cpp"
std::vector<Sexy::MemoryImage*> NewPlantManager::gNewPlantImages;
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

	static void TestRecords(PlayerInfo* player)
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
		CHECK(DeleteFileA(GetRecordFile().c_str()));
		CHECK(RemoveDirectoryA(dir.c_str()) && RemoveDirectoryA(root.c_str()));
		puts("PASS: per-player and per-level custom records, native indexes, score update, INI reload and reset");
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
		NewPlantManager::gNewPlantImages.assign(2, nullptr);
		auto& images = List<Member::PlantImages>(cache->mPlantImages);
		images[SEED_ZOMBIE_IMP + 2] = (Sexy::MemoryImage*)123;
		CHECK(NewPlantManager::gNewPlantImages[1] == (Sexy::MemoryImage*)123 && !images[NUM_SEED_TYPES]);
		CHECK(!images.Contains(SEED_ZOMBIE_IMP + 3));
		NewPlantManager::gNewPlantImages.clear();
		free(cache);
		auto challenges = (ChallengeScreen*)calloc(1, sizeof(ChallengeScreen));
		auto& buttons = List<Member::ChallengeButtons>(challenges->mChallengeButtons);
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
		puts("PASS: chosen seeds, extra plant cache, visible challenge buttons, sound page boundary");
	}
}

#ifdef PVZ_TEST_ARRAY_DLL
// This DLL uses the loader's actual array resolver. Its client is built in a different
// translation unit with the Mod project's public headers and a separate CRT.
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
