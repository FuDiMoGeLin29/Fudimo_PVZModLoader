#pragma once

namespace Sexy { class Graphics; }
class Board;
class MiniGameMap;
class LawnApp;
class SaveGameContext;

class MiniGameManager
{
public:
	static bool InitHooks();
	static void SyncGame(SaveGameContext* theSave, Board* theBoard);
	static void StartGame(LawnApp* theApp, int theIndex);
	static int GetCurrentMiniGame(Board* theBoard);
	static bool DrawMapBackdrop(Board* theBoard, Sexy::Graphics* g);
	static bool DrawHouseDoor(Board* theBoard, Sexy::Graphics* g, bool theTop);
	static MiniGameMap* GetBoardMap(Board* theBoard);
	static const MiniGameMap* GetCurrentMap(int theBackground);
	static bool HasBeaten(LawnApp* theApp, int theIndex);
};
