#pragma once
#include "Font.h"
#include "../PVZForward.h"

namespace Sexy
{
class SysFont : public Sexy::Font
{
public:
	void* mHFont;	// +0x14
	Sexy::SexyAppBase* mApp;	// +0x18
	bool mDrawShadow;	// +0x1C
	bool mSimulateBold;	// +0x1D

	SysFont(const std_string_PVZ& theFace, int thePointSize, bool bold, bool italics, bool underline);  // 0x599C30
	SysFont(Sexy::SexyAppBase* theApp, const std_string_PVZ& theFace, int thePointSize, int theScript);  // 0x599C90
	SysFont(const Sexy::SysFont& theSysFont);  // 0x599DA0
	virtual ~SysFont();  // 0x599E10
	[[deprecated("Use StringWidthFix")]]
	virtual int StringWidth(const std_string_PVZ& theString) override;  // 0x599E30
	[[deprecated("Use DrawStringFix")]]
	virtual void DrawString(Sexy::Graphics* g, int theX, int theY, const std_string_PVZ& theString, const Sexy::Color& theColor, const Sexy::Rect& theClipRect) override;  // 0x599EC0
	virtual Sexy::SysFont* Duplicate() override;  // 0x59A6E0
	void Init(Sexy::SexyAppBase* theApp, const std_string_PVZ& theFace, int thePointSize, int theScript, bool bold, bool italics, bool underline, bool useDevCaps);  // 0x599CC0
};
}
