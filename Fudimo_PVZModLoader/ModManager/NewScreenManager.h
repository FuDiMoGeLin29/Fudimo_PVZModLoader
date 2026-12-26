#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/Internal/UIScreenContext.h"
#include "../ModInterface/INewAlmanacPage.h"
#include "../ModInterface/INewAwardScreen.h"
#include "../ModInterface/INewDialog.h"
#include "../ModInterface/INewGameScene.h"

namespace NewScreenManager
{
	AlmanacPage Register(INewAlmanacPage* thePage, ModInformation* theMod);
	AwardType Register(INewAwardScreen* theScreen, ModInformation* theMod);
	Dialogs Register(INewDialog* theDialog, ModInformation* theMod);
	GameScenes Register(INewGameScene* theScene, ModInformation* theMod);
	bool IsGameScene(const Sexy::Widget* theWidget);
	bool NeedsUIHooks();
	void Added(const UIScreenContext& theContext);
	void Removing(const UIScreenContext& theContext);
	void Leave(AlmanacDialog* theDialog);
	void Update(AlmanacDialog* theDialog);
	bool MouseUp(AlmanacDialog* theDialog, int theX, int theY, int theClickCount);
	bool Init();
}
