#include "ChallengeScreen.h"

// 1051 的 SetUnlockChallengeIndex 使用的表指针。Mod 在扩容之前加载，必须引用当前表。
ChallengeDefinition* const& gChallengeDefs = *(ChallengeDefinition**)0x42E3E4;

ChallengeDefinition& GetChallengeDefinition(int theChallengeMode)
{
	return gChallengeDefs[theChallengeMode];
}

ChallengeScreen::ChallengeScreen(LawnApp* theApp, ChallengePage thePage) :
	Sexy::Widget(NativeConstructor{})
{
	uintptr_t func = 0x42DAE0;
	_asm
	{
		push thePage
		push theApp
		push this
		call func
	}
}

void ChallengeScreen::SetUnlockChallengeIndex(ChallengePage thePage, bool theIsIZombie)
{
	uintptr_t func = 0x42E3C0;
	_asm
	{
		mov ebx, thePage
		movzx eax, theIsIZombie
		push eax
		push this
		call func
	}
}

bool ChallengeScreen::IsScaryPotterLevel(GameMode theGameMode)
{
	return theGameMode >= GAMEMODE_SCARY_POTTER_1 && theGameMode <= GAMEMODE_SCARY_POTTER_ENDLESS;
}

bool ChallengeScreen::IsIZombieLevel(GameMode theGameMode)
{
	return theGameMode >= GAMEMODE_PUZZLE_I_ZOMBIE_1 && theGameMode <= GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS;
}

int ChallengeScreen::MoreTrophiesNeeded(int theChallengeIndex)
{
	uintptr_t func = 0x42E440;
	int result;
	_asm
	{
		mov eax, theChallengeIndex
		mov ecx, this
		call func
		mov result, eax
	}
	return result;
}

bool ChallengeScreen::ShowPageButtons()
{
	uintptr_t func = 0x42E6E0;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void ChallengeScreen::UpdateButtons()
{
	uintptr_t func = 0x42E710;
	_asm
	{
		push this
		call func
	}
}

int ChallengeScreen::AccomplishmentsNeeded(int theChallengeIndex)
{
	uintptr_t func = 0x42E8A0;
	int result;
	_asm
	{
		mov esi, theChallengeIndex
		push this
		call func
		mov result, eax
	}
	return result;
}

void ChallengeScreen::DrawButton(Sexy::Graphics* g, int theChallengeIndex)
{
	uintptr_t func = 0x42E920;
	_asm
	{
		push theChallengeIndex
		push g
		push this
		call func
	}
}

void ChallengeScreen::UpdateToolTip()
{
	uintptr_t func = 0x42F7E0;
	_asm
	{
		push this
		call func
	}
}
