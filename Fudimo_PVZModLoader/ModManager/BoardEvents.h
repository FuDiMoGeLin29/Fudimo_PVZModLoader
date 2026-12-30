#pragma once
#include "EventStages.h"
#include "ExtendedState.h"
#include "ModConfigManager.h"
#include "BoardSave.h"
#include "NewGameObjectManager.h"
#include "NewTypingCheckManager.h"
#include "NewSceneManager.h"
#include "NewCrazyDaveManager.h"
#include "NewMessageManager.h"
#include "../PVZ/PVZ.h"

namespace BoardEvents
{
	// 只跟踪当前关卡。选卡、图鉴等界面使用的临时对象不应触发局内事件。
	inline Board* gBoard = nullptr;
	inline bool gStarted = false;
	inline bool gWon = false;

	inline void ResetBoard(Board* theBoard, bool resetData)
	{
		BoardSave::Clear();
		NewTypingCheckManager::Reset();
		NewSceneManager::Begin(theBoard);
		NewCrazyDaveManager::Begin(theBoard);
		NewGameObjectManager::Begin(theBoard);
		if (resetData) ExtendedState::Begin(theBoard);
		NewMessageManager::Begin(theBoard);
		gBoard = theBoard;
		gStarted = false;
		gWon = false;
	}

	inline void Begin(Board* b) { ResetBoard(b, true); }

	inline bool Playing(Board* b)
	{
		return b && b == gBoard && gStarted && !gWon && b->mApp && b->mApp->mBoard == b &&
			b->mApp->mGameScene == SCENE_PLAYING && !b->mPaused && !b->mLevelComplete && !b->mLevelAwardSpawned;
	}

	template<typename Func>
	void Dispatch(Board* theBoard, Func theFunc)
	{
		if (theBoard && theBoard == gBoard)
			ModEventManager::ForEach(ModEventManager::gBoardEvents, theFunc);
	}

	template<typename Func>
	bool Input(Board* theBoard, Func theFunc)
	{
		return Playing(theBoard) && ModEventManager::Consumed(theFunc);
	}

	inline void ChooseLawnMower(LawnMower* theMower, int theTypeCount)
	{
		if (!theMower || !theMower->mBoard) return;
		auto b = theMower->mBoard;
		auto choose = [&](BoardEventStage theStage) {
			auto aType = theMower->mMowerType;
			if (!EventStages::Dispatch(b, { .mStage = theStage, .mY = theMower->mRow,
				.mMower = theMower, .mMowerType = &aType })) return false;
			if (b == gBoard && aType >= 0 && aType < theTypeCount) theMower->mMowerType = aType;
			return true;
		};
		if (choose(BoardEventStage::ChooseLawnMowerBegin)) return;
		Dispatch(b, [&](IBoardEvent* e) {
			auto type = theMower->mMowerType;
			e->ChooseLawnMower(b, theMower->mRow, type);
			if (type >= NUM_MOWER_TYPES && type < theTypeCount) theMower->mMowerType = type;
		});
		if (b == gBoard) choose(BoardEventStage::ChooseLawnMowerAfterModifiers);
	}

	inline bool KeyDown(Board* theBoard, int theKey)
	{
		if (!Playing(theBoard)) return false;
		return ModConfigManager::KeyDown(theBoard, theKey) ||
			ModEventManager::Consumed([=](IBoardEvent* e) { return e->KeyDown(theBoard, theKey); });
	}

	inline void Start(Board* b)
	{
		if (!b || b != gBoard || gStarted) return;
		gStarted = true;
		Dispatch(b, [=](IBoardEvent* e) { e->StartLevel(b); });
	}

	inline void Loaded(Board* b)
	{
		if (!b) return;
		gBoard = b;
		gStarted = true;
		gWon = false;
		BoardSave::Restore(b);
		Dispatch(b, [=](IBoardEvent* e) { e->OnLoaded(b); });
	}

	inline void End(Board* b)
	{
		if (!b || b != gBoard) return;
		bool aWon = gWon;
		gWon = true;
		NewCrazyDaveManager::End(b);
		if (b != gBoard) return;
		// Stop dispatch before EndLevel. Keep the outgoing board's counters
		// available to listeners, and do not clear a new board started by one.
		ResetBoard(nullptr, false);
		ModEventManager::ForEach(ModEventManager::gBoardEvents, [=](IBoardEvent* e) { e->EndLevel(b, aWon); });
		if (!gBoard) ExtendedState::Begin(nullptr);
	}

	inline void Draw(Board* b, Sexy::Graphics* g)
	{
		if (!gStarted || !g) return;
		Dispatch(b, [=](IBoardEvent* e) {
			g->PushState();
			e->Draw(b, g);
			g->PopState();
			});
	}

	inline int AddSunMoney(Board* b, int theAmount)
	{
		if (theAmount <= 0 || !b || b != gBoard || ModEventManager::gBoardEvents.empty()) return theAmount;
		Dispatch(b, [&](IBoardEvent* e) { e->AddSunMoney(b, theAmount); });
		return std::clamp(theAmount, 0, 9990);
	}
}
