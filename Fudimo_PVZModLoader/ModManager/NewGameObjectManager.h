#pragma once
#include "../ModInterface/INewGameObject.h"
#include "../ModInterface/IObjectSave.h"
#include "NewTypeTable.h"

class SaveGameContext;
namespace NewGameObjectManager
{
	constexpr int FIRST = OBJECT_TYPE_TREE_OF_WISDOM + 1;
	GameObjectType Register(INewGameObject* theObject, ModInformation* theMod, IObjectSave<ModGameObject>* theSave, int theVersion);
	bool Enabled();
	void Begin(Board* theBoard);
	// The preview has its own pool. Never touch queued save data while switching scenes.
	void SwapAlmanacPool();
	void ResetPool(Board* theBoard);
	void Update(Board* theBoard);
	void Draw(Board* theBoard, unsigned int theID, Sexy::Graphics* g);
	bool HitTest(Board* theBoard, int x, int y, HitResult* theHit);
	bool MouseDown(Board* theBoard, HitResult* theHit, int x, int y, int theClickCount);
	bool Sync(SaveGameContext* theSave, Board* theBoard);
	void Restore(Board* theBoard);
}
