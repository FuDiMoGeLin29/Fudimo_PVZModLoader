#pragma once

class ChallengeScreen;

class ChallengeHook
{
public:
	static void InitHooks();
	static int GetModButtonIndex(ChallengeScreen* theScreen, int theEntry);
};
