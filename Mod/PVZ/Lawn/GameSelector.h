#pragma once
#include "../PVZForward.h"
#include "../SexyAppFramework/Widget.h"
#include "../SexyAppFramework/ButtonListener.h"
#include "GameButton.h"
#include "../TodLib/Reanimator.h"
#include "../TodLib/TodParticle.h"

class LawnApp;
class ToolTipWidget;

enum SelectorAnimState
{
	SELECTOR_OPEN,
	SELECTOR_NEW_USER,
	SELECTOR_SHOW_SIGN,
	SELECTOR_IDLE
};

class GameSelector : public Sexy::Widget, public Sexy::ButtonListener
{
public:
	LawnApp*				mApp;						//+0x8C
	NewLawnButton*			mAdventureButton;			//+0x90
	NewLawnButton*			mMinigameButton;			//+0x94
	NewLawnButton*			mPuzzleButton;				//+0x98
	NewLawnButton*			mOptionsButton;				//+0x9C
	NewLawnButton*			mQuitButton;				//+0xA0
	NewLawnButton*			mHelpButton;				//+0xA4
	NewLawnButton*			mStoreButton;				//+0xA8
	NewLawnButton*			mAlmanacButton;				//+0xAC
	NewLawnButton*			mZenGardenButton;			//+0xB0
	NewLawnButton*			mSurvivalButton;			//+0xB4
	NewLawnButton*			mChangeUserButton;			//+0xB8
	Sexy::Widget*			mOverlayWidget;				//+0xBC
	bool					mStartingGame;				//+0xC0
	int						mStartingGameCounter;		//+0xC4
	bool					mMinigamesLocked;			//+0xC8
	bool					mPuzzleLocked;				//+0xC9
	bool					mSurvivalLocked;			//+0xCA
	bool					mShowStartButton;			//+0xCB
	ParticleSystemID		mTrophyParticleID;			//+0xCC
	ReanimationID			mSelectorReanimID;			//+0xD0
	ReanimationID			mCloudReanimID[6];			//+0xD4
	int						mCloudCounter[6];			//+0xEC
	ReanimationID			mFlowerReanimID[3];			//+0x104
	ReanimationID			mLeafReanimID;				//+0x110
	ReanimationID			mHandReanimID;				//+0x114
	int						mLeafCounter;				//+0x118
	SelectorAnimState		mSelectorState;				//+0x11C
	int						mLevel;						//+0x120
	bool					mLoading;					//+0x124
	ToolTipWidget*			mToolTip;					//+0x128
	bool					mHasTrophy;					//+0x12C
	bool					mUnlockSelectorCheat;		//+0x12D

public:
	GameSelector(LawnApp* theApp);  // 0x448CB0
	virtual ~GameSelector();  // 0x449D20
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x44BBC0
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x44BCA0
	virtual void Update() override;  // 0x44B2A0
	virtual void Draw(Sexy::Graphics* g) override;  // 0x44A650
	virtual void OrderInManagerChanged() override;  // 0x44BD80
	virtual void DrawOverlay(Sexy::Graphics* g) override;  // 0x44AB50
	virtual void KeyChar(char theChar) override;  // 0x44C200
	virtual void KeyDown(Sexy::KeyCode theKey) override;  // 0x44BE60
	virtual void MouseDown(int x, int y, int theClickCount) override;  // 0x44C360
	virtual void ButtonPress(int theId, int theClickCount) override;  // 0x44C540
	virtual void ButtonDepress(int theId) override;  // 0x44C8C0
	virtual void ButtonMouseEnter(int theId) override;  // 0x44C4C0
	void SyncButtons();  // 0x449E60
	void AddTrophySparkle();  // 0x44A2E0
	void SyncProfile(bool theShowLoading);  // 0x44A320
	void UpdateTooltip();  // 0x44B0D0
	void TrackButton(Sexy::DialogButton* theButton, const char* theTrackName, float theOffsetX, float theOffsetY);  // 0x44BB20
	void ClickedAdventure();  // 0x44C590
	bool ShouldDoZenTuturialBeforeAdventure();  // 0x44C890
	void AddPreviewProfiles();  // 0x44CB00
};

class GameSelectorOverlay : public Sexy::Widget
{
public:
	GameSelector*			mParent;					//+0x88

public:
	virtual void Draw(Sexy::Graphics* g) override;  // 0x448C80
};
