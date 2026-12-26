#pragma once
#include "../PVZForward.h"
#include "../TodLib/Reanimator.h"

enum MessageStyle
{
	MESSAGE_STYLE_OFF,
	MESSAGE_STYLE_TUTORIAL_LEVEL1,
	MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
	MESSAGE_STYLE_TUTORIAL_LEVEL2,
	MESSAGE_STYLE_TUTORIAL_LATER,
	MESSAGE_STYLE_TUTORIAL_LATER_STAY,
	MESSAGE_STYLE_HINT_LONG,
	MESSAGE_STYLE_HINT_FAST,
	MESSAGE_STYLE_HINT_STAY,
	MESSAGE_STYLE_HINT_TALL_FAST,
	MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE,
	MESSAGE_STYLE_HINT_TALL_LONG,
	MESSAGE_STYLE_BIG_MIDDLE,
	MESSAGE_STYLE_BIG_MIDDLE_FAST,
	MESSAGE_STYLE_HOUSE_NAME,
	MESSAGE_STYLE_HUGE_WAVE,
	MESSAGE_STYLE_SLOT_MACHINE,
	MESSAGE_STYLE_ZEN_GARDEN_LONG,
};

class MessageWidget
{
public:
	LawnApp* mApp;	// +0x0
	char mLabel[128];	// +0x4
	int mDisplayTime;	// +0x84
	int mDuration;	// +0x88
	MessageStyle mMessageStyle;	// +0x8C
	ReanimationID mTextReanimID[128];	// +0x90
	ReanimationType mReanimType;	// +0x290
	int mSlideOffTime;	// +0x294
	char mLabelNext[128];	// +0x298
	MessageStyle mMessageStyleNext;	// +0x318

	void ClearReanim();  // 0x458FC0
	void SetLabel(const std_string_PVZ& theNewLabel, MessageStyle theMessageStyle);  // 0x459010
	void LayoutReanimText();  // 0x4591E0
	void Update();  // 0x4594B0
	[[deprecated("Use DrawReanimatedTextFix")]]
	void DrawReanimatedText(Sexy::Graphics* g, Sexy::Font* theFont, const Sexy::Color& theColor, float thePosY);  // 0x459710
	void DrawReanimatedTextFix(Sexy::Graphics* g, Sexy::Font* theFont, const Sexy::Color& theColor, float thePosY);
	Sexy::Font* GetFont();  // 0x459990
	void Draw(Sexy::Graphics* g);  // 0x4599E0
};
