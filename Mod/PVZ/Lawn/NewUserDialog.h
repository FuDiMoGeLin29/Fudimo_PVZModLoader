#pragma once
#include "../SexyAppFramework/EditListener.h"
#include "LawnDialog.h"
#include "../PVZForward.h"

class NewUserDialog : public LawnDialog, public Sexy::EditListener
{
public:
	LawnApp* mApp;	// +0x170
	Sexy::EditWidget* mNameEditWidget;	// +0x174

	NewUserDialog(LawnApp* theApp, bool isRename);  // 0x45D610
	virtual ~NewUserDialog();  // 0x45D800
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x45D870
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x45D8E0
	virtual void Draw(Sexy::Graphics* g) override;  // 0x45D970
	virtual void Resize(int theX, int theY, int theWidth, int theHeight) override;  // 0x45D910
	virtual void EditWidgetText(int theId, const std_string_PVZ& theString) override;  // 0x45D9D0
	virtual bool AllowChar(int theId, char theChar) override;  // 0x45D9F0
	std_string_PVZ GetName();  // 0x45DA20
};
