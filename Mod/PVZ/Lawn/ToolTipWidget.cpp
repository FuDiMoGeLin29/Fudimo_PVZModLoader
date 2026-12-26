#include "ToolTipWidget.h"
#include <stdint.h>
#include <cstddef>

static_assert(sizeof(ToolTipWidget) == 0x78 && offsetof(ToolTipWidget, mWarningText) == 0x38,
	"1051 ToolTipWidget layout");

ToolTipWidget::ToolTipWidget()
	: mX(0), mY(0), mWidth(0), mHeight(0), mVisible(true), mCenter(false),
	mMinLeft(0), mMaxBottom(600), mGetsLinesWidth(0), mWarningFlashCounter(0)
{
}

void ToolTipWidget::SetLabel(const SexyString& theLabel)
{
	uintptr_t func = 0x51A8D0;
	_asm
	{
		mov edx, theLabel;
		mov esi, this;
        call func;
	}
}

void ToolTipWidget::SetTitle(const SexyString& theTitle)
{
	uintptr_t func = 0x51A950;
	_asm
	{
		mov edx, theTitle;
		mov esi, this;
		call func;
	}
}
void ToolTipWidget::FlashWarning()
{
	mWarningFlashCounter = 70;
}

void ToolTipWidget::Update()
{
	if (mWarningFlashCounter > 0) --mWarningFlashCounter;
}

void ToolTipWidget::SetPosition(int theX, int theY)
{
	mX = theX;
	mY = theY;
}
