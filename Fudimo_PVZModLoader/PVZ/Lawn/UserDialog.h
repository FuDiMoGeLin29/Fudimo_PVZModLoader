#pragma once
#include "../SexyAppFramework/EditListener.h"
#include "LawnDialog.h"
#include "../SexyAppFramework/ListListener.h"
#include "../PVZForward.h"

class UserDialog : public LawnDialog, public Sexy::ListListener, public Sexy::EditListener
{
public:
	Sexy::ListWidget* mUserList;	// +0x174
	Sexy::DialogButton* mRenameButton;	// +0x178
	Sexy::DialogButton* mDeleteButton;	// +0x17C
	int mNumUsers;	// +0x180

	UserDialog(LawnApp* theApp);  // 0x51C760
	virtual ~UserDialog();  // 0x51CBE0
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x51CD40
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x51CDC0
	virtual void Draw(Sexy::Graphics* g) override;  // 0x51CF50
	virtual void Resize(int theX, int theY, int theWidth, int theHeight) override;  // 0x51CC80
	virtual int GetPreferredHeight(int theWidth) override;  // 0x51CD20
	virtual void ButtonDepress(int theId) override;  // 0x51CFA0
	virtual void ListClicked(int theId, int theIdx, int theClickCount) override;  // 0x51CF60
	virtual void EditWidgetText(int theId, const std_string_PVZ& theString) override;  // 0x51D060
	virtual bool AllowChar(int theId, char theChar) override;  // 0x51D080
	std_string_PVZ GetSelName();  // 0x51CE10
	void FinishDeleteUser();  // 0x51CE70
};
