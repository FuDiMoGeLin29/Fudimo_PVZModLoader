#pragma once

class Board;
class LawnApp;
class SaveGameContext;

class MiniGameManager
{
public:
	static bool InitHooks();
	static bool HandleLoadError(LawnApp* theApp);
	static void SyncGame(SaveGameContext* theSave, Board* theBoard);
	static void StartGame(LawnApp* theApp, int theIndex);
	static int GetCurrentMiniGame(Board* theBoard);
	static bool HasBeaten(LawnApp* theApp, int theIndex);
};
