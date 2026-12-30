#include "EventStages.h"
#include "NewCursorManager.h"
#include "MiniGameManager.h"
#include "MiniGameMap.h"
#include "ModResourceFiles.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"

namespace NewCursorManager
{
	static_assert(CURSOR_TYPE_NORMAL == 0 && CURSOR_TYPE_SHOVEL == 6 && NUM_CURSOR_TYPES == 18);
	static_assert(sizeof(CursorObject) == 0x4C && offsetof(CursorObject, mCursorType) == 0x30);
	static_assert(offsetof(CursorPreview, mGridX) == 0x24 && offsetof(Board, mCursorObject) == 0x138);
	static_assert(offsetof(Sexy::WidgetManager, mLastMouseX) == 0xE0);
	static_assert(offsetof(LawnApp, mPrimaryThreadId) == 0x33C);

	static std::vector<Registration> gCursors;
	static bool gClosed = false;
	static bool gReady = false;
	static bool gClearing = false;
	static CursorObject* gPendingRestore = nullptr;
	static CursorObject* gPressed = nullptr;
	static CursorType gPressedType = CURSOR_TYPE_INVALID;

	const std::vector<Registration>& GetRegistrations()
	{
		return gCursors;
	}

	CursorType GetType(const ModInformation* theMod, const char* theTypeId)
	{
		if (!theMod || !theTypeId || !*theTypeId) return CURSOR_TYPE_INVALID;
		for (size_t i = 0; i < gCursors.size(); ++i)
			if (gCursors[i].mMod == theMod && gCursors[i].mId == theTypeId)
				return (CursorType)(NUM_CURSOR_TYPES + i);
		return CURSOR_TYPE_INVALID;
	}

	CursorType Register(INewCursor* theCursor, ModInformation* theMod)
	{
		if (gClosed || !theMod || !theCursor || theCursor->GetVTableVersion() != 1 ||
			gCursors.size() >= INT_MAX - NUM_CURSOR_TYPES) return CURSOR_TYPE_INVALID;
		const char* id = theCursor->GetTypeId();
		if (!id || !*id || strlen(id) > MAX_SYNCED_MOD_ID_SIZE) return CURSOR_TYPE_INVALID;
		if (GetType(theMod, id) != CURSOR_TYPE_INVALID) return CURSOR_TYPE_INVALID;
		auto type = (CursorType)(NUM_CURSOR_TYPES + gCursors.size());
		gCursors.push_back({ theMod, theCursor, id });
		return type;
	}

	static const Registration* Find(CursorType type)
	{
		if (!gReady || type < NUM_CURSOR_TYPES) return nullptr;
		size_t i = type - NUM_CURSOR_TYPES;
		return i < gCursors.size() ? &gCursors[i] : nullptr;
	}

	static const Registration* Current(Board* board)
	{
		return board && board->mCursorObject ? Find(board->mCursorObject->mCursorType) : nullptr;
	}

	static bool Playing(Board* board)
	{
		return board && board->mApp && board->mApp->mGameScene == SCENE_PLAYING &&
			!board->mPaused && !board->mTimeStopCounter && board->mBoardFadeOutCounter < 0;
	}

	bool SetCursorType(Board* board, CursorType type)
	{
		if (!board || !board->mApp || board->mApp->mPrimaryThreadId != GetCurrentThreadId() ||
			!board->mCursorObject || gClearing) return false;
		auto entry = Find(type);
		if (type != CURSOR_TYPE_NORMAL && (!entry || !Playing(board))) return false;
		auto cursor = board->mCursorObject;
		auto old = cursor->mCursorType;
		if (old == type) return true;

		// 手套和独轮车持有实体，不能绕过花园逻辑丢弃它们。
		if (old == CURSOR_TYPE_PLANT_FROM_GLOVE || old == CURSOR_TYPE_PLANT_FROM_DUPLICATOR ||
			old == CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW) return false;
		if (old != CURSOR_TYPE_NORMAL)
		{
			if (!board->mChallenge || !board->mAdvice) return false;
			if (old == CURSOR_TYPE_PLANT_FROM_BANK && (!board->mSeedBank ||
				(unsigned)cursor->mSeedBankIndex >= (unsigned)board->mSeedBank->mNumPackets)) return false;
			if (old == CURSOR_TYPE_PLANT_FROM_USABLE_COIN && !board->mCoins.DataArrayTryToGet(cursor->mCoinID))
				return false;
			board->RefreshSeedPacketFromCursor(); // 原版最终调用 ClearCursor
		}
		if (board->mCursorPreview) board->mCursorPreview->mVisible = false;
		if (entry)
		{
			cursor->mCursorType = type;
			cursor->mSeedBankIndex = -1;
			cursor->mType = cursor->mImitaterType = SEED_NONE;
			ModResourceFiles::Scope scope(*entry->mMod);
			entry->mCursor->OnPickedUp(cursor);
		}
		board->UpdateCursor();
		return true;
	}

	void MarkRestored(CursorObject* theCursor)
	{
		// 此处 SyncBoard 尚未执行 FixBoardAfterLoad，不能解引用存档里的 mBoard 和 mApp。
		gPendingRestore = theCursor;
		gPressed = nullptr;
	}

	static void Clear(Board* board)
	{
		if (gPendingRestore && board && board->mCursorObject == gPendingRestore)
		{
			gPendingRestore = nullptr; // 读档中断，或关卡回调已换了工具
			return;
		}
		auto entry = Current(board);
		if (gClearing || !entry) return;
		gClearing = true;
		gPressed = nullptr;
		if (board->mCursorPreview) board->mCursorPreview->mVisible = false;
		ModResourceFiles::Scope scope(*entry->mMod);
		entry->mCursor->OnCleared(board->mCursorObject);
		gClearing = false;
	}

	static CursorContext Context(Board* board, int x, int y)
	{
		CursorContext c;
		c.mBoard = board;
		c.mCursor = board->mCursorObject;
		c.mX = x;
		c.mY = y;
		if (auto map = MiniGameManager::GetBoardMap(board))
		{
			c.mMap = map;
			c.mBoardX = map->mViewX + map->WorldX(x);
			c.mBoardY = map->mViewY + map->WorldY(y);
			c.mOnLawn = map->ScreenToCell(x, y, c.mCell);
			return c;
		}
		c.mBoardX = x;
		c.mBoardY = y;
		int col = board->PixelToGridX(x, y);
		int row = board->PixelToGridY(x, y);
		bool six = board->StageHas6Rows();
		if ((unsigned)col >= MAX_GRID_SIZE_X || (unsigned)row >= (six ? 6u : 5u)) return c;
		auto& cell = c.mCell;
		cell.mX = board->GridToPixelX(col, row);
		cell.mY = board->GridToPixelY(col, row);
		cell.mWidth = LAWN_GRIDXWIDTH;
		bool roof = board->StageHasRoof();
		cell.mHeight = six || roof ? 85 : 100;
		cell.mRightY = roof && col + 1 < MAX_GRID_SIZE_X ? board->GridToPixelY(col + 1, row) : cell.mY;
		cell.mTile.mGround = board->mGridSquareType[col][row];
		// 1051 会把草坪右侧和底边之外的坐标钳到最后一格。行间仍沿用原版屋顶的选格规则。
		if (cell.mTile.mGround == GRIDSQUARE_NONE || x < cell.mX || x >= cell.mX + cell.mWidth) return c;
		int top = cell.mY + (cell.mRightY - cell.mY) * (x - cell.mX) / cell.mWidth;
		if ((row == 0 && y < top) || (row == (six ? 5 : 4) && y >= top + cell.mHeight)) return c;
		cell.mCol = col;
		cell.mRow = row;
		c.mOnLawn = true;
		return c;
	}

	static CursorContext AtMouse(Board* board)
	{
		auto manager = board->mApp->mWidgetManager;
		return Context(board, manager->mLastMouseX - board->mX, manager->mLastMouseY - board->mY);
	}

	static void Draw(Board* board, Sexy::Graphics* g, bool preview)
	{
		auto entry = Current(board);
		if (!entry || !g || !Playing(board)) return;
		auto c = AtMouse(board);
		if (preview && !c.mOnLawn) return;
		ModResourceFiles::Scope scope(*entry->mMod);
		g->PushState();
		if (preview) entry->mCursor->DrawPreview(c, g);
		else entry->mCursor->Draw(c, g);
		g->PopState();
	}

	// 1051 已处理菜单、拾取物和 Challenge::MouseDown。让新增类型走同一个工具分支。
	static void __stdcall DispatchTool(HookAsm::Register& r)
	{
		auto board = (Board*)r.edi;
		if (!Current(board)) return;
		r.eax = board->mCursorObject->mCursorType;
		r.eip = 0x412311;
	}

	static void __stdcall MouseDown(HookAsm::Register& r)
	{
		auto board = (Board*)r.eax;
		auto args = (int*)r.esp;
		auto type = (CursorType)args[2];
		auto take = [&](BoardEventStage stage) {
			return EventStages::Dispatch(board, { .mStage = stage, .mX = r.edx, .mY = r.ecx,
				.mClickCount = args[1], .mCursorType = type });
		};
		if (take(BoardEventStage::ToolBegin))
		{
			r.eip = HookAsm::Asm_Ret(8);
			return;
		}
		if (type < NUM_CURSOR_TYPES || args[1] < 0) return; // 右键由原版清空并播放取消音效
		r.eip = HookAsm::Asm_Ret(8);
		auto entry = Find(type);
		if (!entry || !Playing(board) || !board->mCursorObject) return;
		ModResourceFiles::Scope scope(*entry->mMod);
		auto c = Context(board, r.edx, r.ecx);
		bool keep = entry->mCursor->MouseDown(c, args[1]);
		if (take(BoardEventStage::ToolAfterCustom) || !board->mCursorObject ||
			board->mCursorObject->mCursorType != type) return;
		if (!keep) board->ClearCursor();
		else
		{
			gPressed = board->mCursorObject;
			gPressedType = type;
		}
	}

	static void __stdcall MouseUp(HookAsm::Register& r)
	{
		auto board = (Board*)r.ecx;
		auto aStack = (int*)r.esp;
		if (EventStages::Dispatch(board, { .mStage = BoardEventStage::MouseUpBegin,
			.mX = aStack[1], .mY = aStack[2], .mClickCount = aStack[3] }))
		{
			gPressed = nullptr;
			r.eip = HookAsm::Asm_Ret(12);
			return;
		}
		if (!gPressed || !board || board->mCursorObject != gPressed) return;
		gPressed = nullptr;
		auto entry = Current(board);
		if (!entry || board->mCursorObject->mCursorType != gPressedType || !Playing(board)) return;
		auto args = (int*)r.esp;
		ModResourceFiles::Scope scope(*entry->mMod);
		entry->mCursor->MouseUp(Context(board, args[1], args[2]), args[3]);
		// 不吞掉 Widget::MouseUp 和原版菜单的松开事件。
	}

	bool Init()
	{
		using namespace HookAsm;
		if (gClosed) return false;
		gClosed = true;
		// 与关卡事件共用入口，未注册自定义光标时仍处理原版鼠标和工具事件。
		if (HookBegin((LPVOID)0x412540, MouseUp) != ErrorOk ||
			HookBegin((LPVOID)0x411060, MouseDown) != ErrorOk) return false;
		if (gCursors.empty()) return true;

		// 原版已经检查了场景、鼠标是否在窗口内，并更新了 mReanimCursorID。
		if (HookBegin((LPVOID)0x4387ED, [](HookAsm::Register& r) {
			auto cursor = (CursorObject*)r.esi;
			auto entry = Find(cursor->mCursorType);
			if (!entry) return;
			r.eip = 0x438817;
			cursor->mVisible = Playing(cursor->mBoard);
			if (!cursor->mVisible) return;
			auto c = AtMouse(cursor->mBoard);
			cursor->mX = c.mX;
			cursor->mY = c.mY;
			ModResourceFiles::Scope scope(*entry->mMod);
			entry->mCursor->Update(c);
		}) != ErrorOk) return false;

		if (HookBegin((LPVOID)0x438820, [](HookAsm::Register& r) {
			auto cursor = *(CursorObject**)(r.esp + 4);
			if (cursor->mCursorType < NUM_CURSOR_TYPES) return;
			Draw(cursor->mBoard, *(Sexy::Graphics**)(r.esp + 8), false);
			r.eip = Asm_Ret(8);
		}) != ErrorOk) return false;

		// 预览由原版绘制队列在场地坐标下平移。这里不能再减一次镜头位置。
		if (HookBegin((LPVOID)0x438DC8, [](HookAsm::Register& r) {
			auto preview = (CursorPreview*)r.edi;
			auto board = preview->mBoard;
			if (!Current(board)) return;
			r.eip = 0x438E99;
			preview->mVisible = false;
			if (!Playing(board)) return;
			auto c = AtMouse(board);
			preview->mGridX = c.mCell.mCol;
			preview->mGridY = c.mCell.mRow;
			if (!c.mOnLawn) return;
			preview->mX = board->GridToPixelX(c.mCell.mCol, c.mCell.mRow);
			preview->mY = board->GridToPixelY(c.mCell.mCol, c.mCell.mRow);
			preview->mVisible = true;
		}) != ErrorOk) return false;
		if (HookBegin((LPVOID)0x438EB0, [](HookAsm::Register& r) {
			auto preview = (CursorPreview*)r.ebx;
			if (!Current(preview->mBoard)) return;
			Draw(preview->mBoard, *(Sexy::Graphics**)(r.esp + 4), true);
			r.eip = Asm_Ret(4);
		}) != ErrorOk) return false;

		// 仅在原版决定显示普通箭头时隐藏它，菜单、对话框和手形提示仍按原版处理。
		if (HookBegin((LPVOID)0x40E728, [](HookAsm::Register& r) {
			if (Current((Board*)r.edi)) r.eip = 0x40E72F;
		}) != ErrorOk) return false;
		if (HookBegin((LPVOID)0x412330, [](HookAsm::Register& r) { Clear((Board*)r.edi); }) != ErrorOk ||
			HookBegin((LPVOID)0x408690, [](HookAsm::Register& r) { Clear((Board*)r.ecx); }) != ErrorOk ||
			HookBegin((LPVOID)0x412190, DispatchTool) != ErrorOk) return false;
		// 1051 的 TryLoadGame 成功分支。排在小游戏恢复地图和 OnLoaded 之后、继续对话框之前。
		if (HookBegin((LPVOID)0x44F81D, [](HookAsm::Register& r) {
			auto app = (LawnApp*)r.ebp;
			auto board = app->mBoard;
			auto cursor = gPendingRestore;
			gPendingRestore = nullptr;
			if (!cursor || !board || board->mCursorObject != cursor || cursor->mBoard != board || cursor->mApp != app) return;
			if (auto entry = Current(board))
			{
				ModResourceFiles::Scope scope(*entry->mMod);
				entry->mCursor->OnLoaded(cursor);
			}
		}) != ErrorOk) return false;
		gReady = true;
		return true;
	}
}
