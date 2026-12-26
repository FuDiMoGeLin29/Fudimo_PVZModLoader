#pragma once
#include "../PVZForward.h"
#include "../SexyAppFramework/Widget.h"

enum AwardType
{
	AWARD_FORLEVEL,
	AWARD_CREDITS_ZOMBIENOTE,
	AWARD_HELP_ZOMBIENOTE,
	AWARD_ACHIEVEMENTONLY,
	AWARD_PRECREDITS_ZOMBIENOTE,
};

class AwardScreen : public Sexy::Widget
{
public:
	GameButton* mStartButton;	// +0x88
	GameButton* mMenuButton;	// +0x8C
	LawnApp* mApp;	// +0x90
	int mFadeInCounter;	// +0x94
	AwardType mAwardType;	// +0x98

	AwardScreen(LawnApp* theApp, AwardType theAwardType);  // 0x405780
	virtual ~AwardScreen();  // 0x406440
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x407740
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x407750
	virtual void Update() override;  // 0x4076A0
	virtual void Draw(Sexy::Graphics* g) override;  // 0x4068D0
	virtual void Resize(int theX, int theY, int theWidth, int theHeight) override;  // 0x4064C0
	virtual void KeyChar(char theChar) override;  // 0x407760
	virtual void MouseDown(int x, int y, int theClickCount) override;  // 0x4079F0
	virtual void MouseUp(int x, int y, int theClickCount) override;  // 0x407A70
	[[deprecated("Use DrawBottomFix")]]
	static void DrawBottom(Sexy::Graphics* g, const std_string_PVZ& theTitle, const std_string_PVZ& theAward, const std_string_PVZ& theMessage);  // 0x4064D0
	static void DrawBottomFix(Sexy::Graphics* g, const std_string_PVZ& theTitle, const std_string_PVZ& theAward, const std_string_PVZ& theMessage);
	void DrawAwardSeed(Sexy::Graphics* g);  // 0x4066A0
	void StartButtonPressed();  // 0x407780
};
