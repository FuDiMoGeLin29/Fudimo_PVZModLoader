// 与游戏相同的卡槽布局和 Hook 回调。只有 1051 函数、资源和声音由离线替身提供。
#include "ModManager/SeedChooserPages.h"

namespace
{
	SeedChooserPages gPages;
	int gSeedCount = SeedChooserScreenHook::GetSeedCount();
	int gBankDraws = 0;
	void DrawBankButtons(SeedBank*, Sexy::Graphics*) { ++gBankDraws; }
	int gBankSound = 123;
	int gBankClicks = 0;
	void __fastcall BankSound(LawnApp*, void*, int n) { CHECK(n == gBankSound); ++gBankClicks; }
}
int& Sexy::SOUND_BUTTONCLICK = gBankSound;
#include "ModManager/SeedChooserBank.inl"

static int testAvailable = 0;
static SeedType testTrial = SEED_NONE;
static int testClosed = 0;
bool LawnApp::SeedTypeAvailable(SeedType type) { return type >= 0 && type < testAvailable; }
bool SeedChooserScreen::SeedNotAllowedDuringTrial(SeedType type) { return type == testTrial; }
bool SeedChooserScreen::SeedNotAllowedToPick(SeedType type) { return type == SEED_SUNFLOWER; }
void SeedChooserScreen::EnableStartButton(bool enabled) { mStartButton->mDisabled = !enabled; }
void SeedChooserScreen::CloseSeedChooser() { ++testClosed; }
void SeedChooserScreen::LandFlyingSeed(ChosenSeed& seed)
{
	seed.mSeedState = seed.mSeedState == SEED_FLYING_TO_BANK ? SEED_IN_BANK : SEED_IN_CHOOSER;
	seed.mX = seed.mEndX;
	seed.mY = seed.mEndY;
	--mSeedsInFlight;
}
void SeedChooserScreen::GetSeedPositionInBank(int n, int& x, int& y)
{
	x = mBoard->mSeedBank->mX + mBoard->GetSeedPacketPositionX(n % SEEDBANK_MAX);
	y = mBoard->mSeedBank->mY + 8;
}
int Plant::GetRefreshTime(SeedType, SeedType) { return 750; }

namespace BankTest
{
	struct Game : DefinitionGame
	{
		MiniGameSettings settings;
		void GetLevelSettings(MiniGameSettings& output) override { output = settings; }
	};

	static Register Call(int address, Register r)
	{
		r.eip = 0;
		registered.at(address)(r);
		return r;
	}

	static void TestChooser(Board* b)
	{
		using namespace SeedChooserBank;
		auto bank = b->mSeedBank;
		auto app = b->mApp;
		auto screen = (SeedChooserScreen*)calloc(1, sizeof(SeedChooserScreen) + (gSeedCount - NUM_SEED_TYPES) * sizeof(ChosenSeed));
		auto start = (GameButton*)calloc(1, sizeof(GameButton));
		screen->mStartButton = start;
		screen->mApp = app;
		screen->mBoard = b;
		screen->mMouseVisible = true;
		app->mSeedChooserScreen = screen;
		app->mGameScene = SCENE_LEVEL_INTRO;
		CutScene cut;
		b->mCutScene = &cut;
		CHECK(!ShowButtons(bank));
		cut.mSeedChoosing = true;
		CHECK(ShowButtons(bank));
		CHECK(!Direction(bank, 681, 50) && !Direction(bank, 699, 35));
		CHECK(Direction(bank, 699, 52) == -1 && Direction(bank, 778, 52) == 1);
		CHECK(!Direction(bank, 740, 52) && !Click(bank, 778, 52, -1));
		CHECK(Click(bank, 778, 52, 1) && First(bank) == 10);
		CHECK(Click(bank, 699, 52, 1) && First(bank) == 0);
		screen->mChooseState = CHOOSE_VIEW_LAWN;
		CHECK(!ShowButtons(bank));
		screen->mChooseState = CHOOSE_NORMAL;

		NamedType<INewPlant> plant("ThirdParty");
		struct Hidden : NamedType<INewPlant> { bool IsShowInSeedPacket() override { return false; } } hidden;
		gModManager->getINewPlants() = { &plant, &hidden };
		NamedType<INewSpecialSeedCard> special("Special");
		gModManager->getINewSpecialSeedCards() = { &special };
		gPages.Refresh(gModManager->getINewPlants(), gModManager->getINewSpecialSeedCards());
		const int mod = SeedChooserPages::FIRST_MOD_SEED;
		CHECK(gPages.GetSlot(mod) >= 0 && gPages.GetSlot(mod + 1) < 0 && gPages.GetSlot(mod + 2) >= 0);
		auto reset = [&] {
			for (int i = 0; i < gSeedCount; ++i)
			{
				auto& s = Chosen(screen, i);
				s = {};
				s.mSeedType = (SeedType)i;
				s.mSeedState = i == SEED_IMITATER ? SEED_PACKET_HIDDEN : SEED_IN_CHOOSER;
				s.mImitaterType = SEED_NONE;
			}
			screen->mSeedsInBank = screen->mSeedsInFlight = 0;
		};
		auto pick = [&](int type) {
			Register r{};
			r.eax = (int)screen;
			CHECK(!Call(0x486030, r).eip);
			auto& s = Chosen(screen, type);
			s.mSeedIndexInBank = screen->mSeedsInBank++;
			s.mSeedState = SEED_IN_BANK;
			screen->GetSeedPositionInBank(s.mSeedIndexInBank, s.mX, s.mY);
		};
		reset();
		CHECK(bank->mNumPackets == 12);
		testAvailable = gSeedCount;
		Register r{};
		r.esi = (int)screen;
		r.edi = 100;
		for (int i = 0; i < 10; ++i) pick(i);
		CHECK(First(bank) == 0 && !CanStart(screen));
		gPages.TurnPage(1);
		pick(mod);
		CHECK(First(bank) == 10 && gPages.GetPage() == 2);
		CHECK(!Visible(screen, Chosen(screen, 0), 0) && Visible(screen, Chosen(screen, mod), mod));
		CHECK(Call(0x485D30, r).eip == 0x485D6C);
		pick(SEED_IMITATER);
		Chosen(screen, SEED_IMITATER).mImitaterType = (SeedType)mod;
		Chosen(screen, mod).mRefreshing = true;
		Chosen(screen, mod).mRefreshCounter = 17;
		CHECK(CanStart(screen) && Call(0x485D30, r).eip == 0x485D41);
		r.ebx = (int)screen;
		CHECK(Call(0x486D29, r).eip == 0x486E39);
		CHECK(First(bank) == 0 && Packet(bank, 10)->mPacketType == mod);
		CHECK(Packet(bank, 10)->mRefreshCounter == 17 && Packet(bank, 10)->mRefreshTime == 750);
		CHECK(Packet(bank, 11)->mPacketType == SEED_IMITATER && Packet(bank, 11)->mImitaterType == mod);
		reset();
		r.ebp = (int)screen;
		CHECK(Call(0x483E47, r).eip == 0x483EB6);
		CHECK(Chosen(screen, mod).mRefreshing && Chosen(screen, mod).mRefreshCounter == 17);
		CHECK(bank->mNumPackets == 12 && Packet(bank, 11)->mPacketType == SEED_NONE);
		for (int i = 0; i < 12; ++i) pick(i);
		ShowSlot(bank, 0);
		r.ebx = 8;
		CHECK(Call(0x485E9F, r).ebx == 11 && screen->mSeedsInFlight == 3);
		CHECK(Chosen(screen, 10).mSeedIndexInBank == 9 && Chosen(screen, 10).mStartX == Chosen(screen, 10).mEndX + 51);
		r.eax = (int)&Chosen(screen, 11);
		CHECK(Call(0x484B48, r).eip == 0x484B7A);
		r.eax = (int)&Chosen(screen, 10);
		CHECK(!Call(0x484B48, r).eip);
		CHECK(!CanStart(screen));

		reset();
		testAvailable = 6;
		testTrial = SEED_SNOWPEA;
		for (int i = 0; i < 4; ++i) pick(i);
		UpdateStart(screen);
		CHECK(start->mDisabled && !CanStart(screen));
		pick(SEED_POTATOMINE);
		UpdateStart(screen);
		CHECK(!start->mDisabled && CanStart(screen) && Call(0x485D30, r).eip == 0x485D41);
		FillBank(screen);
		CHECK(Packet(bank, 4)->mPacketType == SEED_POTATOMINE);
		for (int i = 5; i < bank->mNumPackets; ++i) CHECK(Packet(bank, i)->mPacketType == SEED_NONE);
		reset();
		testTrial = SEED_NONE;
		int stack[] = { 0, (int)screen };
		r.esp = (int)stack;
		CHECK(Call(0x4859B0, r).eip == 101 && testClosed == 1 && screen->mSeedsInBank == 6);
		CHECK(CanStart(screen));

		reset();
		testAvailable = gSeedCount;
		CHECK(Prepare(b, 1000));
		bank->mNumPackets = 1000;
		gPages.TurnPage(-1);
		CHECK(gPages.GetPage() == 1 && Available(screen, (SeedType)mod));
		CHECK(!Available(screen, (SeedType)(mod + 1)) && !Available(screen, SEED_ZOMBIE_NORMAL));
		CHECK(Available(screen, SEED_IMITATER) && !Available(screen, SEED_GATLINGPEA));
		PickRandom(screen);
		CHECK(CanStart(screen) && testClosed == 2 && screen->mSeedsInBank == NUM_SEED_TYPES - 1 + 2);
		CHECK(Chosen(screen, SEED_IMITATER).mImitaterType == SEED_PEASHOOTER);
		Chosen(screen, mod + 2).mSeedState = SEED_IN_CHOOSER;
		--screen->mSeedsInBank;
		CHECK(!CanStart(screen));
		pick(mod + 2);
		CHECK(CanStart(screen));
		FillBank(screen);
		CHECK(Packet(bank, 999)->mPacketType == SEED_NONE && First(bank) == 0);

		app->mSeedChooserScreen = nullptr;
		app->mGameScene = SCENE_PLAYING;
		b->mCutScene = nullptr;
		free(start);
		free(screen);
		gModManager->getINewPlants().clear();
		gModManager->getINewSpecialSeedCards().clear();
		gPages = {};
		puts("PASS: two independent pagers, slot 11, cross-page removal, repick, unavailable cards, full and exhausted chooser");
	}

	static void TestPageParticles(Board* b)
	{
		using namespace SeedBankPages;
		auto bank = b->mSeedBank;
		auto oldEffects = b->mApp->mEffectSystem;
		EffectSystem effects{};
		auto holder = (TodParticleHolder*)calloc(1, sizeof(TodParticleHolder));
		effects.mParticleHolder = holder;
		b->mApp->mEffectSystem = &effects;
		DataArray<TodParticleSystem>::DataArrayItem slots[4]{};
		auto& pool = holder->mParticleSystems;
		pool.mBlock = slots;
		pool.mMaxSize = pool.mMaxUsedCount = pool.mFreeListHead = pool.mSize = _countof(slots);
		for (unsigned i = 0; i < _countof(slots); ++i)
		{
			slots[i].mID = 0x10000 + i;
			slots[i].mItem.mParticleHolder = holder;
			slots[i].mItem.mEffectType = PARTICLE_SEED_PACKET_FLASH;
		}

		// 普通场地、同一卡牌多次触发、相同特效由别处创建、池中旧 ID 被复用。
		Register r{};
		r.edi = (int)Packet(bank, 22);
		Call(0x4871FC, r);
		for (int i = 0; i < 3; ++i)
		{
			r.eax = (int)&slots[i].mItem;
			Call(0x4871FC, r);
		}
		slots[1].mID = 0x20001;
		CHECK(SetPage(bank, 2) && !SetPage(bank, 3) && !slots[0].mItem.mDead && !slots[2].mItem.mDead);

		// 模拟特效尚在播放时保存。故意让原版数据块不对齐，校验整块仅两处 mDead 改变。
		SaveGameContext save{};
		const unsigned int length = sizeof(slots);
		bytes.assign(1 + sizeof(length) + length, 0);
		memcpy(bytes.data() + 1, &length, sizeof(length));
		memcpy(bytes.data() + 1 + sizeof(length), slots, length);
		auto expected = bytes;
		save.mBuffer.mWriteBitPos = save.mBuffer.mDataBitSize = (int)bytes.size() * 8;
		r.edi = (int)&save;
		r.ebp = (int)&pool;
		save.mBuffer.mWriteBitPos -= 8;
		DataArrayHooks::AfterSync<TodParticleSystem>(r);
		CHECK(bytes == expected);
		save.mBuffer.mWriteBitPos += 8;
		DataArrayHooks::AfterSync<TodParticleSystem>(r);
		for (int index : { 0, 2 })
			expected[1 + sizeof(length) + index * sizeof(slots[0]) + offsetof(TodParticleSystem, mDead)] = 1;
		CHECK(!save.mFailed && bytes == expected && !slots[0].mItem.mDead && !slots[2].mItem.mDead);
		bytes.clear();

		CHECK(SetPage(bank, 0) && slots[0].mItem.mDead && slots[2].mItem.mDead);
		CHECK(!slots[1].mItem.mDead && !slots[3].mItem.mDead);
		ShowSlot(bank, 22);
		b->mApp->mEffectSystem = oldEffects;
		free(holder);
		puts("PASS: page change and save snapshot retire only live card effects, preserving unrelated and reused particles");
	}

	static void TestSave(Board* b)
	{
		using namespace SeedBankPages;
		auto bank = b->mSeedBank;
		bytes.clear();
		SaveGameContext save{};
		auto p = Packet(bank, 22);
		p->mPacketType = SEED_IMITATER;
		p->mImitaterType = SEED_SUNFLOWER;
		p->mSlotMachiningNextSeed = SEED_PEASHOOTER;
		p->mRefreshCounter = 443;
		p->mRefreshTime = 750;
		p->mRefreshing = true;
		p->mActive = p->mVisible = false;
		p->mTimesUsed = 12;
		p->mOffsetX = 4;
		ShowSlot(bank, 22);
		save.mBuffer.mWriteBitPos = INT_MAX - 32;
		CHECK(!Sync(&save, b) && bytes.empty());
		save.mBuffer.mWriteBitPos = 0;
		CHECK(Sync(&save, b));
		auto original = bytes;
		Clear();
		bank->mNumPackets = 0; // 原版卡槽块在 SBP1 之后。
		auto read = Reader();
		CHECK(Sync(&read, b) && read.mBuffer.mReadBitPos == read.mBuffer.mDataBitSize);
		bank->mNumPackets = 23;
		Restore(b);
		p = Packet(bank, 22);
		CHECK(First(bank) == 20 && p && p->mIndex == 22 && p->mBoard == b && p->mApp == b->mApp);
		CHECK(p->mX == bank->mSeedPackets[2].mX && p->mY == 8 && p->mOffsetX == 4 && p->mTimesUsed == 12);
		CHECK(p->mPacketType == SEED_IMITATER && p->mImitaterType == SEED_SUNFLOWER);
		CHECK(p->mSlotMachiningNextSeed == SEED_PEASHOOTER && !p->mVisible && p->mRefreshing && !p->mActive);
		CHECK(p->mRefreshCounter == 443 && p->mRefreshTime == 750);
		bank->mNumPackets = 11;
		BoardTypeSave::RestoreCards(&read, b);
		CHECK(read.mFailed && bank->mNumPackets == 0 && !Packet(bank, 10));
		for (int offset : { 4, 8, 12, 52 })
		{
			bytes = original;
			int invalid = INT_MAX;
			memcpy(bytes.data() + offset, &invalid, sizeof(invalid));
			read = Reader();
			CHECK(!Sync(&read, b));
		}
		bytes = original;
		bytes.pop_back();
		read = Reader();
		CHECK(!Sync(&read, b));
		Clear();
		bytes.clear();
		bank->mNumPackets = SEEDBANK_MAX;
		CHECK(Sync(&save, b) && bytes.empty());
		int oldHeader = 0x31445242;
		save.SyncInt(oldHeader);
		read = Reader();
		CHECK(Sync(&read, b) && read.mBuffer.mReadBitPos == 0);
		bank->mNumPackets = 23;
		BoardTypeSave::RestoreCards(&read, b);
		CHECK(read.mFailed && !Paged(bank));
		bytes.clear();
		puts("PASS: SBP1 page, cooldown, Imitater, rebinding, truncation, mismatched slots and unmodified old saves");
	}
}

static void TestPageAccess(Board* b)
{
	struct Watch : IBoardEvent
	{
		int calls = 0;
		int previous = 0;
		void SeedBankPageChanged(Board* board, SeedBank* bank, int from, int to) override
		{
			CHECK(board->mSeedBank == bank && previous == from && to == SeedBankPages::First(bank) / 10);
			CHECK(!SeedBankPages::SetPage(bank, from));
			previous = to;
			++calls;
		}
	} listener;
	struct Old : Watch { int GetVTableVersion() override { return 1; } } old;
	struct Legacy : FudimoIModInformation { int GetVTableVersion() override { return 5; } } legacy;
	ModInformation owner{};
	auto& list = ModEventManager::gBoardEvents;
	auto count = list.size();
	CHECK(ModEventManager::Register<IBoardEvent>(list, &owner, &old));
	CHECK(ModEventManager::Register<IBoardEvent>(list, &owner, &listener));
	auto bank = b->mSeedBank;
	FudimoIModInformation info;
	SeedBankPage page;
	CHECK(info.getSeedBankPage(bank, page) && page.mPage == 0 && page.mPageCount == 3);
	CHECK(page.mTotalSlots == 23 && page.mSlotCount == 10 && page.Contains(9) && !page.Contains(10));
	auto last = info.getSeedPacket(bank, 22);
	CHECK(last && last == SeedBankPages::Packet(bank, 22));
	CHECK(!info.getSeedPacket(bank, 23) && !info.getSeedPacket(bank, -1));
	CHECK(!info.setSeedBankPage(bank, -1) && !info.setSeedBankPage(bank, 3) && listener.calls == 0);
	CHECK(info.setSeedBankPage(bank, 2) && info.setSeedBankPage(bank, 2) && listener.calls == 1);
	CHECK(info.getSeedBankPage(bank, page) && page.mFirstSlot == 20 && page.mSlotCount == 3);
	CHECK(page.Contains(22) && !page.Contains(23) && !page.Contains(19) && info.getSeedPacket(bank, 22) == last);
	SeedBankPages::TurnPage(bank, -1);
	SeedBankPages::ShowSlot(bank, 3);
	CHECK(!old.calls && listener.calls == 3 && listener.previous == 0);
	CHECK(!legacy.getSeedBankPage(bank, page) && page.mPage == -1 && !page.mSlotCount);
	CHECK(!legacy.setSeedBankPage(bank, 1) && !legacy.getSeedPacket(bank, 1));
	list.resize(count);
	puts("PASS: logical slot lookup, page snapshot, selection and guarded page events for old and new clients");
}

static void TestSeedBankPages()
{
	using namespace BankTest;
	using namespace SeedBankPages;
	ModManager mgr;
	gModManager = &mgr;
	CHECK(gMiniGames.empty());
	BankTest::Game choose, fixed, conveyor, bad;
	choose.definition.mName = "Choose12";
	choose.settings.mSeedSlots = 12;
	choose.settings.mChooseSeeds = 1;
	fixed.definition.mName = "Deck23";
	int types[23]{};
	for (int i = 0; i < 23; ++i) types[i] = i;
	fixed.definition.mSeedTypes = types;
	fixed.definition.mSeedCount = 23;
	conveyor.definition.mName = "Belt11";
	conveyor.definition.mConveyorBelt = 1;
	conveyor.definition.mSeedTypes = types;
	conveyor.definition.mSeedCount = 23;
	conveyor.settings.mSeedSlots = 11;
	bad.definition.mName = "Bad";
	bad.settings.mSeedSlots = INT_MAX;
	CHECK(ModResourceManager::RegisterNewMiniGame(&bad, nullptr) == -1);
	bad.settings.mSeedSlots = -1;
	bad.definition.mSeedCount = INT_MAX;
	bad.definition.mSeedTypes = types;
	CHECK(ModResourceManager::RegisterNewMiniGame(&bad, nullptr) == -1);
	CHECK(ModResourceManager::RegisterNewMiniGame(&choose, nullptr) == NUM_GAME_MODES);
	CHECK(ModResourceManager::RegisterNewMiniGame(&fixed, nullptr) == NUM_GAME_MODES + 1);
	CHECK(ModResourceManager::RegisterNewMiniGame(&conveyor, nullptr) == NUM_GAME_MODES + 2);
	registered.clear();
	CHECK(MiniGameManager::InitHooks());
	auto b = (Board*)calloc(1, sizeof(Board));
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto bank = (SeedBank*)calloc(1, sizeof(SeedBank));
	auto c = (Challenge*)calloc(1, sizeof(Challenge));
	void* vtable[256];
	for (auto& slot : vtable) slot = (void*)BankSound;
	*(void***)app = vtable;
	b->mApp = app;
	b->mChallenge = c;
	b->mSeedBank = bank;
	bank->mApp = app;
	bank->mBoard = b;
	bank->mVisible = true;
	bank->mX = 10;
	app->mBoard = b;
	app->mGameScene = SCENE_PLAYING;
	Register r{};
	int stack[16]{};
	r.esp = (int)stack;
	auto begin = [&](int game, int n) {
		stack[1] = (int)b;
		app->mGameMode = (GameMode)(NUM_GAME_MODES + game);
		Call(0x40AF90, r);
		r.edi = (int)b;
		auto out = Call(0x41BEE0, r);
		CHECK(out.eip == 100 && out.eax == n);
		bank->mNumPackets = n;
		for (int i = 0; i < 10; ++i)
		{
			auto p = Packet(bank, i);
			p->mIndex = i;
			p->mBoard = b;
			p->mVisible = true;
			p->mPacketType = SEED_NONE;
		}
		r.esi = (int)bank;
		CHECK(Call(0x489D28, r).eip == 0x489D46);
		CHECK(Paged(bank) && First(bank) == 0);
	};
	begin(0, 12);
	CHECK(Call(0x40BD30, r).eax == 1);
	TestChooser(b);
	begin(1, 23);
	CHECK(Call(0x40BD30, r).eax == 0);
	bank->mCutSceneDarken = 99;
	bank->mConveyorBeltCounter = 77;
	SetLevelData(b, gMiniGames[1]);
	TestPageAccess(b);
	CHECK(bank->mCutSceneDarken == 99 && bank->mConveyorBeltCounter == 77);
	auto extra = Packet(bank, 10);
	CHECK(Prepare(b, 23) && extra == Packet(bank, 10));
	CHECK(!Packet(bank, -1) && !Packet(bank, 23) && !Packet(bank, INT_MAX));
	for (int i = 0; i < 23; ++i)
	{
		auto p = Packet(bank, i);
		CHECK(p->mX == 79 + (i % 10) * 51 && p->mIndex == i && p->mPacketType == i);
		p->mRefreshing = true;
		p->mActive = false;
	}
	for (int first : { 0, 10, 20, 0 })
	{
		int n = first == 20 ? 3 : 10;
		CHECK(First(bank) == first && VisibleCount(bank) == n && Packet(bank, 10) == extra);
		r.edi = (int)bank;
		r.ebp = (int)bank;
		r.edx = (int)bank;
		auto draw = Call(0x489781, r);
		CHECK(draw.eip == 0x489790 && draw.esi == (int)&Packet(bank, first)->mX && draw.ebx == 23 - n);
		CHECK(Call(0x4899AF, r).eip == 0x4899C0 && stack[6] == (int)Packet(bank, first) && stack[4] == 23 - n);
		auto outline = Call(0x4848FA, r);
		CHECK(outline.eip == 0x4848FF && outline.edi == first && outline.ebx == first + n);
		Call(0x489933, r);
		for (int i = 0; i < 23; ++i) CHECK(OnPage(bank, i) == (i >= first && i < first + n));
		TurnPage(bank, 1);
	}
	CHECK(gBankDraws == 4);
	TurnPage(bank, -1);
	TurnPage(bank, -1);
	CHECK(First(bank) == 20);
	r.edi = (int)b;
	r.ebp = (int)stack;
	r.ebx = 1;
	stack[2] = 778;
	stack[3] = 53;
	CHECK(Call(0x411F60, r).eip == 0x412325 && b->mIgnoreMouseUp && First(bank) == 0 && gBankClicks == 3);
	CHECK(!Call(0x40E5DD, r).eip);
	r.esi = 690;
	r.ebx = 52;
	CHECK(Call(0x40E5DD, r).ebx == Sexy::CURSOR_HAND);
	r.ebx = (int)b;
	CHECK(Call(0x4131DF, r).eip == 0x41320A);
	for (int i = 0; i < 23; ++i) CHECK(Packet(bank, i)->mRefreshCounter == 1);
	stack[6] = 22;
	CHECK(Call(0x432635, r).esi == (int)Packet(bank, 22));
	r.edi = (int)Packet(bank, 22);
	CHECK(Call(0x4871C1, r).eip == 0x487201);
	ShowSlot(bank, 22);
	CHECK(!Call(0x4871C1, r).eip);
	TestPageParticles(b);
	r.edi = (int)b;
	r.ebp = (int)b;
	r.eax = 10;
	CHECK(Call(0x40CDDE, r).eip == 0x40CDEF && extra->mActive && !Packet(bank, 0)->mActive);
	CHECK(Call(0x410AC4, r).eax == (int)extra);
	r.eax = 23;
	CHECK(Call(0x410AC4, r).eip == 0x410AD9);
	r.eax = (int)b;
	r.ecx = 10;
	CHECK(Call(0x42A436, r).eax == (int)extra);
	stack[1] = (int)bank;
	CHECK(Call(0x489D50, r).eip == 101 && bankFlashCount == 23 && !extra->mRefreshing);
	TestSave(b);
	begin(2, 11);
	SetLevelData(b, gMiniGames[2]);
	r.eax = r.ecx = r.esi = (int)bank;
	for (int i = 0; i < 12; ++i)
	{
		stack[1] = i;
		CHECK(Call(0x489A50, r).eip == 101);
	}
	CHECK(Call(0x489B20, r).eax == 11 && Packet(bank, 10)->mPacketType == 10);
	r.edx = 1;
	CHECK(Call(0x489AC0, r).eip == 100 && Call(0x489B20, r).eax == 10);
	CHECK(Packet(bank, 9)->mPacketType == 10 && Packet(bank, 10)->mPacketType == SEED_NONE);
	CHECK(Call(0x489C8C, r).eip == 0x489CB8 && Packet(bank, 9)->mOffsetX == 50);
	r.edi = (int)app;
	Call(0x44F380, r);
	CHECK(!Packet(bank, 10));
	bank->mNumPackets = 10;
	r.edi = (int)bank;
	CHECK(!Call(0x489781, r).eip && !SeedChooserBank::ShowButtons(bank));
	CHECK(Prepare(b, 65537));
	bank->mNumPackets = 65537;
	ShowSlot(bank, 65536);
	CHECK(First(bank) == 65530 && VisibleCount(bank) == 7 && Packet(bank, 65536)->mIndex == 65536);
	FudimoIModInformation info;
	SeedBankPage page;
	CHECK(info.getSeedBankPage(bank, page) && page.mFirstSlot == 65530 && page.mPageCount == 6554);
	CHECK(info.getSeedPacket(bank, 65536) && !info.getSeedPacket(bank, INT_MAX));
	CHECK(Prepare(b, 4));
	bank->mNumPackets = 4;
	CHECK(Valid(bank) && !Paged(bank) && info.getSeedBankPage(bank, page) && page.mPageCount == 1);
	CHECK(info.getSeedPacket(bank, 3) && !info.getSeedPacket(bank, 4) && !info.getSeedPacket(bank, 10));
	CHECK(info.setSeedBankPage(bank, 0) && !info.setSeedBankPage(bank, 1));
	bank->mNumPackets = 0;
	CHECK(!info.getSeedBankPage(bank, page) && page.mPage == -1 && !info.getSeedPacket(bank, 0));
	Clear();
	gMiniGames.clear();
	gGame = {};
	registered.clear();
	bytes.clear();
	free(bank);
	free(b);
	free(app);
	free(c);
	gModManager = nullptr;
	puts("PASS: fixed deck, conveyor, draw and hit windows, cooldown, held packet, cleanup and 65537 slots");
}
