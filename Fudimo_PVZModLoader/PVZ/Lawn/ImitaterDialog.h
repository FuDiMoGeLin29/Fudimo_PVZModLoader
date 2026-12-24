#pragma once
#include "LawnDialog.h"
#include "../PVZForward.h"
#include "SeedPacket.h"

class ImitaterDialog : public LawnDialog
{
public:
	ToolTipWidget* mToolTip;	// +0x16C
	SeedType mToolTipSeed;	// +0x170

	ImitaterDialog();  // 0x482B00
	virtual void Update() override;  // 0x482E50
	virtual void Draw(Sexy::Graphics* g) override;  // 0x482EC0
	virtual void MouseDown(int x, int y, int theClickCount) override;  // 0x483270
	virtual void MouseUp(int x, int y, int theClickCount) override;  // 0x483370
	SeedType SeedHitTest(int x, int y);  // 0x482D30
	void UpdateCursor();  // 0x482DD0
	void GetSeedPosition(int theIndex, int& x, int& y);  // 0x482E70
	void ShowToolTip();  // 0x483030
};
