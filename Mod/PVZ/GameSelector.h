#pragma once
#include "Widget.h"
#include "ButtonListener.h"
#include "GameButton.h"
#include "Reanimator.h"
#include "TodParticle.h"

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
};

class GameSelectorOverlay : public Sexy::Widget
{
public:
	GameSelector*			mParent;					//+0x88
};
