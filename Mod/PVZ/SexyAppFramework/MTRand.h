#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class MTAutoDisallowRand
{
public:
	unsigned char mReserved0[0x1];

};
}

namespace Sexy
{
class MTRand
{
public:
	unsigned long mt[624];	// +0x0
	int mti;	// +0x9C0

	MTRand() : MTRand(4357UL) {}
	MTRand(unsigned long seed);  // 0x5A9890
	static void SetRandAllowed(bool allowed);  // 0x5A98B0
	void SRand(unsigned long seed);  // 0x5A98D0
	static unsigned long Next();  // 0x5A9930
	unsigned long NextNoAssert();  // 0x5A9940
	unsigned long NextNoAssert(unsigned long range);  // 0x5A9A40
	unsigned long Next(unsigned long range);  // 0x5A9A50
	static float NextNoAssert(float range);  // 0x5A9A60
	static float Next(float range);  // 0x5A9AA0
};
}
