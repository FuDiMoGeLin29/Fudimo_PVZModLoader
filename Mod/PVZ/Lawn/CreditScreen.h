#pragma once
#include "../SexyAppFramework/ButtonListener.h"
#include "../PVZForward.h"
#include "../SexyAppFramework/PerfTimer.h"
#include "../TodLib/Reanimator.h"
#include "../TodLib/TodParticle.h"
#include "../SexyAppFramework/Widget.h"

enum CreditBrainType
{
	BRAIN_FLY_ON,
	BRAIN_FAST_ON,
	BRAIN_NEXT_WORD,
	BRAIN_FAST_OFF,
	BRAIN_FLY_OFF,
	BRAIN_OFF,
};

enum CreditLayer
{
	CREDIT_LAYER_BACKGROUND,
	CREDIT_LAYER_ZOMBIE,
	CREDIT_LAYER_TOP,
};

enum CreditWordType
{
	WORD_AA,
	WORD_EE,
	WORD_AW,
	WORD_OH,
	WORD_OFF,
};

enum CreditsPhase
{
	CREDITS_MAIN1,
	CREDITS_MAIN2,
	CREDITS_MAIN3,
	CREDITS_END,
};

class CreditsOverlay : public Sexy::Widget
{
public:
	CreditScreen* mParent;	// +0x88

};

class CreditsTiming
{
public:
	float mFrame;	// +0x0
	CreditWordType mWordType;	// +0x4
	int mWordX;	// +0x8
	CreditBrainType mBrainType;	// +0xC

};

class CreditScreen : public Sexy::Widget, public Sexy::ButtonListener
{
public:
	GameButton* mCloseButton;	// +0x8C
	LawnApp* mApp;	// +0x90
	CreditsPhase mCreditsPhase;	// +0x94
	int mCreditsPhaseCounter;	// +0x98
	ReanimationID mCreditsReanimID;	// +0x9C
	ParticleSystemID mFogParticleID;	// +0xA0
	int mBlinkCountdown;	// +0xA4
	LawnStoneButton* mMainMenuButton;	// +0xA8
	NewLawnButton* mReplayButton;	// +0xAC
	Sexy::Widget* mOverlayWidget;	// +0xB0
	bool mDrawBrain;	// +0xB4
	float mBrainPosX;	// +0xB8
	float mBrainPosY;	// +0xBC
	int mUpdateCount;	// +0xC0
	int mDrawCount;	// +0xC4
	Sexy::PerfTimer mTimerSinceStart;	// +0xC8
	bool mDontSync;	// +0xE0
	bool mCreditsPaused;	// +0xE1
	unsigned char mReservedE2[0x6];
	double mOriginalMusicVolume;	// +0xE8
	bool mPreloaded;	// +0xF0
	unsigned char mReservedF1[0x7];

	CreditScreen(LawnApp* theApp);  // 0x433A70
	virtual ~CreditScreen();  // 0x433E40
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x433EE0
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x433F30
	virtual void Update() override;  // 0x436A30
	virtual void Draw(Sexy::Graphics* g) override;  // 0x435B60
	virtual void DrawOverlay(Sexy::Graphics* g) override;  // 0x4354E0
	virtual void KeyDown(Sexy::KeyCode theKey) override;  // 0x438530
	virtual void ButtonPress(int theId) override;  // 0x438560
	virtual void ButtonDepress(int theId) override;  // 0x4385A0
	void PreLoadCredits();  // 0x433F80
	void GetTiming(CreditsTiming** theBeforeTiming, CreditsTiming** theAfterTiming, float* theFraction);  // 0x434C70
	Reanimation* PlayReanim(int aIndex);  // 0x434D60
	void DrawFogEffect(Sexy::Graphics* g, float theTime);  // 0x4351E0
	static void DrawFinalCredits(Sexy::Graphics* g);  // 0x435550
	void UpdateBlink();  // 0x436940
	void UpdateMovie();  // 0x436BE0
	void TurnOffTongues(Reanimation* theReanim, int aParentTrack);  // 0x437F20
	void JumpToFrame(CreditsPhase thePhase, float theFrame);  // 0x438010
	void PauseCredits();  // 0x438430
};

class TodsHackyUnprotectedPerfTimer : public Sexy::PerfTimer
{
public:

	void SetStartTime(int theTimeMillisecondsAgo);  // 0x437FC0
};

void DrawDisco(Sexy::Graphics* g, float aCenterX, float aCenterY, float theTime);  // 0x434F20

void DrawReanimToPreload(Sexy::Graphics* g, ReanimationType theReanimType);  // 0x435A90
