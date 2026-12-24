#pragma once
#include "../PVZForward.h"
#include "Widget.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class EditWidget : public Sexy::Widget
{
public:
	int mId;	// +0x88
	std_string_PVZ mString;	// +0x8C
	std_string_PVZ mPasswordDisplayString;	// +0xA8
	Sexy::Font* mFont;	// +0xC4
	UnknownClass<0xC> mWidthCheckList;	// +0xC8
	Sexy::EditListener* mEditListener;	// +0xD4
	bool mShowingCursor;	// +0xD8
	bool mDrawSelOverride;	// +0xD9
	bool mHadDoubleClick;	// +0xDA
	int mCursorPos;	// +0xDC
	int mHilitePos;	// +0xE0
	int mBlinkAcc;	// +0xE4
	int mBlinkDelay;	// +0xE8
	int mLeftPos;	// +0xEC
	int mMaxChars;	// +0xF0
	int mMaxPixels;	// +0xF4
	char mPasswordChar;	// +0xF8
	std_string_PVZ mUndoString;	// +0xFC
	int mUndoCursor;	// +0x118
	int mUndoHilitePos;	// +0x11C
	int mLastModifyIdx;	// +0x120
	enum
	{
		COLOR_BKG = 0,
		COLOR_OUTLINE = 1,
		COLOR_TEXT = 2,
		COLOR_HILITE = 3,
		COLOR_HILITE_TEXT = 4,
		NUM_COLORS = 5,
	};
	using WidthCheck = Sexy::WidthCheck;

	EditWidget(Sexy::EditListener* theEditListener);  // 0x53CC40
	virtual void ProcessKey(Sexy::KeyCode theKey, char theChar);  // 0x53DA50
	virtual void HiliteWord();  // 0x53EDA0
	virtual void SetFont(Sexy::Font* theFont, Sexy::Font* theWidthCheckFont);  // 0x53D130
	virtual void SetText(const std_string_PVZ& theText, bool leftPosToZero);  // 0x53CFC0
	virtual bool IsPartOfWord(char theArg1);  // vftable + 0x128
	virtual int GetCharAt(int x, int y);  // 0x53E970
	virtual void FocusCursor(bool theArg1);  // vftable + 0x130
	virtual ~EditWidget();  // 0x53CD90
	virtual void MarkDirty() override;  // 0x53EF00
	virtual void Update() override;  // 0x53D7D0
	virtual void Draw(Sexy::Graphics* g) override;  // 0x53D180
	virtual void Resize(int theX, int theY, int theWidth, int theHeight) override;  // 0x53D100
	virtual void GotFocus() override;  // 0x53D730
	virtual void LostFocus() override;  // 0x53D790
	virtual void KeyChar(char theChar) override;  // 0x53E950
	virtual void KeyDown(Sexy::KeyCode theKey) override;  // 0x53E900
	virtual void MouseEnter() override;  // 0x53EEE0
	virtual void MouseLeave() override;  // 0x53EEF0
	virtual void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;  // 0x53ECC0
	virtual void MouseDown(int x, int y, int theClickCount) override;  // 0x4566E0
	virtual void MouseUp(int x, int y, int theBtnNum, int theClickCount) override;  // 0x53ED30
	virtual void MouseDrag(int x, int y) override;  // 0x53EE90
	void ClearWidthCheckFonts();  // 0x53CEB0
	void AddWidthCheckFont(Sexy::Font* theFont, int theMaxPixels);  // 0x53CF40
	std_string_PVZ& GetDisplayString();  // 0x53D030
	void UpdateCaretPos();  // 0x53D6B0
	void EnforceMaxPixels();  // 0x53D830
};
}

namespace Sexy
{
class WidthCheck
{
public:
	Sexy::Font* mFont;	// +0x0
	int mWidth;	// +0x4

};
}
