#pragma once
#include "ButtonListener.h"
#include "../PVZForward.h"
#include "Widget.h"

namespace Sexy
{
class ScrollbarWidget : public Sexy::Widget, public Sexy::ButtonListener
{
public:
	Sexy::ScrollbuttonWidget* mUpButton;	// +0x8C
	Sexy::ScrollbuttonWidget* mDownButton;	// +0x90
	bool mInvisIfNoScroll;	// +0x94
	int mId;	// +0x98
	unsigned char mReserved9C[0x4];
	double mValue;	// +0xA0
	double mMaxValue;	// +0xA8
	double mPageSize;	// +0xB0
	bool mHorizontal;	// +0xB8
	int mButtonLength;	// +0xBC
	bool mPressedOnThumb;	// +0xC0
	int mMouseDownThumbPos;	// +0xC4
	int mMouseDownX;	// +0xC8
	int mMouseDownY;	// +0xCC
	int mUpdateMode;	// +0xD0
	int mUpdateAcc;	// +0xD4
	int mButtonAcc;	// +0xD8
	int mLastMouseX;	// +0xDC
	int mLastMouseY;	// +0xE0
	Sexy::ScrollListener* mScrollListener;	// +0xE4
	Sexy::Image* mThumbImage;	// +0xE8
	Sexy::Image* mBarImage;	// +0xEC
	Sexy::Image* mPagingImage;	// +0xF0
	unsigned char mReservedF4[0x4];
	enum
	{
		COLOR_BAR = 0,
		COLOR_BAR_PAGING = 1,
		COLOR_THUMB = 2,
		COLOR_DARK_OUTLINE = 3,
		COLOR_MEDIUM_OUTLINE = 4,
		COLOR_LIGHT_OUTLINE = 5,
		NUM_COLORS = 6,
	};

	virtual void SetInvisIfNoScroll(bool invisIfNoScroll) = 0;
	virtual void SetMaxValue(double theNewMaxValue) = 0;
	virtual void SetPageSize(double theNewPageSize) = 0;
	virtual void SetValue(double theNewValue) = 0;
	virtual void SetHorizontal(bool isHorizontal) = 0;
	virtual void SetButtonImages(Sexy::Image* theArg1, Sexy::Image* theArg2, Sexy::Image* theArg3) = 0;
	virtual void SetThumbImage(Sexy::Image* theArg1) = 0;
	virtual void SetBarImages(Sexy::Image* theArg1, Sexy::Image* theArg2) = 0;
	virtual void SetButtonColors(int (*theArg1)[3], int theArg2) = 0;
	virtual void SetButtonColors(int (*theArg1)[4], int theArg2) = 0;
	virtual void SetButtonColor(int theArg1, const Sexy::Color& theArg2) = 0;
	virtual void ResizeScrollbar(int theX, int theY, int theWidth, int theHeight) = 0;
	virtual bool AtBottom() = 0;
	virtual void GoToBottom() = 0;
	virtual void DrawThumb(Sexy::Graphics* g, int theX, int theY, int theWidth, int theHeight) = 0;
	virtual void DrawThumb(Sexy::Graphics* theArg1, Sexy::Rect theArg2) = 0;
	virtual int GetTrackSize() = 0;
	virtual int GetThumbSize() = 0;
	virtual int GetThumbPosition() = 0;
	virtual void ClampValue() = 0;
	virtual void SetThumbPosition(int thePosition) = 0;
	virtual int ThumbCompare(int x, int y) = 0;
};
}
