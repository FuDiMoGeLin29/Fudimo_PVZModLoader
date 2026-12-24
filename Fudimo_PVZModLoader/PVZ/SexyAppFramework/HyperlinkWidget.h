#pragma once
#include "ButtonWidget.h"
#include "Color.h"
#include "../PVZForward.h"

namespace Sexy
{
class HyperlinkWidget : public Sexy::ButtonWidget
{
public:
	Sexy::Color mColor;	// +0x120
	Sexy::Color mOverColor;	// +0x130
	int mUnderlineSize;	// +0x140
	int mUnderlineOffset;	// +0x144

	HyperlinkWidget(Sexy::ButtonListener* theListener);  // 0x53C9E0
	virtual void Draw(Sexy::Graphics* g) override;  // 0x53CA60
	virtual void MouseEnter() override;  // 0x53CC00
	virtual void MouseLeave() override;  // 0x53CC20
};
}
