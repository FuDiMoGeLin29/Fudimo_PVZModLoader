#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewPoolEffect.h"
#include "../ModInterface/INewCutScene.h"

class SaveGameContext;

namespace NewSceneManager
{
	PoolEffectType Register(INewPoolEffect* thePool, ModInformation* theMod);
	CutSceneType Register(INewCutScene* theScene, ModInformation* theMod);
	bool Init();
	bool Enabled();
	void Begin(Board* theBoard);
	void Restore(Board* theBoard);
	bool Sync(SaveGameContext* theSave, Board* theBoard);
	void DrawCutScene(Board* theBoard, Sexy::Graphics* g);
	bool DrawPool(Board* theBoard, Sexy::Graphics* g);
	bool UpdatePool(Board* theBoard);
}
