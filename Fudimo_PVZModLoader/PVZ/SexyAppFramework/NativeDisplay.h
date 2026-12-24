#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class NativeDisplay
{
public:
	int mRGBBits;	// +0x4
	unsigned long mRedMask;	// +0x8
	unsigned long mGreenMask;	// +0xC
	unsigned long mBlueMask;	// +0x10
	int mRedBits;	// +0x14
	int mGreenBits;	// +0x18
	int mBlueBits;	// +0x1C
	int mRedShift;	// +0x20
	int mGreenShift;	// +0x24
	int mBlueShift;	// +0x28

	NativeDisplay();  // 0x5887A0
	virtual ~NativeDisplay();  // 0x5887F0
};
}
