#include "SeedPacket.h"
#include "../SexyAppFramework/Graphics.h"
#include <stdint.h>

// ---------------------------------------------------------------------------
// SeedPacket / SeedBank member functions.
// Addresses and calling conventions come from the PVZ 1.0.0.1051 function
// table (see build/analysis/table_seedpacket.txt).
// ---------------------------------------------------------------------------

// 1051 constructs each packet inline in SeedBank::SeedBank (0x489000).
SeedPacket::SeedPacket()
{
	mWidth = SEED_PACKET_WIDTH;
	mHeight = SEED_PACKET_HEIGHT;
	mRefreshCounter = 0;
	mRefreshTime = 0;
	mIndex = -1;
	mOffsetX = 0;
	mPacketType = SEED_NONE;
	mImitaterType = SEED_NONE;
	mSlotMachineCountDown = 0;
	mSlotMachiningNextSeed = SEED_NONE;
	mSlotMachiningPosition = 0.0f;
	mActive = true;
	mRefreshing = false;
	mTimesUsed = 0;
}

void SeedPacket::Activate()
{
	mActive = true;
}

void SeedPacket::Deactivate()
{
	mActive = false;
	mRefreshCounter = 0;
	mRefreshTime = 0;
	mRefreshing = false;
}

void SeedPacket::SetActivate(bool theActive)
{
	if (theActive)
		Activate();
	else
		Deactivate();
}

void SeedPacket::SlotMachineStart()
{
	mSlotMachineCountDown = 400;
	mSlotMachiningPosition = 0.0f;
	PickNextSlotMachineSeed();
}

// 0x487070: this on the stack (callee pops 4)
void SeedPacket::PickNextSlotMachineSeed()
{
	uintptr_t func = 0x487070;
	_asm
	{
		push this;
		call func;
	}
}

// 0x487190: edi = this (the function copies EDI to ESI for CanPickUp)
void SeedPacket::FlashIfReady()
{
	uintptr_t func = 0x487190;
	_asm
	{
		mov edi, this;
		call func;
	}
}

// 0x487250: eax = this
void SeedPacket::Update()
{
	uintptr_t func = 0x487250;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x488220: g and this on the stack (callee pops 8)
void SeedPacket::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x488220;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x488500: esi = this, result in al
bool SeedPacket::CanPickUp()
{
	uintptr_t func = 0x488500;
	bool result = false;
	_asm
	{
		mov esi, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x488590: this on the stack (callee pops 4)
void SeedPacket::MouseDown()
{
	uintptr_t func = 0x488590;
	_asm
	{
		push this;
		call func;
	}
}

// 0x488EC0: eax = this
void SeedPacket::WasPlanted()
{
	uintptr_t func = 0x488EC0;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x488F90: eax = this, esi = theX, ebx = theY, edi = theHitResult
bool SeedPacket::MouseHitTest(int theX, int theY, HitResult* theHitResult)
{
	uintptr_t func = 0x488F90;
	bool result = false;
	_asm
	{
		mov edi, theHitResult;
		mov ebx, theY;
		mov esi, theX;
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x489B50: esi = this, edi = theSeedType, edx = theImitaterType
void SeedPacket::SetPacketType(SeedType theSeedType, SeedType theImitaterType)
{
	uintptr_t func = 0x489B50;
	_asm
	{
		mov edx, theImitaterType;
		mov edi, theSeedType;
		mov esi, this;
		call func;
	}
}

// ---------------------------------------------------------------------------
// SeedBank
// ---------------------------------------------------------------------------

// 0x489000: ecx = this, returns this in eax
SeedBank::SeedBank()
{
	uintptr_t func = 0x489000;
	_asm
	{
		mov ecx, this;
		call func;
	}
}

// 0x489630: g and this on the stack (callee pops 8)
void SeedBank::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x489630;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x489970: eax = theHitResult, x/y/this on the stack (callee pops 0xC)
bool SeedBank::MouseHitTest(int x, int y, HitResult* theHitResult)
{
	uintptr_t func = 0x489970;
	bool result = false;
	_asm
	{
		mov eax, theHitResult;
		push y;
		push x;
		push this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x489A20: eax = this, edx = theX, esi = theY
bool SeedBank::ContainsPoint(int theX, int theY)
{
	uintptr_t func = 0x489A20;
	bool result = false;
	_asm
	{
		mov esi, theY;
		mov edx, theX;
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x489A50: eax = this, theSeedType on the stack (callee pops 4)
void SeedBank::AddSeed(SeedType theSeedType)
{
	uintptr_t func = 0x489A50;
	_asm
	{
		mov eax, this;
		push theSeedType;
		call func;
	}
}

// 0x489AC0: esi = this, edx = theIndex
void SeedBank::RemoveSeed(int theIndex)
{
	uintptr_t func = 0x489AC0;
	_asm
	{
		mov edx, theIndex;
		mov esi, this;
		call func;
	}
}

// 0x489B20: ecx = this, result in eax
int SeedBank::GetNumSeedsOnConveyorBelt()
{
	uintptr_t func = 0x489B20;
	int result = 0;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

// 0x489C70: esi = this
void SeedBank::UpdateConveyorBelt()
{
	uintptr_t func = 0x489C70;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x489CD0: esi = this
void SeedBank::UpdateWidth()
{
	uintptr_t func = 0x489CD0;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x489D50: this on the stack (callee pops 4)
void SeedBank::RefreshAllPackets()
{
	uintptr_t func = 0x489D50;
	_asm
	{
		push this;
		call func;
	}
}

int SeedBank::CountOfTypeOnConveyorBelt(SeedType theSeedType)
{
	int aCount = 0;
	for (int i = 0; i < mNumPackets; ++i)
	{
		auto aPacket = i < SEEDBANK_MAX ? &mSeedPackets[i] :
			static_cast<SeedPacket*>(PVZArray::ResolvePVZArray(&mSeedPackets, PVZArray::Member::SeedPackets, i, 0, nullptr));
		if (!aPacket) break;
		if (aPacket->mPacketType == theSeedType)
			++aCount;
	}
	return aCount;
}
