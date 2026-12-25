#include "PlayerInfo.h"
#include <stdint.h>

static_assert(sizeof(PottedPlant) == 0x58 && sizeof(PlayerInfo) == 0x4818);

PlayerInfo::PlayerInfo()
{
	Reset();
}

PlayerInfo& PlayerInfo::operator=(const PlayerInfo& theOther)
{
	if (this == &theOther)
		return *this;

	uintptr_t func = 0x46AA30;
	_asm
	{
		mov eax, theOther;
		mov ebx, this;
		call func;
	}
	return *this;
}

void PlayerInfo::AddCoins(int theAmount)
{
	const long long aTotal = (long long)mCoins + theAmount;
	mCoins = aTotal < 0 ? 0 : aTotal > 99999 ? 99999 : (int)aTotal;
}

int PlayerInfo::GetLevel() const
{
	return mLevel;
}

void PlayerInfo::SetLevel(int theLevel)
{
	mLevel = theLevel;
}

void PlayerInfo::ResetChallengeRecord(GameMode theGameMode)
{
	// Custom game modes have their own records outside this fixed array.
	if (theGameMode >= GAMEMODE_SURVIVAL_NORMAL_STAGE_1 && theGameMode < NUM_GAME_MODES)
		mChallengeRecords[theGameMode - GAMEMODE_SURVIVAL_NORMAL_STAGE_1] = 0;
}
