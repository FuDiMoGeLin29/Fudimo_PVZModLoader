#pragma once

class GameButton;

class SeedChooserScreenHook
{
public:
	enum
	{
		SeedChooserScreen_NextPage = 200,
	};
	static GameButton* gNextPageButton;
	static int gNowSeedChooserScreenPage;
	static void InitHooks();
};