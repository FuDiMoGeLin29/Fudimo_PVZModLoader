#include "EventStages.h"
#include "SeedBankPages.h"
#include "ModEventManager.h"
#include "ExtraClassSyncFuncs.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/TodLib/TodParticle.h"
#include "../PVZ/Lawn/LawnApp.h"
#include <cstring>
#include <vector>

namespace SeedBankPages
{
	static_assert(sizeof(SeedPacket) == 0x50 && sizeof(SeedBank) == 0x350);
	static_assert(offsetof(SeedBank, mSeedPackets) == 0x28 && offsetof(SeedBank, mCutSceneDarken) == 0x348);

	// 原版会整块读写 SeedBank。保留前十张卡和尾部两个计数器，翻页时只改变绘制和命中的起点。
	static Board* gBoard = nullptr;
	static SeedBank* gBank = nullptr;
	static std::vector<SeedPacket> gExtra;
	static std::vector<ParticleSystemID> gPageParticles;
	static int gPage = 0;
	static bool gHooksReady = false;

	void Clear(Board* theBoard)
	{
		if (theBoard && theBoard != gBoard) return;
		gBoard = nullptr;
		gBank = nullptr;
		gPage = 0;
		gPageParticles.clear();
		std::vector<SeedPacket>().swap(gExtra);
	}

	bool Paged(const SeedBank* theBank)
	{
		return theBank && theBank == gBank && theBank->mNumPackets == SEEDBANK_MAX + (int)gExtra.size();
	}

	bool Valid(const SeedBank* theBank)
	{
		if (!theBank) return !gBank;
		if (theBank == gBank) return Paged(theBank);
		return theBank->mNumPackets >= 0 && theBank->mNumPackets <= SEEDBANK_MAX;
	}

	SeedPacket* Packet(SeedBank* theBank, int theIndex)
	{
		if (!theBank || theIndex < 0) return nullptr;
		if (theIndex < SEEDBANK_MAX) return &theBank->mSeedPackets[theIndex];
		if (!Paged(theBank) || theIndex >= theBank->mNumPackets) return nullptr;
		return &gExtra[theIndex - SEEDBANK_MAX];
	}

	int First(const SeedBank* theBank)
	{
		return Paged(theBank) ? gPage * SEEDBANK_MAX : 0;
	}

	int VisibleCount(const SeedBank* theBank)
	{
		if (!theBank) return 0;
		int aCount = theBank->mNumPackets - First(theBank);
		return aCount < SEEDBANK_MAX ? aCount : SEEDBANK_MAX;
	}

	bool OnPage(const SeedBank* theBank, int theIndex)
	{
		return theBank && theIndex >= First(theBank) && theIndex < theBank->mNumPackets &&
			theIndex < First(theBank) + SEEDBANK_MAX;
	}

	// 只记录本页卡片实际创建的粒子系统。用带代数的 ID，避免槽位复用后误删其他特效。
	void TrackParticle(SeedPacket* thePacket, TodParticleSystem* theParticle)
	{
		if (!Paged(gBank) || thePacket->mBoard != gBoard || !OnPage(gBank, thePacket->mIndex) ||
			Packet(gBank, thePacket->mIndex) != thePacket) return;
		auto& pool = theParticle->mParticleHolder->mParticleSystems;
		auto id = pool.DataArrayGetID(theParticle);
		if (!id) return;
		std::erase_if(gPageParticles, [&](ParticleSystemID old) {
			auto p = pool.DataArrayTryToGet(old);
			return !p || p->mDead;
		});
		gPageParticles.push_back((ParticleSystemID)id);
	}

	// 读档后不重播卡槽的瞬时光效。只改存档副本，保留原版格式和正在播放的粒子。
	// 原版会在读档后还原发射器链，再由删除队列回收。存档块不保证按对象边界对齐。
	void ExpireSavedParticles(unsigned char* theBlock, unsigned int theCount)
	{
		using Item = DataArray<TodParticleSystem>::DataArrayItem;
		for (auto id : gPageParticles)
		{
			unsigned int index = id & DATA_ARRAY_INDEX_MASK;
			if (index >= theCount) continue;
			auto slot = theBlock + index * sizeof(Item);
			unsigned int savedID;
			memcpy(&savedID, slot + offsetof(Item, mID), sizeof(savedID));
			if (savedID == (unsigned int)id)
				slot[offsetof(Item, mItem) + offsetof(TodParticleSystem, mDead)] = 1;
		}
	}

	bool GetPage(const SeedBank* theBank, SeedBankPage& thePage)
	{
		thePage = {};
		if (!theBank || !Valid(theBank) || !theBank->mNumPackets) return false;
		thePage.mTotalSlots = theBank->mNumPackets;
		thePage.mFirstSlot = First(theBank);
		thePage.mSlotCount = VisibleCount(theBank);
		thePage.mPageCount = (theBank->mNumPackets - 1) / SEEDBANK_MAX + 1;
		thePage.mPage = thePage.mFirstSlot / SEEDBANK_MAX;
		return true;
	}

	bool SetPage(SeedBank* theBank, int thePage)
	{
		static bool notifying = false;
		SeedBankPage page;
		if (notifying || !GetPage(theBank, page) || thePage < 0 || thePage >= page.mPageCount) return false;
		if (thePage == page.mPage) return true;
		// 只在实际翻页时通知，避免多个 Mod 在回调里来回修改页码。
		struct NotifyScope
		{
			NotifyScope() { notifying = true; }
			~NotifyScope() { notifying = false; }
		} scope;
		auto board = gBoard;
		auto handled = [&](BoardEventStage stage) {
			return EventStages::Dispatch(board, { .mStage = stage, .mSeedBank = theBank,
				.mOldPage = page.mPage, .mNewPage = thePage });
		};
		if (handled(BoardEventStage::ChangeSeedBankPageBegin) || board != gBoard ||
			theBank != gBank || !Paged(theBank) || thePage > (theBank->mNumPackets - 1) / SEEDBANK_MAX)
			return false;
		for (auto id : gPageParticles)
			gBoard->mApp->RemoveParticle(id);
		gPageParticles.clear();
		gPage = thePage;
		if (handled(BoardEventStage::ChangeSeedBankPageAfterChange)) return true;

		ModEventManager::ForEach(ModEventManager::gBoardEvents, [=](IBoardEvent* e) {
			if (e->GetVTableVersion() >= 2 && board == gBoard && theBank == gBank)
				e->SeedBankPageChanged(board, theBank, page.mPage, thePage);
			});
		return true;
	}

	void ShowSlot(SeedBank* theBank, int theIndex)
	{
		if (Paged(theBank) && theIndex >= 0 && theIndex < theBank->mNumPackets)
			SetPage(theBank, theIndex / SEEDBANK_MAX);
	}

	void TurnPage(SeedBank* theBank, int theDirection)
	{
		if (!Paged(theBank) || !theDirection) return;
		int aPages = (theBank->mNumPackets - 1) / SEEDBANK_MAX + 1;
		SetPage(theBank, (gPage + (theDirection > 0 ? 1 : aPages - 1)) % aPages);
	}

	// 同一局中 GetNumSeedsInBank 会被布局和选卡界面反复查询，不能重新分配已交给 Mod 的卡片。
	bool Prepare(Board* theBoard, int theCount)
	{
		if (!theBoard || !ValidCount(theCount)) return false;
		auto aBank = theBoard->mSeedBank;
		if (theCount <= SEEDBANK_MAX)
		{
			Clear(theBoard);
			return true;
		}
		if (!gHooksReady || !aBank) return false;
		if (gBank == aBank && gBoard == theBoard && (int)gExtra.size() == theCount - SEEDBANK_MAX) return true;
		Clear();
		try
		{
			gExtra.resize(theCount - SEEDBANK_MAX);
		}
		catch (const std::bad_alloc&)
		{
			return false;
		}
		gBoard = theBoard;
		gBank = aBank;
		for (int i = SEEDBANK_MAX; i < theCount; i++)
		{
			auto& aPacket = gExtra[i - SEEDBANK_MAX];
			aPacket.mIndex = i;
			aPacket.mApp = theBoard->mApp;
			aPacket.mBoard = theBoard;
			aPacket.mY = 8;
		}
		return true;
	}

	static void Layout(SeedBank* theBank)
	{
		for (int i = 0; i < SEEDBANK_MAX; i++)
			theBank->mSeedPackets[i].mX = gBoard->GetSeedPacketPositionX(i);
		for (int i = 0; i < (int)gExtra.size(); ++i)
			gExtra[i].mX = theBank->mSeedPackets[i % SEEDBANK_MAX].mX;
	}

	void Restore(Board* theBoard)
	{
		if (gBoard != theBoard || !Paged(gBank)) return;
		for (int i = 0; i < gBank->mNumPackets; ++i)
		{
			auto p = Packet(gBank, i);
			p->mIndex = i;
			p->mApp = theBoard->mApp;
			p->mBoard = theBoard;
			if (i >= SEEDBANK_MAX) p->mX = gBank->mSeedPackets[i % SEEDBANK_MAX].mX;
		}
	}

	// 扩展卡槽不保存 GameObject 的进程指针。各类 SeedType 与前十槽一起由 BoardTypeSave 按注册名换算。
	struct SavedPacket
	{
		int mRefreshCounter, mRefreshTime, mOffsetX;
		SeedType mPacketType, mImitaterType;
		int mSlotMachineCountDown;
		SeedType mSlotMachiningNextSeed;
		float mSlotMachiningPosition;
		int mTimesUsed, mFlags;
	};
	static_assert(sizeof(SavedPacket) == 40);

	bool Sync(SaveGameContext* theSave, Board* theBoard)
	{
		if (theSave->mFailed) return false;
		auto aBank = theBoard->mSeedBank;
		// SyncBytes 会在每条记录之前写入 4 字节长度。Buffer 用有符号 int 记录位数。
		constexpr int aPacketBits = 8 * (sizeof(SavedPacket) + sizeof(int));
		auto& aBuffer = theSave->mBuffer;
		if (theSave->mReading) Clear();
		else
		{
			if (!Valid(aBank)) return false;
			if (Paged(aBank) && (aBuffer.mWriteBitPos < 0 ||
				(int)gExtra.size() > (INT_MAX - aBuffer.mWriteBitPos - 3 * 32) / aPacketBits)) return false;
		}
		if (!SyncOptionalHeader(theSave, 0x31504253, Paged(aBank))) return !theSave->mFailed; // SBP1

		int aCount = theSave->mReading ? 0 : aBank->mNumPackets;
		int aPage = gPage;
		theSave->SyncInt(aCount);
		theSave->SyncInt(aPage);
		if (theSave->mFailed || !ValidCount(aCount) || aCount <= SEEDBANK_MAX ||
			aPage < 0 || aPage > (aCount - 1) / SEEDBANK_MAX) return false;
		if (theSave->mReading)
		{
			if (aBuffer.mReadBitPos < 0 || aBuffer.mDataBitSize < aBuffer.mReadBitPos ||
				aCount - SEEDBANK_MAX > (aBuffer.mDataBitSize - aBuffer.mReadBitPos) / aPacketBits ||
				!Prepare(theBoard, aCount)) return false;
			gPage = aPage;
		}
		for (auto& p : gExtra)
		{
			SavedPacket s = { p.mRefreshCounter, p.mRefreshTime, p.mOffsetX, p.mPacketType, p.mImitaterType,
				p.mSlotMachineCountDown, p.mSlotMachiningNextSeed, p.mSlotMachiningPosition, p.mTimesUsed,
				(int)p.mActive | (p.mRefreshing << 1) | (p.mVisible << 2) };
			theSave->SyncBytes(&s, sizeof(s));
			if (theSave->mFailed || (s.mFlags & ~7) || s.mPacketType < SEED_NONE ||
				s.mImitaterType < SEED_NONE || s.mSlotMachiningNextSeed < SEED_NONE)
			{
				if (theSave->mReading) Clear();
				return false;
			}
			if (!theSave->mReading) continue;
			p.mRefreshCounter = s.mRefreshCounter;
			p.mRefreshTime = s.mRefreshTime;
			p.mOffsetX = s.mOffsetX;
			p.mPacketType = s.mPacketType;
			p.mImitaterType = s.mImitaterType;
			p.mSlotMachineCountDown = s.mSlotMachineCountDown;
			p.mSlotMachiningNextSeed = s.mSlotMachiningNextSeed;
			p.mSlotMachiningPosition = s.mSlotMachiningPosition;
			p.mTimesUsed = s.mTimesUsed;
			p.mActive = (s.mFlags & 1) != 0;
			p.mRefreshing = (s.mFlags & 2) != 0;
			p.mVisible = (s.mFlags & 4) != 0;
		}
		return true;
	}

	// 传送带仍是一条队列，卡片越过页边界时从下一页补入，位移只计算本页的距离。
	static int ConveyorCount(SeedBank* theBank)
	{
		int i = 0;
		while (i < theBank->mNumPackets && Packet(theBank, i)->mPacketType != SEED_NONE) ++i;
		return i;
	}

	static void SetConveyorPacket(SeedPacket* thePacket, SeedType theType, int theOffset)
	{
		thePacket->mPacketType = theType;
		thePacket->mImitaterType = SEED_NONE;
		thePacket->mOffsetX = theOffset;
		thePacket->mRefreshCounter = 0;
		thePacket->mRefreshTime = 0;
		thePacket->mRefreshing = false;
		thePacket->mActive = true;
	}

	static void AddSeed(SeedBank* theBank, SeedType theType)
	{
		int i = ConveyorCount(theBank);
		if (i >= theBank->mNumPackets) return;
		int aColumn = i % SEEDBANK_MAX;
		int anOffset = 515 - aColumn * 51;
		if (aColumn && anOffset < Packet(theBank, i - 1)->mOffsetX)
			anOffset = Packet(theBank, i - 1)->mOffsetX + 40;
		SetConveyorPacket(Packet(theBank, i), theType, anOffset);
	}

	static void RemoveSeed(SeedBank* theBank, int theIndex)
	{
		for (int i = theIndex; i >= 0 && i < theBank->mNumPackets; ++i)
		{
			auto aPacket = Packet(theBank, i);
			if (aPacket->mPacketType == SEED_NONE) break;
			auto aNext = Packet(theBank, i + 1);
			if (!aNext || aNext->mPacketType == SEED_NONE)
			{
				SetConveyorPacket(aPacket, SEED_NONE, 0);
				break;
			}
			int anOffset = (i + 1) % SEEDBANK_MAX ? aNext->mOffsetX : 0;
			SetConveyorPacket(aPacket, aNext->mPacketType, anOffset + 51);
			aPacket->mImitaterType = aNext->mImitaterType;
		}
	}

	bool InitHooks()
	{
		using namespace HookAsm;
		bool aSuccess = true;
		auto Install = [&](LPVOID theAddress, HookCallBack theCallback) {
			if (aSuccess && HookBegin(theAddress, theCallback) != ErrorOk) aSuccess = false;
		};

		// 槽号保持全局下标，只有横坐标按页换算。UpdateWidth 的宽度、铲子位置仍由原版决定。
		Install((LPVOID)0x41C210, [](Register& reg) {
			if (reg.edi < SEEDBANK_MAX || (Board*)reg.eax != gBoard || !Paged(gBank)) return;
			reg.eax = gBank->mSeedPackets[reg.edi % SEEDBANK_MAX].mX;
			reg.eip = Asm_Ret();
		});
		Install((LPVOID)0x489D28, [](Register& reg) {
			auto aBank = (SeedBank*)reg.esi;
			if (!Paged(aBank)) return;
			Layout(aBank);
			reg.eip = 0x489D46;
		});

		// 跳过 InitLevel 中按连续 SeedType 填卡的循环。固定卡组由小游戏的 SetLevelData 填入。
		Install((LPVOID)0x40B8B3, [](Register& reg) {
			if ((Board*)reg.ebp == gBoard && Paged(gBank)) reg.eip = 0x40B8E5;
		});

		// 每一页内部连续，保留 1051 的绘制、命中、遮罩及特殊卡片事件，只设循环首地址和剩余次数。
		Install((LPVOID)0x489781, [](Register& reg) {
			auto aBank = (SeedBank*)reg.edi;
			if (!Paged(aBank)) return;
			reg.esi = (int)&Packet(aBank, First(aBank))->mX;
			reg.ebx = aBank->mNumPackets - VisibleCount(aBank);
			reg.eip = 0x489790;
		});
		Install((LPVOID)0x4899AF, [](Register& reg) {
			auto aBank = (SeedBank*)reg.ebp;
			if (!Paged(aBank)) return;
			*(SeedPacket**)(reg.esp + 0x18) = Packet(aBank, First(aBank));
			*(int*)(reg.esp + 0x10) = aBank->mNumPackets - VisibleCount(aBank);
			reg.eip = 0x4899C0;
		});

		// 未显示的卡照常更新、结算，冷却完成时不在当前页的同一列生成闪光。
		Install((LPVOID)0x4131DF, [](Register& reg) {
			if ((Board*)reg.ebx != gBoard || !Paged(gBank)) return;
			for (int i = 0; i < gBank->mNumPackets; ++i)
				Packet(gBank, i)->Update();
			reg.eip = 0x41320A;
		});
		Install((LPVOID)0x4871C1, [](Register& reg) {
			auto aPacket = (SeedPacket*)reg.edi;
			if (aPacket->mBoard == gBoard && Paged(gBank) && !OnPage(gBank, aPacket->mIndex))
				reg.eip = 0x487201;
		});
		Install((LPVOID)0x432635, [](Register& reg) {
			if ((Board*)reg.edi != gBoard || !Paged(gBank)) return;
			auto aPacket = Packet(gBank, *(int*)(reg.esp + 0x18));
			if (!aPacket || aPacket->mPacketType == SEED_NONE)
			{
				reg.eip = 0x432679;
				return;
			}
			reg.esi = (int)aPacket;
			reg.edx = aPacket->mImitaterType;
			reg.eax = aPacket->mPacketType;
			reg.eip = 0x432647;
		});
		Install((LPVOID)0x489D50, [](Register& reg) {
			auto aBank = *(SeedBank**)(reg.esp + 4);
			if (!Paged(aBank)) return;
			for (int i = 0; i < aBank->mNumPackets; ++i)
			{
				auto p = Packet(aBank, i);
				if (p->mPacketType == SEED_NONE || !p->mRefreshing) continue;
				p->mRefreshCounter = 0;
				p->mRefreshing = false;
				p->mActive = true;
				p->FlashIfReady();
			}
			reg.eip = Asm_Ret(4);
		});

		// 鼠标拿起的卡片可能在另一页。取消、种植和我是僵尸都用拿起时记录的真实槽号。
		Install((LPVOID)0x40CDDE, [](Register& reg) {
			if ((Board*)reg.edi != gBoard || !Paged(gBank)) return;
			if (auto p = Packet(gBank, reg.eax)) p->mActive = true;
			reg.eip = 0x40CDEF;
		});
		Install((LPVOID)0x410AC4, [](Register& reg) {
			if ((Board*)reg.ebp != gBoard || !Paged(gBank)) return;
			reg.eax = (int)Packet(gBank, reg.eax);
			reg.eip = reg.eax ? 0x410AD4 : 0x410AD9;
		});
		Install((LPVOID)0x42A436, [](Register& reg) {
			if ((Board*)reg.eax != gBoard || !Paged(gBank)) return;
			reg.eax = (int)Packet(gBank, reg.ecx);
			reg.eip = reg.eax ? 0x42A446 : 0x42A44B;
		});

		Install((LPVOID)0x489A50, [](Register& reg) {
			auto aBank = (SeedBank*)reg.eax;
			if (!Paged(aBank)) return;
			AddSeed(aBank, *(SeedType*)(reg.esp + 4));
			reg.eip = Asm_Ret(4);
		});
		Install((LPVOID)0x489AC0, [](Register& reg) {
			auto aBank = (SeedBank*)reg.esi;
			if (!Paged(aBank)) return;
			RemoveSeed(aBank, reg.edx);
			reg.eip = Asm_Ret();
		});
		Install((LPVOID)0x489B20, [](Register& reg) {
			auto aBank = (SeedBank*)reg.ecx;
			if (!Paged(aBank)) return;
			reg.eax = ConveyorCount(aBank);
			reg.eip = Asm_Ret();
		});
		Install((LPVOID)0x489C8C, [](Register& reg) {
			auto aBank = (SeedBank*)reg.esi;
			if (!Paged(aBank)) return;
			for (int i = 0; i < aBank->mNumPackets; ++i)
			{
				auto& x = Packet(aBank, i)->mOffsetX;
				if (x > 0) --x;
			}
			reg.eip = 0x489CB8;
		});
		gHooksReady = aSuccess;
		return aSuccess;
	}
}
