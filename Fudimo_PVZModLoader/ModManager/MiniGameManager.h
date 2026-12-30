#pragma once
#include "../PVZ/Lawn/SeedPacket.h"

namespace Sexy { class Graphics; }
class Board;
class INewMiniGame;
class Coin;
class MiniGameMap;
enum PlantingReason;
class LawnApp;
class PlayerInfo;
class SaveGameContext;

class MiniGameManager
{
public:
	static bool NeedsBoardHooks();
	static INewMiniGame* GetStageListener(Board* theBoard);
	static void SwapAlmanacMap();
	static void BindAlmanacMap(Board* board, const MiniGameMap& layout);
	static void UpdateAlmanacMap(Board* board);
	static void ClearAlmanacMap();
	static PlantingReason GetPlantingReason(Board* theBoard, int theGridX, int theGridY, SeedType theType);
	static bool InitHooks();
	static void SyncGame(SaveGameContext* theSave, Board* theBoard);
	static void StartGame(LawnApp* theApp, int theIndex);
	static int GetCurrentMiniGame(Board* theBoard);
	static bool DrawMapBackdrop(Board* theBoard, Sexy::Graphics* g);
	static bool DrawHouseDoor(Board* theBoard, Sexy::Graphics* g, bool theTop);
	static MiniGameMap* GetBoardMap(Board* theBoard);
	static void PlaceLevelAward(Coin* theCoin);
	static const MiniGameMap* GetCurrentMap(int theBackground);
	static int* GameRecord(PlayerInfo* thePlayer, int theIndex, const int* theValue);
	static bool HasBeaten(LawnApp* theApp, int theIndex);
};
