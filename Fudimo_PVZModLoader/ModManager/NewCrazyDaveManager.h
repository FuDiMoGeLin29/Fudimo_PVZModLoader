#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewCrazyDaveDialog.h"

class SaveGameContext;
class HitResult;

namespace NewCrazyDaveManager
{
	CrazyDaveDialogType Register(INewCrazyDaveDialog* theDialog, ModInformation* theMod);
	bool Enabled();
	bool HasBubble();
	void Begin(Board* theBoard);
	void End(Board* theBoard);
	bool Sync(SaveGameContext* theSave, Board* theBoard);
	void Restore(Board* theBoard);

	bool Update(Board* theBoard);
	void Draw(Board* theBoard, Sexy::Graphics* g);
	bool MouseDown(Board* theBoard, int theClickCount);
	bool KeyDown(Board* theBoard, int theKey);
	bool BlockHit(Board* theBoard, HitResult* theHit, int theClickCount);
	bool BlockPlant(Board* theBoard, int theX, int theY, SeedType theType);
	void Planted(Board* theBoard, Plant* thePlant);
	void Shoveled(Board* theBoard, Plant* thePlant);
	void AddSun(Board* theBoard, int theAmount);
}
