#include "../PVZ/PVZ.h"
#include "../PVZ/Lawn/CursorObject.h"
#include "../PVZ/Lawn/MessageWidget.h"
#include "../PVZ/TodLib/TodStringFile.h"
#include "NewCrazyDaveManager.h"
#include "BoardEvents.h"
#include "MiniGameManager.h"
#include "MiniGameMap.h"
#include "SeedBankPages.h"
#include "ExtraClassSyncFuncs.h"
#include "TypeSave.h"

namespace NewCrazyDaveManager
{
	using DialogTable = NewTypeTable<INewCrazyDaveDialog, ModType::CrazyDaveDialog, 1>;
	static DialogTable gDialogs;

	// 只保存逻辑状态。脚本、卡片类型、文本、坐标由当前 Mod 重新提供。
	struct Progress
	{
		Board* mBoard = nullptr;
		CrazyDaveDialogType mType = CRAZY_DAVE_DIALOG_NONE;
		int mVersion = 0;
		int mStep = 0;
		int mTicks = 0;
		int mSun = 0;
		bool mEntered = false;
		bool mCompleted = false;
		ReanimationID mDave = {};
		ParticleSystemID mArrow = {};
	};

	static Progress gPending;
	static Progress gDialog;
	static CrazyDaveStep gStep;
	static std::string gText;
	static bool gRestoring;
	static bool gSpoken;
	static bool gEnding;
	static bool gPinned;
	static int gArrowX, gArrowY;
	static int gRequestedSlot = -1;
	// 回调中可以结束当前对话，再打开另一个对话。调用返回后不再处理旧步骤。
	static unsigned gGeneration;

	CrazyDaveDialogType Register(INewCrazyDaveDialog* dialog, ModInformation* mod)
	{
		if (!dialog || !mod || dialog->GetVTableVersion() != 1) return (CrazyDaveDialogType)-1;
		ModResourceFiles::Scope scope(*mod);
		if (dialog->GetStepCount() <= 0 || dialog->GetSaveVersion() <= 0) return (CrazyDaveDialogType)-1;
		return (CrazyDaveDialogType)gDialogs.Register(mod, dialog);
	}

	bool Enabled() { return !gDialogs.Empty(); }

	static bool Active(const Board* b)
	{
		return b && gDialog.mBoard == b && gDialog.mType != CRAZY_DAVE_DIALOG_NONE;
	}

	static bool InStep(Board* b)
	{
		return Active(b) && gDialog.mEntered && BoardEvents::Playing(b);
	}

	static bool OwnsDave(LawnApp* app)
	{
		return gDialog.mDave && app->mCrazyDaveReanimID == gDialog.mDave;
	}

	bool HasBubble()
	{
		return gDialog.mDave && gDialog.mBoard && gDialog.mBoard->mApp && OwnsDave(gDialog.mBoard->mApp);
	}

	static void RemoveArrow(Board* b)
	{
		if (gDialog.mArrow && b->mTutorialParticleID == gDialog.mArrow)
			b->TutorialArrowRemove();
		gDialog.mArrow = {};
	}

	static void ClearHint(Board* b)
	{
		RemoveArrow(b);
		if (b->mAdvice && b->mAdvice->mMessageStyle == MESSAGE_STYLE_TUTORIAL_LATER_STAY &&
			!gText.empty() && gText == b->mAdvice->mLabel)
			b->ClearAdviceImmediately();
		gText.clear();
	}

	static void Leave(Board* b, bool immediately)
	{
		auto app = b->mApp;
		if (!app || !OwnsDave(app)) return;
		if (immediately)
		{
			app->CrazyDaveDie();
			gDialog.mDave = {};
		}
		else if (app->mCrazyDaveState != CRAZY_DAVE_LEAVING)
			app->CrazyDaveLeave();
	}

	static void Finish(Board* b, bool completed)
	{
		auto entry = gDialogs.Find(gDialog.mType);
		++gGeneration;
		gDialog.mType = CRAZY_DAVE_DIALOG_NONE;
		gDialog.mEntered = false;
		gRestoring = false;
		ClearHint(b);
		Leave(b, !completed);
		if (entry)
		{
			ModResourceFiles::Scope scope(*entry->mMod);
			entry->mObject->OnEnd(b, completed);
		}
	}

	void Begin(Board* b)
	{
		++gGeneration;
		gDialog = { b };
		gPending = {};
		gText.clear();
		gRestoring = false;
	}

	void End(Board* b)
	{
		if (!b || b != gDialog.mBoard) return;
		if (Active(b)) Finish(b, false);
		else Leave(b, true);
	}

	static bool Start(Board* b, CrazyDaveDialogType type, int step)
	{
		auto entry = gDialogs.Find(type);
		if (!entry || !b || b != gDialog.mBoard || Active(b) || step < 0 || BoardEvents::gWon) return false;
		ModResourceFiles::Scope scope(*entry->mMod);
		if (step >= entry->mObject->GetStepCount()) return false;
		++gGeneration;
		auto dave = gDialog.mDave;
		gDialog = { b, type, entry->mObject->GetSaveVersion(), step };
		gDialog.mDave = dave;
		return true;
	}

	static bool Advance(Board* b)
	{
		if (!Active(b) || gEnding) return false;
		auto entry = gDialogs.Find(gDialog.mType);
		ModResourceFiles::Scope scope(*entry->mMod);
		auto generation = ++gGeneration;
		if (gDialog.mEntered)
		{
			gEnding = true;
			entry->mObject->OnStepEnd(b, gDialog.mStep);
			gEnding = false;
			if (generation != gGeneration) return true;
		}
		ClearHint(b);
		gDialog.mEntered = false;
		gRestoring = false;
		gDialog.mCompleted = false;
		gDialog.mTicks = 0;
		gDialog.mSun = 0;
		if (++gDialog.mStep >= entry->mObject->GetStepCount()) Finish(b, true);
		return true;
	}

	static bool MatchSeed(SeedType type, SeedType imitater = SEED_NONE)
	{
		return gStep.mSeedType == SEED_NONE || gStep.mSeedType == type ||
			(type == SEED_IMITATER && gStep.mSeedType == imitater);
	}

	static bool MatchSlot(int index)
	{
		return gStep.mSeedIndex < 0 || index == gStep.mSeedIndex;
	}

	static bool MatchGrid(int x, int y)
	{
		return (gStep.mGridX < 0 || gStep.mGridX == x) && (gStep.mGridY < 0 || gStep.mGridY == y);
	}

	static bool MatchPlant(Plant* plant)
	{
		return plant && MatchGrid(plant->mPlantCol, plant->mRow) && MatchSeed(plant->mSeedType, plant->mImitaterType);
	}

	static bool HoldingSeed(Board* b)
	{
		auto cursor = b->mCursorObject;
		return cursor && cursor->mCursorType == CURSOR_TYPE_PLANT_FROM_BANK &&
			MatchSlot(cursor->mSeedBankIndex) && MatchSeed(cursor->mType, cursor->mImitaterType);
	}

	static bool HoldingShovel(Board* b)
	{
		return b->mCursorObject && b->mCursorObject->mCursorType == CURSOR_TYPE_SHOVEL;
	}

	static int TargetSlot(SeedBank* bank)
	{
		if (!bank || !SeedBankPages::Valid(bank)) return -1;
		if (gStep.mSeedIndex < 0 && gStep.mSeedType == SEED_NONE && gStep.mArrow == CrazyDaveArrow::Auto)
			return -1; // 任意卡片均可时，不强行指定第一张或跳回第一页。
		int first = (std::max)(0, gStep.mSeedIndex);
		int target = -1;
		for (int i = first; i < bank->mNumPackets && MatchSlot(i); ++i)
		{
			auto packet = SeedBankPages::Packet(bank, i);
			if (!packet || packet->mPacketType == SEED_NONE || !MatchSeed(packet->mPacketType, packet->mImitaterType))
				continue;
			if (SeedBankPages::OnPage(bank, i)) return i;
			if (target < 0) target = i;
		}
		return target;
	}

	static CrazyDaveArrow Arrow(Board* b)
	{
		if (gStep.mArrow != CrazyDaveArrow::Auto) return gStep.mArrow;
		switch (gStep.mAction)
		{
		case CrazyDaveAction::SelectSeed: return CrazyDaveArrow::SeedPacket;
		case CrazyDaveAction::Plant: return HoldingSeed(b) ? CrazyDaveArrow::Grid : CrazyDaveArrow::SeedPacket;
		case CrazyDaveAction::PickShovel: return CrazyDaveArrow::Shovel;
		case CrazyDaveAction::Shovel: return HoldingShovel(b) ? CrazyDaveArrow::Grid : CrazyDaveArrow::Shovel;
		default: return CrazyDaveArrow::None;
		}
	}

	static bool LocateArrow(Board* b, int& x, int& y, bool& screen)
	{
		x = gStep.mArrowX;
		y = gStep.mArrowY;
		screen = true;
		switch (Arrow(b))
		{
		case CrazyDaveArrow::SeedPacket:
		{
			auto bank = b->mSeedBank;
			int slot = TargetSlot(bank);
			if (slot < 0) return false;
			if (!SeedBankPages::OnPage(bank, slot))
			{
				// 翻页事件可以取消操作、结束脚本或更换卡槽。不能沿用先前的指针。
				if (gRequestedSlot == slot) return false;
				gRequestedSlot = slot;
				auto generation = gGeneration;
				SeedBankPages::ShowSlot(bank, slot);
				if (generation != gGeneration || bank != b->mSeedBank || !SeedBankPages::OnPage(bank, slot))
					return false;
			}
			auto packet = SeedBankPages::Packet(bank, slot);
			if (!packet || packet->mPacketType == SEED_NONE || !MatchSeed(packet->mPacketType, packet->mImitaterType))
				return false;
			x += bank->mX + packet->mX;
			y += bank->mY + packet->mY;
			break;
		}
		case CrazyDaveArrow::Grid:
		{
			int col = gStep.mGridX, row = gStep.mGridY;
			if (col < 0 || row < 0) return false;
			screen = false;
			if (auto map = MiniGameManager::GetBoardMap(b))
			{
				if (!map->Contains(col, row)) return false;
			}
			else if (col >= MAX_GRID_SIZE_X || row >= MAX_GRID_SIZE_Y) return false;
			x += b->GridToPixelX(col, row) + 15;
			y += b->GridToPixelY(col, row) - 20;
			break;
		}
		case CrazyDaveArrow::Shovel:
		{
			auto rect = b->GetShovelButtonRect();
			x += rect.mX + rect.mWidth / 2 - 25;
			y += rect.mY + rect.mHeight - 65;
			break;
		}
		case CrazyDaveArrow::Screen: break;
		default: return false;
		}
		return true;
	}

	static void UpdateArrow(Board* b)
	{
		// 冒险模式的箭头和教程共用一个原版粒子槽，不能替换其他步骤的箭头。
		if (b->mTutorialParticleID && b->mTutorialParticleID != gDialog.mArrow) return;
		int x, y;
		bool screen;
		auto generation = gGeneration;
		bool located = LocateArrow(b, x, y, screen);
		if (generation != gGeneration) return;
		if (!located)
		{
			RemoveArrow(b);
			return;
		}
		if (gDialog.mArrow && b->mTutorialParticleID == gDialog.mArrow && gArrowX == x && gArrowY == y &&
			gPinned == screen && b->mApp->ParticleTryToGet(gDialog.mArrow)) return;
		auto arrow = b->TutorialArrowShow(x, y);
		gDialog.mArrow = b->mTutorialParticleID;
		gArrowX = x;
		gArrowY = y;
		gPinned = screen;
		if (arrow && screen)
			if (auto map = MiniGameManager::GetBoardMap(b)) map->PinScreenParticle(arrow, (float)x, (float)y, 0, 0);
	}

	static bool BeginStep(Board* b, INewCrazyDaveDialog* dialog)
	{
		auto generation = gGeneration;
		auto step = dialog->GetStep(b, gDialog.mStep);
		if (generation != gGeneration) return false;
		gStep = step;
		gRequestedSlot = -1;
		gSpoken = false;
		gText.clear();
		if (step.mText && *step.mText) gText = TodStringTranslateFix(step.mText).c_str();
		gStep.mText = nullptr;
		if (step.mAction == CrazyDaveAction::Say)
		{
			if (gText.empty())
			{
				Finish(b, false);
				return false;
			}
			// 等待原版对话退场，绝不接管别的戴夫。相邻两句共用一次进场。
			auto app = b->mApp;
			if (app->mCrazyDaveState != CRAZY_DAVE_OFF && !OwnsDave(app)) return false;
			if (app->mCrazyDaveState == CRAZY_DAVE_LEAVING) return false;
			if (!OwnsDave(app))
			{
				app->CrazyDaveEnter();
				gDialog.mDave = app->mCrazyDaveReanimID;
			}
		}
		else
		{
			// 1051 的 CanInteractWithBoardButtons 在戴夫退场期间仍拒绝铲子命中。
			// 这两步必须先结束我们拥有的退场动画，不能出现亮着的箭头指向无效按钮。
			Leave(b, step.mAction == CrazyDaveAction::PickShovel || step.mAction == CrazyDaveAction::Shovel);
			if (b->mAdvice && !gText.empty())
			{
				// 原版 MessageWidget 的标签只容纳 127 字节，保留完整的双字节字符。
				size_t n = 0;
				while (n < gText.size())
				{
					size_t next = n + (IsDBCSLeadByteEx(CP_ACP, (BYTE)gText[n]) ? 2 : 1);
					if (next >= sizeof(b->mAdvice->mLabel) || next > gText.size()) break;
					n = next;
				}
				gText.resize(n);
				b->mAdvice->SetLabel(std_string_PVZ(gText.c_str()), MESSAGE_STYLE_TUTORIAL_LATER_STAY);
			}
		}
		bool restoring = gRestoring;
		gRestoring = false;
		gDialog.mEntered = true;
		dialog->OnStepBegin(b, gDialog.mStep, restoring);
		return generation == gGeneration;
	}

	static bool Done(Board* b)
	{
		if (gDialog.mCompleted) return true;
		switch (gStep.mAction)
		{
		case CrazyDaveAction::Say: return gSpoken && gStep.mTicks > 0 && gDialog.mTicks >= gStep.mTicks;
		case CrazyDaveAction::SelectSeed: return HoldingSeed(b);
		case CrazyDaveAction::PickShovel: return HoldingShovel(b);
		case CrazyDaveAction::CollectSun: return gDialog.mSun >= gStep.mSun;
		case CrazyDaveAction::Wait: return gDialog.mTicks >= gStep.mTicks;
		default: return false;
		}
	}

	bool Update(Board* b)
	{
		if (b != gDialog.mBoard || (!gDialog.mDave && !Active(b)) || !BoardEvents::Playing(b)) return false;
		auto app = b->mApp;
		if (OwnsDave(app) && !b->IsScaryPotterDaveTalking()) app->UpdateCrazyDave();
		if (!OwnsDave(app)) gDialog.mDave = {};
		auto entry = gDialogs.Find(gDialog.mType);
		if (!entry) return false;
		ModResourceFiles::Scope scope(*entry->mMod);
		if (!gDialog.mEntered && !BeginStep(b, entry->mObject)) return false;
		bool pause = gStep.mPause == CrazyDavePause::Pause ||
			(gStep.mPause == CrazyDavePause::Default && gStep.mAction == CrazyDaveAction::Say);
		if (gStep.mAction == CrazyDaveAction::Say && !gSpoken)
		{
			if (!OwnsDave(app))
			{
				Finish(b, false);
				return false;
			}
			if (app->mCrazyDaveState == CRAZY_DAVE_ENTERING) return pause;
			app->CrazyDaveTalkMessage(std_string_PVZ(gText.c_str()));
			gSpoken = true;
		}
		auto generation = gGeneration;
		UpdateArrow(b);
		if (generation != gGeneration) return pause;
		// 种植、铲除和阳光结算已在本帧之外完成。跳过最后一次 UpdateStep，避免补发任务物品。
		if (gDialog.mCompleted || (gStep.mAction == CrazyDaveAction::CollectSun && Done(b)))
		{
			Advance(b);
			return pause;
		}
		if (gDialog.mTicks < INT_MAX) ++gDialog.mTicks;
		bool advance = entry->mObject->UpdateStep(b, gDialog.mStep, gDialog.mTicks);
		if (generation == gGeneration && (advance || Done(b))) Advance(b);
		return pause;
	}

	void Draw(Board* b, Sexy::Graphics* g)
	{
		if (!b || b != gDialog.mBoard || !gDialog.mDave || !g) return;
		auto app = b->mApp;
		if (!OwnsDave(app) || app->mGameScene != SCENE_PLAYING ||
			app->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN || app->mGameMode == GAMEMODE_TREE_OF_WISDOM ||
			b->IsScaryPotterDaveTalking()) return;
		g->PushState();
		g->mTransX -= b->mX;
		g->mTransY -= b->mY;
		app->DrawCrazyDave(g);
		g->PopState();
	}

	bool MouseDown(Board* b, int count)
	{
		if (count < 1 || !Active(b) || !BoardEvents::Playing(b)) return false;
		// 两句之间没有生效的下一步，拦住同一帧的重复点击。
		if (!gDialog.mEntered) return OwnsDave(b->mApp);
		if (gStep.mAction != CrazyDaveAction::Say) return false;
		if (gSpoken) Advance(b);
		return true;
	}

	bool KeyDown(Board* b, int key)
	{
		if ((key != VK_SPACE && key != VK_RETURN) || !Active(b) || !BoardEvents::Playing(b)) return false;
		if (!gDialog.mEntered) return OwnsDave(b->mApp);
		if (gStep.mAction == CrazyDaveAction::Say)
		{
			if (gSpoken) Advance(b);
			return true;
		}
		return gStep.mSkippable && Advance(b);
	}

	bool BlockHit(Board* b, HitResult* hit, int count)
	{
		if (!InStep(b) || !gStep.mRestrictInput || count < 1 || !hit) return false;
		if (hit->mObjectType == OBJECT_TYPE_MENU_BUTTON || hit->mObjectType == OBJECT_TYPE_STORE_BUTTON) return false;
		switch (gStep.mAction)
		{
		case CrazyDaveAction::SelectSeed:
		case CrazyDaveAction::Plant:
		{
			if (HoldingSeed(b) && gStep.mAction == CrazyDaveAction::Plant) return false;
			if (hit->mObjectType == OBJECT_TYPE_COIN) return false;
			if (hit->mObjectType != OBJECT_TYPE_SEEDPACKET) return true;
			auto packet = (SeedPacket*)hit->mObject;
			return !packet || !MatchSlot(packet->mIndex) || !MatchSeed(packet->mPacketType, packet->mImitaterType);
		}
		case CrazyDaveAction::PickShovel:
		case CrazyDaveAction::Shovel:
			if (hit->mObjectType == OBJECT_TYPE_SHOVEL) return false;
			return !HoldingShovel(b) || hit->mObjectType != OBJECT_TYPE_PLANT || !MatchPlant((Plant*)hit->mObject);
		case CrazyDaveAction::CollectSun: return hit->mObjectType != OBJECT_TYPE_COIN;
		default: return false;
		}
	}

	bool BlockPlant(Board* b, int x, int y, SeedType type)
	{
		if (!InStep(b) || !gStep.mRestrictInput || gStep.mAction != CrazyDaveAction::Plant) return false;
		// 进入本步前可能已经拿起同种卡片。种植前与种植后的判定必须使用同一全局槽位。
		if (gStep.mSeedIndex >= 0 && !HoldingSeed(b)) return true;
		return !MatchGrid(x, y) || !MatchSeed(type, b->mCursorObject ? b->mCursorObject->mImitaterType : SEED_NONE);
	}

	void Planted(Board* b, Plant* plant)
	{
		if (InStep(b) && gStep.mAction == CrazyDaveAction::Plant && MatchPlant(plant) && !plant->mDead &&
			(gStep.mSeedIndex < 0 || HoldingSeed(b))) gDialog.mCompleted = true;
	}

	void Shoveled(Board* b, Plant* plant)
	{
		if (InStep(b) && gStep.mAction == CrazyDaveAction::Shovel && MatchPlant(plant) && plant->mDead)
			gDialog.mCompleted = true;
	}

	void AddSun(Board* b, int amount)
	{
		// 在事件决定放行、实际加钱前记录，扣费不会抵消同帧拾取的阳光。
		if (!InStep(b) || gStep.mAction != CrazyDaveAction::CollectSun || amount <= 0 || b->mSunMoney >= 9990) return;
		gDialog.mSun += (std::min)({ amount, 9990 - (std::max)(0, b->mSunMoney), INT_MAX - gDialog.mSun });
	}

	bool Sync(SaveGameContext* save, Board* b)
	{
		if (save->mReading) gPending = {};
		if (!SyncOptionalHeader(save, 0x31564443, Active(b) || (b == gDialog.mBoard && gDialog.mDave)))
			return !save->mFailed; // CDV1，旧存档没有此段
		Progress data = save->mReading ? Progress{} : gDialog;
		int type = data.mType, dave = data.mDave, arrow = data.mArrow;
		int flags = (data.mEntered || gRestoring ? 1 : 0) | (data.mCompleted ? 2 : 0);
		if (!TypeSave::Sync(save, ModType::CrazyDaveDialog, 1, type)) return false;
		save->SyncInt(data.mVersion);
		save->SyncInt(data.mStep);
		save->SyncInt(data.mTicks);
		save->SyncInt(data.mSun);
		save->SyncInt(flags);
		save->SyncInt(dave);
		save->SyncInt(arrow);
		if (save->mFailed || data.mStep < 0 || data.mSun < 0 || data.mTicks < 0 || (unsigned)flags > 3) return false;
		if (!save->mReading) return true;
		data.mBoard = b;
		data.mDave = (ReanimationID)dave;
		data.mArrow = (ParticleSystemID)arrow;
		auto entry = gDialogs.Find(type);
		if (entry)
		{
			ModResourceFiles::Scope scope(*entry->mMod);
			if (data.mVersion == entry->mObject->GetSaveVersion() && data.mStep < entry->mObject->GetStepCount())
			{
				data.mType = (CrazyDaveDialogType)type;
				data.mEntered = (flags & 1) != 0;
				data.mCompleted = (flags & 2) != 0;
			}
			else HasWarning::ConfirmCleanup();
		}
		gPending = data;
		return true;
	}

	void Restore(Board* b)
	{
		auto data = gPending;
		Begin(b);
		if (!b || data.mBoard != b) return;
		// 存档包含场上的粒子和动画，LawnApp 的戴夫状态却不在 Board 中。
		// 只清理本段记录的对象，再由当前脚本恢复显示，避免重复创建。
		auto app = b->mApp;
		if (data.mArrow && data.mArrow == b->mTutorialParticleID)
		{
			auto arrow = app->ParticleTryToGet(data.mArrow);
			if (!arrow) b->mTutorialParticleID = {};
			else if (arrow->mEffectType == PARTICLE_SEED_PACKET_PICK) b->TutorialArrowRemove();
		}
		if (data.mDave)
		{
			auto actor = app->ReanimationTryToGet(data.mDave);
			if (actor && actor->mReanimationType == REANIM_CRAZY_DAVE)
			{
				if (app->mCrazyDaveReanimID == data.mDave) app->CrazyDaveDie();
				else actor->ReanimationDie();
			}
		}
		if (!data.mType) return;
		gRestoring = data.mEntered;
		gDialog = data;
		gDialog.mEntered = false;
		gDialog.mArrow = {};
		gDialog.mDave = {};
	}
}

bool Board::StartCrazyDaveDialog(CrazyDaveDialogType type, int step)
{
	return NewCrazyDaveManager::Start(this, type, step);
}

bool Board::AdvanceCrazyDaveDialog()
{
	return NewCrazyDaveManager::Advance(this);
}

bool Board::StopCrazyDaveDialog()
{
	if (!NewCrazyDaveManager::Active(this)) return false;
	NewCrazyDaveManager::Finish(this, false);
	return true;
}

CrazyDaveDialogType Board::GetCrazyDaveDialogType() const
{
	return NewCrazyDaveManager::Active(this) ? NewCrazyDaveManager::gDialog.mType : CRAZY_DAVE_DIALOG_NONE;
}

int Board::GetCrazyDaveDialogStep() const
{
	return NewCrazyDaveManager::Active(this) ? NewCrazyDaveManager::gDialog.mStep : -1;
}
