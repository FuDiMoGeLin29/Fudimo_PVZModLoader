#pragma once
#include "../PVZ/PVZ.h"

// ---------------------------------------------------------------------------
// Wrappers for game functions whose calling convention is *not* plain cdecl.
//
// PVZ was built with a couple of hand written / compiler specific conventions.
// Calling those functions through a normal typedef silently corrupts arguments
// (a wrong argument lands in a register and the stack arguments shift by one),
// which shows up as "the function draws garbage" instead of a crash. Every
// wrapper below was verified against the game disassembly and the function
// table in the Docs folder.
//
// NOTE: this file is compiled as GBK without BOM, keep it ASCII-only.
// ---------------------------------------------------------------------------
namespace GameCalls
{
	// void DrawSeedPacket(int theGrayness /*ECX*/, Graphics* g, float x, float y,
	//     SeedType theSeedType, SeedType theImitaterType, float thePercentDark,
	//     bool theDrawCost, bool theUseCurrentCost)
	//
	// 0x4876F0. The game passes theGrayness in ECX and keeps the other eight
	// arguments on the stack (see e.g. AlmanacDialog::DrawPlants at 0x402253,
	// which does `mov ecx, 0FFh` right before the call).
	//
	// IMPORTANT: the function ends with a plain `ret` (0x48821B), i.e. the
	// CALLER must remove the eight stack arguments. Do not model it with
	// __fastcall: MSVC would assume the callee pops them and the stack drifts
	// by 32 bytes per call (the almanac mod page crashed in Graphics::PopState
	// after a couple of dozen cards because of exactly that).
	inline void DrawSeedPacket(Sexy::Graphics* g, float x, float y, SeedType theSeedType,
		SeedType theImitaterType, float thePercentDark, int theGrayness,
		bool theDrawCost, bool theUseCurrentCost)
	{
		int aDrawCost = theDrawCost ? 1 : 0;
		int aUseCurrentCost = theUseCurrentCost ? 1 : 0;
		uintptr_t aFunc = 0x4876F0;
		_asm
		{
			push aUseCurrentCost
			push aDrawCost
			push thePercentDark
			push theImitaterType
			push theSeedType
			push y
			push x
			push g
			mov ecx, theGrayness
			call aFunc
			add esp, 20h
		}
	}

	// bool LawnApp::HasBeatenChallenge(GameMode theGameMode /*EAX*/, LawnApp* this /*ECX*/) [0x454120]
	inline bool HasBeatenChallenge(LawnApp* theApp, GameMode theGameMode)
	{
		unsigned char aResult = 0;
		uintptr_t aFunc = 0x454120;
		_asm
		{
			mov eax, theGameMode
			mov ecx, theApp
			call aFunc
			mov aResult, al
		}
		return aResult != 0;
	}

	// 1051 LawnApp::ShowGameSelector and LawnApp::ShowChallengeScreen.
	inline void ShowGameSelector(LawnApp* theApp)
	{
		using Show = void (__thiscall*)(LawnApp*);
		reinterpret_cast<Show>(0x44F8E0)(theApp);
	}

	inline void ShowChallengeScreen(LawnApp* theApp, int thePage)
	{
		uintptr_t aFunc = 0x44FC30;
		_asm
		{
			mov esi, theApp
			push thePage
			call aFunc
		}
	}

	// void LawnApp::KillChallengeScreen(LawnApp* this /*ESI*/) [0x44FD00]
	inline void KillChallengeScreen(LawnApp* theApp)
	{
		uintptr_t aFunc = 0x44FD00;
		_asm
		{
			push esi
			mov esi, theApp
			call aFunc
			pop esi
		}
	}

	// void LawnApp::PreNewGame(GameMode theGameMode, bool theLookForSavedGame, LawnApp* this /*ESI*/) [0x44F560]
	inline void PreNewGame(LawnApp* theApp, GameMode theGameMode, bool theLookForSavedGame)
	{
		uintptr_t aFunc = 0x44F560;
		int aLookForSavedGame = theLookForSavedGame ? 1 : 0;
		_asm
		{
			push esi
			push aLookForSavedGame
			push theGameMode
			mov esi, theApp
			call aFunc
			pop esi
		}
	}

	// void LawnApp::KillBoard(LawnApp* this /*EDI*/) [0x44F380]
	inline void KillBoard(LawnApp* theApp)
	{
		uintptr_t aFunc = 0x44F380;
		_asm
		{
			push edi
			mov edi, theApp
			call aFunc
			pop edi
		}
	}

	// void ChallengeScreen::UpdateButtons(ChallengeScreen* this) [0x42E710]
	// `this` is a stack argument (the function starts with push ebp/mov ebp,esp
	// and reads [ebp+8]); the callee pops the 4 bytes (ret 4).
	inline void UpdateChallengeScreenButtons(ChallengeScreen* theScreen)
	{
		uintptr_t aFunc = 0x42E710;
		_asm
		{
			push theScreen
			call aFunc
		}
	}
}
