#pragma once
#include "../SexyAppFramework/EditListener.h"
#include "LawnDialog.h"
#include "../PVZForward.h"

class CheatDialog : public LawnDialog, public Sexy::EditListener
{
public:
	LawnApp* mApp;	// +0x170
	Sexy::EditWidget* mLevelEditWidget;	// +0x174

	bool ApplyCheat();  // 0x42FBD0
};
