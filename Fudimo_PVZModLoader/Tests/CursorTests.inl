// Exercise the loader through the same registers used by the 1051 call sites.
static int returnedCards;
int Board::PixelToGridX(int x, int) { return (std::min)(8, x / 80); }
int Board::PixelToGridY(int, int y) { return (std::min)(4, y / 100); }
bool Board::StageHas6Rows() { return false; }
bool Board::StageHasRoof() { return false; }
void Board::UpdateCursor() {}
void Board::ClearCursor()
{
	HookAsm::Register r = {};
	r.edi = (int)this;
	registered.at(0x412330)(r);
	mCursorObject->mCursorType = CURSOR_TYPE_NORMAL;
}
void Board::RefreshSeedPacketFromCursor()
{
	if (mCursorObject->mCursorType == CURSOR_TYPE_PLANT_FROM_BANK) ++returnedCards;
	ClearCursor();
}

class TestCursor : public INewCursor
{
public:
	int picked = 0, loaded = 0, cleared = 0, drawn = 0, previews = 0, presses = 0, released = 0;
	CursorContext last;
	const char* GetTypeId() override { return "ruler"; }
	void OnPickedUp(CursorObject*) override { ++picked; }
	void OnLoaded(CursorObject* cursor) override
	{
		CHECK(cursor->mApp->mBoard == cursor->mBoard && ModResourceFiles::gOwner);
		++loaded;
	}
	void OnCleared(CursorObject*) override { ++cleared; }
	void Update(const CursorContext& c) override { last = c; }
	bool MouseDown(const CursorContext& c, int count) override
	{
		CHECK(ModResourceFiles::gOwner && ModResourceFiles::gOwner->mModId == "tools");
		++presses;
		last = c;
		return count == 1;
	}
	void MouseUp(const CursorContext& c, int) override { ++released; last = c; }
	void Draw(const CursorContext& c, Sexy::Graphics* g) override { last = c; ++drawn; g->mTransX = 45; }
	void DrawPreview(const CursorContext& c, Sexy::Graphics* g) override { last = c; ++previews; g->mTransY = 77; }
};

static void TestCursors()
{
	auto oldHooks = registered;
	ModInformation first, second;
	first.mModId = "tools";
	second.mModId = "other";
	TestCursor tool, other;
	auto type = NewCursorManager::Register(&tool, &first);
	CHECK(type == NUM_CURSOR_TYPES && NewCursorManager::Register(&tool, &first) == CURSOR_TYPE_INVALID);
	auto type2 = NewCursorManager::Register(&other, &second);
	CHECK(NewCursorManager::GetType(&first, tool.GetTypeId()) == type);
	CHECK(NewCursorManager::GetType(&second, other.GetTypeId()) == type2);
	CHECK(NewCursorManager::GetType(nullptr, tool.GetTypeId()) == CURSOR_TYPE_INVALID);
	CHECK(NewCursorManager::GetType(&first, nullptr) == CURSOR_TYPE_INVALID);
	CHECK(NewCursorManager::GetType(&first, "missing") == CURSOR_TYPE_INVALID);
	CHECK(type2 == type + 1 && NewCursorManager::Init());
	CHECK(NewCursorManager::Register(&tool, &second) == CURSOR_TYPE_INVALID);
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto b = (Board*)calloc(1, sizeof(Board));
	auto cur = (CursorObject*)calloc(1, sizeof(CursorObject));
	auto preview = (CursorPreview*)calloc(1, sizeof(CursorPreview));
	auto g = (Sexy::Graphics*)calloc(1, sizeof(Sexy::Graphics));
	auto mouse = (Sexy::WidgetManager*)calloc(1, sizeof(Sexy::WidgetManager));
	b->mApp = cur->mApp = preview->mApp = app;
	cur->mBoard = preview->mBoard = b;
	b->mChallenge = (Challenge*)calloc(1, sizeof(Challenge));
	b->mAdvice = (MessageWidget*)1;
	b->mCursorObject = cur;
	b->mCursorPreview = preview;
	b->mSeedBank = (SeedBank*)calloc(1, sizeof(SeedBank));
	b->mSeedBank->mNumPackets = 1;
	b->mBoardFadeOutCounter = -1;
	b->mX = 4;
	b->mY = 7;
	b->mGridSquareType[1][2] = GRIDSQUARE_GRASS;
	b->mGridSquareType[8][4] = GRIDSQUARE_GRASS;
	CHECK(NewCursorManager::Context(b, 719, 499).mOnLawn);
	CHECK(!NewCursorManager::Context(b, 720, 499).mOnLawn && !NewCursorManager::Context(b, 719, 500).mOnLawn);
	mouse->mLastMouseX = 105;
	mouse->mLastMouseY = 214;
	app->mWidgetManager = mouse;
	app->mGameScene = SCENE_PLAYING;
	cur->mCursorType = CURSOR_TYPE_PLANT_FROM_GLOVE;
	CHECK(!NewCursorManager::SetCursorType(b, type));
	cur->mCursorType = CURSOR_TYPE_PLANT_FROM_BANK;
	CHECK(!NewCursorManager::SetCursorType(b, (CursorType)INT_MAX));
	CHECK(!NewCursorManager::SetCursorType(b, type));
	app->mPrimaryThreadId = GetCurrentThreadId();
	CHECK(NewCursorManager::SetCursorType(b, type));
	CHECK(returnedCards == 1 && tool.picked == 1 && cur->mSeedBankIndex == -1 && cur->mType == SEED_NONE);
	HookAsm::Register r = {};
	int args[8] = {};
	r.esp = (int)args;
	auto fire = [&](int address) {
		r.eip = 0;
		registered.at(address)(r);
		CHECK(!ModResourceFiles::gOwner);
	};
	r.esi = (int)cur;
	fire(0x4387ED);
	CHECK(r.eip == 0x438817 && cur->mVisible && cur->mX == 101 && cur->mY == 207);
	CHECK(tool.last.mOnLawn && tool.last.mCell.mCol == 1 && tool.last.mCell.mRow == 2);
	r.edi = (int)preview;
	fire(0x438DC8);
	CHECK(preview->mVisible && preview->mX == 80 && preview->mY == 200);
	CHECK(preview->mGridX == 1 && preview->mGridY == 2 && r.eip == 0x438E99);
	r.ebx = (int)preview;
	args[1] = (int)g;
	fire(0x438EB0);
	CHECK(r.eip && tool.previews == 1 && !g->mTransY && graphicsStack.empty());
	args[1] = (int)cur;
	args[2] = (int)g;
	fire(0x438820);
	CHECK(r.eip && tool.drawn == 1 && !g->mTransX && graphicsStack.empty());
	r.edi = (int)b;
	fire(0x40E728);
	CHECK(r.eip == 0x40E72F);
	fire(0x412190);
	CHECK(r.eip == 0x412311 && r.eax == type);

	ModMiniGameInfo info;
	LawnMapDefinition def;
	def.mColumns = 14;
	def.mRows = 10;
	gGame.mInfo = &info;
	gGame.mBoard = b;
	auto& map = gGame.mMap;
	CHECK(map.Build(def, BACKGROUND_1_DAY));
	map.Bind(b);
	map.SetZoom(1.25f, 40, 80);
	map.SetCamera(400, 500);
	r.eax = (int)b;
	r.edx = 440;
	r.ecx = 330;
	args[1] = 1;
	args[2] = type;
	fire(0x411060);
	CHECK(r.eip && tool.presses == 1 && tool.last.mOnLawn && tool.last.mBoardX == 760 && tool.last.mBoardY == 780);
	CHECK(tool.last.mCell.mCol == 9 && tool.last.mCell.mRow == 7);
	r.ecx = (int)b;
	args[1] = 455;
	args[2] = 330;
	args[3] = 1;
	fire(0x412540);
	fire(0x412540);
	CHECK(tool.released == 1 && tool.last.mX == 455 && !r.eip);
	r.ecx = 330;
	args[1] = -1;
	args[2] = type;
	fire(0x411060);
	CHECK(!r.eip && tool.presses == 1);
	b->mPaused = true;
	args[1] = 1;
	fire(0x411060);
	CHECK(r.eip && tool.presses == 1);
	b->mPaused = false;
	gGame = {};

	// TID3 is emitted only while a new tool is held, and keys include the owner.
	bytes.clear();
	SaveGameContext save = {};
	CHECK(BoardTypeSave::SyncTypes(&save, b) && *(int*)bytes.data() == 0x33444954);
	auto& entries = NewCursorManager::gCursors;
	std::swap(entries[0], entries[1]);
	CHECK(NewCursorManager::GetType(&first, tool.GetTypeId()) == type2);
	auto load = Reader();
	CHECK(BoardTypeSave::SyncTypes(&load, b) && load.mBuffer.mReadBitPos == bytes.size() * 8);
	BoardTypeSave::RestoreBackground(&load, b);
	BoardTypeSave::RestoreCards(&load, b);
	CHECK(!load.mFailed && cur->mCursorType == type2 && !preview->mVisible && tool.loaded == 0);
	app->mBoard = b;
	r.ebp = (int)app;
	fire(0x44F81D);
	fire(0x44F81D);
	CHECK(tool.loaded == 1 && other.loaded == 0);
	args[1] = 2;
	args[2] = type2;
	fire(0x411060);
	CHECK(tool.presses == 2 && tool.cleared == 1 && cur->mCursorType == CURSOR_TYPE_NORMAL);
	CHECK(NewCursorManager::SetCursorType(b, type2));
	CHECK(NewCursorManager::SetCursorType(b, CURSOR_TYPE_NORMAL) && tool.cleared == 2);
	fire(0x412190);
	CHECK(!r.eip);
	entries.pop_back();
	HasWarning::Reset();
	auto oldPrompts = cleanupPrompts;
	acceptCleanup = false;
	load = Reader();
	CHECK(!BoardTypeSave::SyncTypes(&load, b) && HasWarning::Cancelled());
	HasWarning::Reset();
	acceptCleanup = true;
	cur->mCursorType = type;
	load = Reader();
	CHECK(BoardTypeSave::SyncTypes(&load, b));
	b->mAdvice = nullptr;
	BoardTypeSave::RestoreCards(&load, b);
	CHECK(!load.mFailed && cur->mCursorType == CURSOR_TYPE_NORMAL);
	fire(0x44F81D);
	CHECK(tool.loaded == 1 && other.loaded == 0);
	HasWarning::Reset();
	cleanupPrompts = oldPrompts;
	acceptCleanup = false;
	entries.clear();
	bytes.clear();
	registered = oldHooks;
	free(b->mSeedBank);
	free(b->mChallenge);
	free(mouse);
	free(g);
	free(preview);
	free(cur);
	free(b);
	free(app);
	puts("PASS: cursor pickup, UI path, preview, zoom, cancellation, TID3 reordering and missing tool cleanup");
}
