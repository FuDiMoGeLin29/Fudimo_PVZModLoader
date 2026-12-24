#pragma once
#include "LawnDialog.h"
#include "../PVZForward.h"

class ContinueDialog : public LawnDialog
{
public:
	Sexy::DialogButton* mContinueButton;	// +0x16C
	Sexy::DialogButton* mNewGameButton;	// +0x170

	ContinueDialog(LawnApp* theApp);  // 0x4330D0
	virtual ~ContinueDialog();  // 0x4333F0
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x433520
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x433590
	virtual void Resize(int theX, int theY, int theWidth, int theHeight) override;  // 0x433480
	virtual int GetPreferredHeight(int theWidth) override;  // 0x433470
	virtual void ButtonDepress(int theId) override;  // 0x4336C0
	void RestartLoopingSounds();  // 0x4335D0
};
