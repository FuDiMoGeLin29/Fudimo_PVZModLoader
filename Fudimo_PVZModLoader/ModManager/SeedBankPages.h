#pragma once
#include "../PVZ/Lawn/SeedPacket.h"
#include "../ModInterface/Internal/SeedBankPage.h"
#include <climits>

namespace SeedBankPages
{
	// 10 是 1051 内嵌的卡片数和每页宽度。原版用有符号 int 计算卡片的字节偏移。
	constexpr bool ValidCount(int theCount)
	{
		return theCount >= 0 && theCount <= INT_MAX / (int)sizeof(SeedPacket);
	}

	bool Prepare(Board* theBoard, int theCount);
	void Clear(Board* theBoard = nullptr);
	bool Paged(const SeedBank* theBank);
	bool Valid(const SeedBank* theBank);
	SeedPacket* Packet(SeedBank* theBank, int theIndex);
	int First(const SeedBank* theBank);
	int VisibleCount(const SeedBank* theBank);
	bool OnPage(const SeedBank* theBank, int theIndex);
	void TrackParticle(SeedPacket* thePacket, TodParticleSystem* theParticle);
	void ExpireSavedParticles(unsigned char* theBlock, unsigned int theCount);
	bool GetPage(const SeedBank* theBank, SeedBankPage& thePage);
	bool SetPage(SeedBank* theBank, int thePage);
	void ShowSlot(SeedBank* theBank, int theIndex);
	void TurnPage(SeedBank* theBank, int theDirection);
	bool Sync(SaveGameContext* theSave, Board* theBoard);
	void Restore(Board* theBoard);
	bool InitHooks();
}
