#pragma once
#include "../PVZ/PVZ.h"

// Use the SDK's out-of-line game bindings. MSVC cannot see the registers
// clobbered by an assembly CALL when inlining a wrapper across translation units.
// The offline tests replace this namespace to exercise the same control flow.
namespace GameCalls
{
	// LawnBindings.asm passes grayness in ECX and restores the eight stack
	// arguments. The original 0x4876F0 does not pop them.
	using ::DrawSeedPacket;

	inline bool HasBeatenChallenge(LawnApp* theApp, GameMode theGameMode)
	{
		return theApp->HasBeatenChallenge(theGameMode);
	}

	inline void ShowGameSelector(LawnApp* theApp)
	{
		theApp->ShowGameSelector();
	}

	inline void ShowChallengeScreen(LawnApp* theApp, int thePage)
	{
		theApp->ShowChallengeScreen((ChallengePage)thePage);
	}

	inline void KillChallengeScreen(LawnApp* theApp)
	{
		theApp->KillChallengeScreen();
	}

	inline void PreNewGame(LawnApp* theApp, GameMode theGameMode, bool theLookForSavedGame)
	{
		theApp->PreNewGame(theGameMode, theLookForSavedGame);
	}

	inline void KillBoard(LawnApp* theApp)
	{
		theApp->KillBoard();
	}

	inline void UpdateChallengeScreenButtons(ChallengeScreen* theScreen)
	{
		theScreen->UpdateButtons();
	}
}
