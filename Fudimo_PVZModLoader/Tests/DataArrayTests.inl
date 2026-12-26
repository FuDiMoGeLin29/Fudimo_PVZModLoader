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
