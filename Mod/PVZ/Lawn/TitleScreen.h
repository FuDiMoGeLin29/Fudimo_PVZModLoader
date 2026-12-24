#pragma once
#include "../SexyAppFramework/ButtonListener.h"
#include "../PVZForward.h"
#include "../SexyAppFramework/Widget.h"

enum TitleState
{
	TITLESTATE_WAITING_FOR_FIRST_DRAW,
	TITLESTATE_POPCAP_LOGO,
	TITLESTATE_PARTNER_LOGO,
	TITLESTATE_SCREEN,
};

class TitleScreen : public Sexy::Widget, public Sexy::ButtonListener
{
public:
	Sexy::HyperlinkWidget* mStartButton;	// +0x8C
	float mCurBarWidth;	// +0x90
	float mTotalBarWidth;	// +0x94
	float mBarVel;	// +0x98
	float mBarStartProgress;	// +0x9C
	bool mRegisterClicked;	// +0xA0
	bool mLoadingThreadComplete;	// +0xA1
	int mTitleAge;	// +0xA4
	Sexy::KeyCode mQuickLoadKey;	// +0xA8
	bool mNeedRegister;	// +0xAC
	bool mNeedShowRegisterBox;	// +0xAD
	bool mDrawnYet;	// +0xAE
	bool mNeedToInit;	// +0xAF
	float mPrevLoadingPercent;	// +0xB0
	TitleState mTitleState;	// +0xB4
	int mTitleStateCounter;	// +0xB8
	int mTitleStateDuration;	// +0xBC
	bool mDisplayPartnerLogo;	// +0xC0
	bool mLoaderScreenIsLoaded;	// +0xC1
	LawnApp* mApp;	// +0xC4

	TitleScreen(LawnApp* theApp);  // 0x48D4B0
	virtual ~TitleScreen();  // 0x48D6D0
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x48E5A0
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x48E5D0
	virtual void Update() override;  // 0x48DCB0
	virtual void Draw(Sexy::Graphics* g) override;  // 0x48D730
	virtual void KeyDown(Sexy::KeyCode theKey) override;  // 0x48E690
	virtual void MouseDown(int x, int y, int theClickCount) override;  // 0x48E650
	virtual void ButtonPress(int theId) override;  // 0x48E600
	virtual void ButtonDepress(int theId) override;  // 0x48E620
};
