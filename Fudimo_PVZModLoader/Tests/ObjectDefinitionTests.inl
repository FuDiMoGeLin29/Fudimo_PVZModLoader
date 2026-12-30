// Exercise the real 1051 callbacks with the game's allocation and animation calls stubbed.
#include "ModManager/NewObjectManager.cpp"
#include "ModManager/CoinHook.cpp"
#include "ModManager/LawnMowerHook.cpp"
#include "ModManager/GridItemHook.cpp"

INewCoin* ModManager::getNewCoin(int id) { return id == 0 ? mNewCoins.at(0) : nullptr; }
std::vector<ICoinEvent*>& ModManager::getICoinEvents() { return mCoinEvents; }
std::map<std::string, std::vector<ICoinSave*>>& ModManager::getCoinSaves() { return mCoinSaves; }
INewLawnMower* ModManager::getNewLawnMower(int id) { return id == 0 ? mNewLawnMowers.at(0) : nullptr; }
std::vector<ILawnMowerEvent*>& ModManager::getILawnMowerEvents() { return mLawnMowerEvents; }
std::map<std::string, std::vector<ILawnMowerSave*>>& ModManager::getLawnMowerSaves() { return mLawnMowerSaves; }
INewGridItem* ModManager::getNewGridItem(int id) { return id == 0 ? mNewGridItems.at(0) : nullptr; }
std::vector<IGridItemEvent*>& ModManager::getIGridItemEvents() { return mGridItemEvents; }
std::map<std::string, std::vector<IGridItemSave*>>& ModManager::getGridItemSaves() { return mGridItemSaves; }

static int animationCount = NUM_REANIMS;
int& gReanimationParamArraySize = animationCount;
static Reanimation* testAnimation;
Reanimation* LawnApp::ReanimationTryToGet(ReanimationID) { return testAnimation; }
Reanimation* LawnApp::AddReanimation(float, float, int, ReanimationType) { CHECK(false); return nullptr; }
ReanimationID LawnApp::ReanimationGetID(Reanimation*) { return REANIMATIONID_NULL; }
void Reanimation::ReanimationDie() { mDead = true; }
void Reanimation::OverrideScale(float x, float y) { mOverlayMatrix.m00 = x; mOverlayMatrix.m11 = y; }
bool Reanimation::TrackExists(const char*) { return true; }
void Reanimation::SetFramesForLayer(const char*) {}
AttachEffect* AttachReanim(AttachmentID&, Reanimation*, float, float) { CHECK(false); return nullptr; }
float Board::GetPosYBasedOnRow(float, int row) { return 100.0f * row; }
int Board::MakeRenderOrder(RenderLayer layer, int row, int offset) { return layer + 10000 * row + offset; }
int Board::GridToPixelX(int x, int) { return 80 * x; }
int Board::GridToPixelY(int, int y) { return 100 * y; }
void LawnMower::LawnMowerInitialize(int row)
{
	// Model the entry, terrain selection and common return used by both SDK overloads.
	int stack[] = { 0, (int)this };
	HookAsm::Register r = {};
	r.esp = (int)stack;
	r.eax = row;
	registered.at(0x458000)(r);
	if (r.eip) return;
	mRow = row;
	mMowerType = LAWNMOWER_LAWN;
	r.ebp = (int)this;
	registered.at(0x4580C5)(r);
	registered.at(0x4581CF)(r);
}
void GridItem::GridItemDie() { mDead = true; }
GridItem* Board::GetZenToolAt(int x, int y)
{
	GridItem* item = nullptr;
	while (mGridItems.IterateNext(item))
		if (!item->mDead && item->mGridItemType == GRIDITEM_ZEN_TOOL && item->mGridX == x && item->mGridY == y)
			return item;
	return nullptr;
}
void Coin::Die() { CHECK(!mDead); mDead = true; }
void Coin::ScoreCoin()
{
	Register r = {};
	r.eax = (int)this;
	registered.at(0x4309D0)(r);
	CHECK(r.eip == Asm_Ret());
}

static void TestObjectDefinitions(ModManager& mgr)
{
	struct Drop : INewCoin
	{
		int version = 3, pickups = 0, rewards = 0, definitions = 0;
		bool custom = false;
		int GetVTableVersion() override { return version; }
		CoinDefinition GetCoinDefinition() override
		{
			CHECK(version >= 3);
			definitions++;
			CoinDefinition d;
			d.mWidth = 42;
			d.mDisappearTime = 123;
			return d;
		}
		void Collect(Coin*, IExtraClass*) override { pickups++; }
		void GetCollectTarget(Coin*, IExtraClass*, float& x, float& y) override { x = 15; y = 0; }
		bool UpdateCollected(Coin* c, IExtraClass* e, float x, float y) override
		{
			if (!custom) return INewCoin::UpdateCollected(c, e, x, y);
			c->mPosX = c->mCollectX + (x - c->mCollectX) * c->mDisappearCounter / 3;
			return c->mDisappearCounter == 3;
		}
		void ScoreCoin(Coin* c, IExtraClass*) override { CHECK(c->mDead); rewards += 50; }
	} drop;
	struct Mower : INewLawnMower
	{
		bool automatic = true;
		LawnMowerDefinition GetLawnMowerDefinition() override
		{
			LawnMowerDefinition d = ::GetLawnMowerDefinition(LAWNMOWER_LAWN);
			d.mAttackRect = Sexy::Rect(-5, 1, 55, 70);
			d.mAutoTrigger = automatic;
			d.mInitialX = 80;
			d.mScale = 1.25f;
			d.mSpeed = 4;
			d.mAnimRate = 80;
			return d;
		}
	} mower;
	struct Item : INewGridItem
	{
		GridItemDefinition GetGridItemDefinition() override
		{
			GridItemDefinition d;
			d.mLifeTime = 2;
			d.mOffsetX = 10;
			d.mOffsetY = 68;
			d.mLayerOffset = 20;
			return d;
		}
	} item;
	mgr.getINewCoins() = { &drop };
	mgr.getINewLawnMowers() = { &mower };
	mgr.getINewGridItems() = { &item };
	NewObjectManager::InitDefinitions();
	CHECK(GetCoinDefinition(COIN_SMALLSUN).mScale == 0.5f);
	CHECK(GetCoinDefinition((CoinType)-1).mCoinType == -1);
	CHECK(GetCoinDefinition((CoinType)(COIN_PRESENT_SURVIVAL_MODE + 1)).mCoinType == COIN_PRESENT_SURVIVAL_MODE + 1);
	CHECK(GetGridItemDefinition((GridItemType)(GRIDITEM_IZOMBIE_BRAIN + 1)).mLifeTime == 2);
	CHECK(GetLawnMowerDefinition((LawnMowerType)NUM_MOWER_TYPES).mMowerType == NUM_MOWER_TYPES);
	CHECK(GetLawnMowerDefinition(LAWNMOWER_POOL).mSpeed == 2.5f);
	auto oldHooks = registered;
	CoinHook::InitHooks();
	LawnMowerHook::InitHooks();
	GridItemHook::InitHooks();
	Coin c = {};
	Register r = {};
	auto fire = [&](int addr) { r.eip = 0; registered.at(addr)(r); };
	auto collect = [&]() {
		c = {};
		c.mType = (CoinType)(COIN_PRESENT_SURVIVAL_MODE + 1);
		c.mPosX = 225;
		c.mPosY = 420;
		c.mFadeCount = 5;
		c.mDisappearCounter = 100;
		r.ebp = r.ecx = (int)&c;
		fire(0x43093C);
		fire(0x432084);
		if (c.mDead) return;
		c.mIsBeingCollected = true;
		c.mCollectX = c.mPosX;
		c.mCollectY = c.mPosY;
		fire(0x4320A6);
		CHECK(r.eip == 0x432986);
	};
	collect();
	CHECK(!c.mFadeCount && !c.mDisappearCounter && c.mWidth == 42 && drop.pickups == 1 && !drop.rewards);
	fire(0x433050);
	CHECK(r.eip == Asm_Ret() && r.eax == 123);
	fire(0x430E40);
	CHECK(c.mPosX == 215 && c.mPosY == 400 && !c.mDead && !drop.rewards);
	fire(0x432084);
	CHECK(r.eip == 0x432986 && drop.pickups == 1);
	CHECK(c.mCollectX == 225 && c.mCollectY == 420);
	for (int i = 0; i < 150 && !c.mDead; i++)
	{
		CHECK(!drop.rewards);
		fire(0x430E40);
	}
	CHECK(c.mDead && c.mCollectionDistance < 8 && c.mScale == 0.5f && drop.rewards == 50);
	c.ScoreCoin();
	CHECK(drop.rewards == 50);
	drop.custom = true;
	collect();
	fire(0x430E40);
	fire(0x430E40);
	CHECK(!c.mDead && drop.rewards == 50);
	fire(0x430E40);
	CHECK(c.mDead && c.mPosX == 15 && drop.rewards == 100);
	collect();
	c.ScoreCoin(); // End of level before arrival.
	fire(0x430E40);
	CHECK(c.mDead && drop.rewards == 150);
	drop.version = 2;
	collect();
	CHECK(c.mDead && drop.pickups == 4 && drop.rewards == 150);
	c.mType = COIN_SUN;
	fire(0x430E40);
	CHECK(!r.eip);
	auto board = (Board*)calloc(1, sizeof(Board));
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	testAnimation = (Reanimation*)calloc(1, sizeof(Reanimation));
	auto& m = MakeItem(board->mLawnMowers);
	m.mMowerType = (LawnMowerType)NUM_MOWER_TYPES;
	m.mApp = app;
	m.mBoard = board;
	m.mMowerState = MOWER_READY;
	m.LawnMowerInitialize(0, m.mMowerType);
	CHECK(m.mPosX == 80 && m.mPosY == 23 && testAnimation->mOverlayMatrix.m00 == 1.25f);
	int stack[20] = {};
	r.esp = (int)stack;
	r.esi = r.ebp = r.ebx = (int)&m;
	fire(0x458819);
	CHECK(stack[4] == -5 && stack[5] == 1 && stack[6] == 55 && stack[7] == 70);
	mower.automatic = false;
	fire(0x458819);
	CHECK(!r.eip && drop.definitions == 1);
	NewObjectManager::InitDefinitions();
	CHECK(drop.definitions == 1);
	fire(0x458819);
	CHECK(r.eip == 0x458A6E);
	fire(0x4588E2);
	CHECK(*(float*)&stack[13] == 4);
	fire(0x458C81);
	CHECK(r.eip == 0x458CBE);
	fire(0x458E97);
	CHECK(testAnimation->mAnimRate == 80);
	m.mMowerType = LAWNMOWER_LAWN;
	fire(0x458C81);
	CHECK(!r.eip);
	auto& g = MakeItem(board->mGridItems);
	g.mGridItemType = (GridItemType)(GRIDITEM_IZOMBIE_BRAIN + 1);
	g.mBoard = board;
	g.GridItemInitialize(0, 0, g.mGridItemType);
	CHECK(g.mPosX == 10 && g.mPosY == 68 && g.mRenderOrder == RENDER_LAYER_PLANT + 20);
	r.eax = (int)&g;
	fire(0x44E5E0);
	CHECK(!g.mDead && g.mGridItemCounter == 1);
	fire(0x44E5E0);
	CHECK(g.mDead && r.eip == Asm_Ret());
	free(board->mGridItems.mBlock);
	free(board->mLawnMowers.mBlock);
	free(testAnimation);
	free(app);
	free(board);
	registered = oldHooks;
	mgr.getINewCoins().clear();
	mgr.getINewLawnMowers().clear();
	mgr.getINewGridItems().clear();
	puts("PASS: object definitions, flight, scoring once, legacy collection, mower and item lifetime");
}
