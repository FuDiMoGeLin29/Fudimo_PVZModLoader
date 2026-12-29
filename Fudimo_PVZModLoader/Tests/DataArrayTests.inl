// Included by MiniGameTests.cpp with the Win32 hook recorder and the game stubs.
#include "ModManager/DataArrayHooks.inl"
#include "ModManager/RenderQueue.inl"

void Trail::Draw(Sexy::Graphics*) {}
static int testParticleCount;
static TodParticleDefinition* testParticleDefs;
int& gParticleDefCount = testParticleCount;
TodParticleDefinition*& gParticleDefArray = testParticleDefs;

bool HookAsm::HookStop(LPVOID p) { return registered.erase((uintptr_t)p) != 0; }

static void TestDynamicDataArray()
{
	DataArray<int> pool;
	pool.DataArrayInitialize(1, "abc");
	auto first = pool.DataArrayAlloc();
	*first = 42;
	auto id = pool.DataArrayGetID(first);
	ExtraClassManager extra;
	extra.RegisterExtraClass("test", sizeof(int));
	extra.Alloc(pool);
	auto value = (int*)extra.getPointer(0, "test");
	*value = 99;
	CHECK(!extra.getPointer(1, "test"));
	for (int i = 1; i < DATA_ARRAY_SLOT_LIMIT; ++i)
	{
		CHECK(pool.CanAlloc());
		auto item = pool.DataArrayAlloc();
		CHECK(item && (pool.DataArrayGetID(item) & 0xffff) == i);
		*item = i;
	}
	CHECK(!pool.CanAlloc() && !pool.DataArrayAlloc() && !pool.Reserve(65536));
	CHECK(first == pool.DataArrayTryToGet(id) && *first == 42);
	auto last = &pool.mBlock[65534].mItem;
	auto old = pool.DataArrayGetID(last);
	CHECK(*last == 65534);
	auto other = (int*)extra.getPointer(65534, "test");
	CHECK(other && !*other);
	*other = 88;
	CHECK(extra.getPointer(0, "test") == value && *value == 99);
	extra.Clear(65534);
	CHECK(!*other && *value == 99);
	pool.DataArrayFree(last);
	CHECK(!pool.DataArrayTryToGet(old) && !pool.DataArrayTryToGet(65534));
	CHECK(pool.DataArrayAlloc() == last && pool.DataArrayGetID(last) != old);
	CHECK(!pool.DataArrayTryToGet(old));
	extra.Free(pool);
	pool.DataArrayFreeAll();
	CHECK(!pool.mSize && !pool.DataArrayTryToGet(id) && pool.DataArrayAlloc() == first);
	pool.DataArrayDispose();
	CHECK(!pool.mBlock && !pool.CanAlloc());

	// Simulate an original 1051 new[], allocation and save header before SyncBytes.
	unsigned int bytes = 1024 * 0x94;
	Register r{};
	r.esp = (int)&bytes;
	DataArrayHooks::NewBlock<Projectile, 0x94>(r);
	DataArrayHooks::Pool raw{ (void*)r.eax, 1024, 1024, 1024, 1024 };
	r.edi = (int)&raw;
	DataArrayHooks::BeforeAlloc<&Register::edi>(r);
	CHECK(raw.mMaxSize >= 1025 && raw.mBlock == (void*)r.eax);
	auto save = (SaveGameContext*)calloc(1, sizeof(SaveGameContext));
	save->mReading = true;
	r.edi = (int)save;
	r.ebp = (int)&raw;
	raw.mFreeListHead = raw.mSize = raw.mMaxUsedCount = 5000;
	DataArrayHooks::BeforeSync(r);
	CHECK(!save->mFailed && raw.mMaxSize >= 5000);
	memset(raw.mBlock, 42, 5000 * 0x94);
	raw.mMaxUsedCount = 65536;
	DataArrayHooks::BeforeSync(r);
	CHECK(save->mFailed && !raw.mMaxUsedCount && !raw.mSize && !raw.mFreeListHead);
	r.esp = (int)&raw.mBlock;
	DataArrayHooks::DeleteBlock(r);
	MEMORY_BASIC_INFORMATION info{};
	CHECK(VirtualQuery(raw.mBlock, &info, sizeof(info)) && info.State == MEM_FREE);
	free(save);
	puts("PASS: 65535 stable slots, ID reuse, extra data, native allocation and load bounds");
}

static void TestDataArrayHandles()
{
	DataArray<int> pool, other;
	pool.DataArrayInitialize(2, "one");
	other.DataArrayInitialize(1, "two");
	auto a = pool.DataArrayAlloc();
	auto b = pool.DataArrayAlloc();
	auto c = other.DataArrayAlloc();
	auto id = pool.DataArrayGetID(a);
	auto inside = reinterpret_cast<int*>((char*)a + 1);
	auto invalid = reinterpret_cast<int*>(-1);
	for (auto ptr : { (int*)nullptr, c, inside, invalid })
	{
		CHECK(!pool.DataArrayGetID(ptr));
		pool.DataArrayFree(ptr);
		CHECK(pool.mSize == 2 && pool.mFreeListHead == 2 && pool.DataArrayTryToGet(id) == a);
		if (ptr) CHECK(!pool.IterateNext(ptr) && ptr == invalid);
	}
	CHECK(!pool.DataArrayFreeByID(0) && !pool.DataArrayFreeByID(1));
	// A corrupt header must not let an ID lookup succeed while its pointer lookup fails.
	pool.mMaxSize = pool.mMaxUsedCount = DATA_ARRAY_MAX_SIZE;
	CHECK(!pool.DataArrayTryToGet(id) && !pool.DataArrayFreeByID(id) && !pool.CanAlloc());
	pool.mMaxSize = pool.mMaxUsedCount = 2;
	auto key = pool.mNextKey;
	for (unsigned int bad : { 0U, (unsigned int)DATA_ARRAY_MAX_SIZE })
	{
		pool.mNextKey = bad;
		CHECK(!pool.CanAlloc() && !pool.DataArrayAlloc());
		CHECK(pool.mSize == 2 && pool.mFreeListHead == 2 && pool.DataArrayTryToGet(id) == a);
	}
	pool.mNextKey = key;
	int* it = nullptr;
	CHECK(pool.IterateNext(it) && it == a && pool.DataArrayFreeByID(id));
	CHECK(!pool.DataArrayGetID(a) && !pool.DataArrayTryToGet(id) && !pool.DataArrayFreeByID(id));
	pool.DataArrayFree(a);
	CHECK(pool.mSize == 1 && pool.mFreeListHead == 0 && pool.CanAlloc());
	CHECK(pool.IterateNext(it) && it == b && !pool.IterateNext(it) && it == invalid && !pool.IterateNext(it));
	pool.mBlock[0].mID = 0;
	CHECK(!pool.CanAlloc() && !pool.DataArrayAlloc());
	pool.mBlock[0].mID = 2;
	CHECK(pool.DataArrayAlloc() == a && !pool.DataArrayFreeByID(id) && pool.mSize == 2);
	CHECK(pool.DataArrayFreeByID(pool.DataArrayGetID(a)));
	CHECK(other.DataArrayGetID(c) && other.mSize == 1);
	pool.DataArrayDispose();
	CHECK(!pool.DataArrayFreeByID(id) && !pool.DataArrayGetID(b));
	puts("PASS: checked frees, foreign pointers, iteration after free and stale slot handles");
}

static void TestRestoredPools()
{
	DataArray<int> pool;
	pool.DataArrayInitialize(4, "Projectile");
	auto first = pool.DataArrayAlloc();
	auto second = pool.DataArrayAlloc();
	auto third = pool.DataArrayAlloc();
	const auto oldID = pool.DataArrayGetID(first);
	pool.DataArrayFree(second);
	unsigned next = pool.mNextKey;
	pool.mNextKey = oldID >> 16; // a freshly created board, before restoring the saved items
	Register r = {};
	SaveGameContext save = {};
	save.mReading = true;
	r.ebp = (int)&pool;
	r.edi = (int)&save;
	DataArrayHooks::AfterSync<int>(r);
	CHECK(!save.mFailed && next == pool.mNextKey && pool.DataArrayTryToGet(oldID) == first);
	pool.DataArrayFree(first);
	CHECK(pool.DataArrayAlloc() == first && pool.DataArrayGetID(first) != oldID && !pool.DataArrayTryToGet(oldID));
	CHECK(pool.DataArrayTryToGet(pool.DataArrayGetID(third)) == third);

	// Slots 0 and 3 are alive. Free slots 2 -> 1 -> 4 must reach the sentinel exactly once.
	using Item = DataArray<int>::DataArrayItem;
	Item data[4] = {};
	for (int test = 0; test < 9; ++test)
	{
		data[0].mID = 0xFFFF0000;
		data[1].mID = 4;
		data[2].mID = 1;
		data[3].mID = 0x00010003;
		DataArrayHooks::Pool state{ data, 4, 4, 2, 2, 1 };
		save.mFailed = false;
		switch (test)
		{
		case 1: data[1].mID = 2; break;    // cycle
		case 2: data[2].mID = 0; break;    // points at a live slot
		case 3: data[2].mID = 9999; break;
		case 4: data[3].mID = 0x10002; break;
		case 5: state.mSize = 3; break;
		case 6: state.mFreeListHead = 1; break;
		case 7: data[1].mID = 1; break;
		case 8: save.mFailed = true; break;
		}
		r.ebp = (int)&state;
		DataArrayHooks::AfterSync<int>(r);
		if (!test) CHECK(!save.mFailed && state.mNextKey == 2 && state.mSize == 2);
		else CHECK(save.mFailed && !state.mSize && !state.mMaxUsedCount && !state.mFreeListHead);
	}
	// Coin has trailing padding after its ID.
	auto coin = (DataArray<Coin>::DataArrayItem*)calloc(1, sizeof(DataArray<Coin>::DataArrayItem));
	coin->mID = 0xDF690000;
	DataArrayHooks::Pool coins{ coin, 1, 1, 1, 1, 0xDF69 };
	save.mFailed = false;
	r.ebp = (int)&coins;
	DataArrayHooks::AfterSync<Coin>(r);
	CHECK(!save.mFailed && coins.mNextKey == 0xDF6A);
	// A pool with no surviving objects must remember repeated reuse of the slot.
	coin->mID = 1;
	coins.mSize = 0;
	coins.mFreeListHead = 0;
	coins.mNextKey = 0xE810;
	unsigned int length = sizeof(*coin);
	bytes.assign(length + 4, 0);
	memcpy(bytes.data(), &length, 4);
	memcpy(bytes.data() + 4, coin, length);
	save.mBuffer.mDataBitSize = save.mBuffer.mWriteBitPos = (int)bytes.size() * 8;
	save.mReading = false;
	DataArrayHooks::AfterSync<Coin>(r);
	CHECK(!save.mFailed && bytes.size() == length + 4 && coin->mID == 1 && !*(unsigned int*)coin);
	coins.mNextKey = 0xDF69;
	memcpy(coin, bytes.data() + 4, length);
	CHECK(coin->mID == 1);
	save.mReading = true;
	DataArrayHooks::AfterSync<Coin>(r);
	CHECK(!save.mFailed && coins.mNextKey == 0xE810 && !*(unsigned int*)coin && coin->mID == 1);
	// Ignore malformed tags and older saves. Neither may overwrite the chain or yield key zero.
	memcpy(coin, bytes.data() + 4, length);
	((unsigned char*)coin)[6] ^= 1;
	coins.mNextKey = 0xDF69;
	DataArrayHooks::AfterSync<Coin>(r);
	CHECK(!save.mFailed && coins.mNextKey == 0xDF6A && coin->mID == 1);
	bytes.clear();
	free(coin);
	puts("PASS: exact next key in an unused save slot, no extra bytes and no writes to live objects");
	puts("PASS: restored pool generations, 16-bit wrap, stale IDs, broken free lists and interrupted reads");
}

bool Board::IteratePlants(Plant*& p) { return mPlants.IterateNext(p); }
bool Board::IterateCoins(Coin*& p) { return mCoins.IterateNext(p); }
bool Board::IterateZombies(Zombie*& p) { return mZombies.IterateNext(p); }
bool Board::IterateProjectiles(Projectile*& p) { return mProjectiles.IterateNext(p); }
bool Board::IterateLawnMowers(LawnMower*& p) { return mLawnMowers.IterateNext(p); }
bool Board::IterateReanimations(Reanimation*&) { return false; }
bool Plant::DrawMagnetItemsOnTop() { return true; }
bool Zombie::HasShadow() { return true; }
void Board::AddBossRenderItem(RenderItem* items, int& count, Zombie*)
{
	for (int i = 0; i < 5; i++) items[count++].mRenderObjectType = RENDER_ITEM_BOSS_PART;
}

static void TestRenderQueue()
{
	auto board = (Board*)calloc(1, sizeof(Board));
	auto app = board->mApp = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto fx = app->mEffectSystem = (EffectSystem*)calloc(1, sizeof(EffectSystem));
	fx->mParticleHolder = (TodParticleHolder*)calloc(1, sizeof(TodParticleHolder));
	fx->mReanimationHolder = (ReanimationHolder*)calloc(1, sizeof(ReanimationHolder));
	board->mProjectiles.DataArrayInitialize(1, "Shots");
	for (int i = 0; i < 4096; ++i)
	{
		auto shot = board->mProjectiles.DataArrayAlloc();
		CHECK(shot);
		shot->mRow = i % 5;
		shot->mRenderOrder = i;
	}
	MakeItem(board->mZombies).mZombieType = ZOMBIE_BOSS;
	board->mIceTimer[4] = 12;
	registered.clear();
	DataArrayHooks::Installer installer;
	DataArrayHooks::InstallRenderQueue(installer);
	alignas(8) int frame[64]{};
	Register r{};
	r.ebp = (int)(frame + 63);
	r.edx = (int)board;
	auto invoke = [&](int address) { registered.at(address)(r); };
	invoke(0x416886);
	r.esp = (r.ebp & ~7) - r.eax - 12;
	invoke(0x4168A9);
	auto queue = DataArrayHooks::Queue(r);
	CHECK((int)queue == r.esp + 0x18 && r.eip == 0x416D5E);
	auto& items = queue->mItems;
	CHECK(items.size() == 8198 && items[4].mRenderObjectType == RENDER_ITEM_BOSS_PART);
	CHECK(items[5].mProjectile == &board->mProjectiles.mBlock[0].mItem);
	CHECK(items[8196].mRenderObjectType == RENDER_ITEM_PROJECTILE_SHADOW);
	CHECK(items[8196].mProjectile == &board->mProjectiles.mBlock[4095].mItem);
	CHECK(items.back().mBoardGridY == 4);
	r.ecx = RENDER_LAYER_ABOVE_UI;
	invoke(0x416DC2);
	invoke(0x416E75);
	invoke(0x416EC4);
	invoke(0x416F09);
	auto preview = (CursorPreview*)calloc(1, sizeof(CursorPreview));
	r.ecx = (int)preview;
	invoke(0x416F29);
	invoke(0x416F74);
	CHECK(r.edi == 8207 && r.ecx == r.edi && r.edx == (int)items.data());
	CHECK(r.esi == (int)(items.data() + r.edi) && items.back().mCursorPreview == preview);
	invoke(0x416F94);
	CHECK(r.ebx == (int)items.data() + 8 && *(int*)(r.esp + 0x14) == r.ebx);
	invoke(0x417340);
	registered.clear();
	board->mProjectiles.DataArrayDispose();
	free(board->mZombies.mBlock);
	free(preview);
	free(fx->mParticleHolder);
	free(fx->mReanimationHolder);
	free(fx);
	free(app);
	free(board);
	puts("PASS: heap render queue, 4096 projectiles, shadows, boss, ice and UI (8207 items)");
}
