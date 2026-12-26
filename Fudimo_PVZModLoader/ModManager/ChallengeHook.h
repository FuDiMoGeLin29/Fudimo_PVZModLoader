#pragma once

class ChallengeScreen;
namespace Sexy { class ButtonWidget; }

class ChallengeHook
{
public:
	static void InitHooks();
	static Sexy::ButtonWidget** GetPageButton(ChallengeScreen* theScreen, int thePage);
	static int GetModButtonIndex(ChallengeScreen* theScreen, int theEntry);
};
