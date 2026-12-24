#pragma once
#include "../SexyAppFramework/CheckboxListener.h"
#include "../SexyAppFramework/Dialog.h"
#include "../PVZForward.h"
#include "../SexyAppFramework/SliderListener.h"

class NewOptionsDialog : public Sexy::Dialog, public Sexy::SliderListener, public Sexy::CheckboxListener
{
public:
	LawnApp* mApp;	// +0x158
	Sexy::Slider* mMusicVolumeSlider;	// +0x15C
	Sexy::Slider* mSfxVolumeSlider;	// +0x160
	Sexy::Checkbox* mFullscreenCheckbox;	// +0x164
	Sexy::Checkbox* mHardwareAccelerationCheckbox;	// +0x168
	LawnStoneButton* mAlmanacButton;	// +0x16C
	LawnStoneButton* mBackToMainButton;	// +0x170
	LawnStoneButton* mRestartButton;	// +0x174
	NewLawnButton* mBackToGameButton;	// +0x178
	bool mFromGameSelector;	// +0x17C

	NewOptionsDialog(LawnApp* theApp, bool theFromGameSelector);  // 0x45C050
	virtual ~NewOptionsDialog();  // 0x45C780
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x45C890
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x45C930
	virtual void Draw(Sexy::Graphics* g) override;  // 0x45CB50
	virtual void Resize(int theX, int theY, int theWidth, int theHeight) override;  // 0x45C9D0
	virtual void KeyDown(Sexy::KeyCode theKey) override;  // 0x45D290
	virtual int GetPreferredHeight(int theWidth) override;  // 0x45C880
	virtual void ButtonPress(int theId) override;  // 0x45D2F0
	virtual void ButtonDepress(int theId) override;  // 0x45D310
	virtual void SliderVal(int id, double theVal) override;  // 0x45CF50
	virtual void CheckboxChecked(int theId, bool checked) override;  // 0x45CFF0
};
