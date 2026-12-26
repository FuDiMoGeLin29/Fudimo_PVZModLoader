#pragma once
#include "../PVZForward.h"
#include "../SexyAppFramework/Common.h"

namespace Sexy { class Graphics; }

class ToolTipWidget
{
public:
	SexyString mTitle;               // +0x00
	SexyString mLabel;               // +0x1C
	SexyString mWarningText;         // +0x38
	int mX;                          // +0x54
	int mY;                          // +0x58
	int mWidth;                      // +0x5C
	int mHeight;                     // +0x60
	bool mVisible;                   // +0x64
	bool mCenter;                    // +0x65
	int mMinLeft;                    // +0x68
	int mMaxBottom;                  // +0x6C
	int mGetsLinesWidth;             // +0x70
	int mWarningFlashCounter;        // +0x74

	ToolTipWidget();
	~ToolTipWidget();  // 0x408A00
	void GetLines(PVZVector<std_string_PVZ>& theLines);  // 0x51A530
	[[deprecated("Use CalculateSizeFix")]]
	void CalculateSize();  // 0x51A710
	void SetLabel(const SexyString& theLabel);  // 0x51A8D0
	void SetTitle(const SexyString& theTitle);  // 0x51A950
	void SetWarningText(const SexyString& theWarningText);  // 0x51A9D0
	[[deprecated("Use DrawFix")]]
	void Draw(Sexy::Graphics* g);  // 0x51AA50
	void CalculateSizeFix();
	void DrawFix(Sexy::Graphics* g);
	void FlashWarning();
	void Update();
	void SetPosition(int theX, int theY);
};
