#include "Coin.h"
#include "LawnApp.h"
#include "../SexyAppFramework/Color.h"
#include "../SexyAppFramework/Graphics.h"
#include <stdint.h>

// ---------------------------------------------------------------------------
// Coin member functions.
// Addresses and calling conventions come from the PVZ 1.0.0.1051 function
// table (see build/analysis/table_coin.txt). Several functions use custom
// register arguments, documented on each implementation.
// ---------------------------------------------------------------------------

// 0x42FF60: ecx = CoinMotion, eax = CoinType, stack = theY, theX, this (ret 0xC)
void Coin::CoinInitialize(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion)
{
	uintptr_t func = 0x42FF60;
	_asm
	{
		mov ecx, theCoinMotion;
		mov eax, theCoinType;
		push theY;
		push theX;
		push this;
		call func;
	}
}

// 0x432C00: ecx = this, theClickCount on the stack (callee pops 4)
void Coin::MouseDown(int theClickCount)
{
	uintptr_t func = 0x432C00;
	_asm
	{
		mov ecx, this;
		push theClickCount;
		call func;
	}
}

// 0x432E20: edx = this, theHitResult/theY/theX on the stack (callee pops 0xC)
bool Coin::MouseHitTest(int theX, int theY, HitResult* theHitResult)
{
	uintptr_t func = 0x432E20;
	bool result = false;
	_asm
	{
		mov edx, this;
		push theHitResult;
		push theY;
		push theX;
		call func;
		mov result, al;
	}
	return result;
}

// 0x432DD0: esi = this
void Coin::Die()
{
	uintptr_t func = 0x432DD0;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x431500: eax = this
void Coin::Update()
{
	uintptr_t func = 0x431500;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x431810: g and this on the stack (callee pops 8)
void Coin::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x431810;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x432060: ecx = this
void Coin::Collect()
{
	uintptr_t func = 0x432060;
	_asm
	{
		mov ecx, this;
		call func;
	}
}

// 0x4329A0: eax = this, result in eax
int Coin::GetSunValue()
{
	uintptr_t func = 0x4329A0;
	int result = 0;
	_asm
	{
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

// 0x4329D0: eax = theCoinType, result in eax
int Coin::GetCoinValue(CoinType theCoinType)
{
	uintptr_t func = 0x4329D0;
	int result = 0;
	_asm
	{
		mov eax, theCoinType;
		call func;
		mov result, eax;
	}
	return result;
}

// 0x430AC0: this on the stack (callee pops 4)
void Coin::UpdateFall()
{
	uintptr_t func = 0x430AC0;
	_asm
	{
		push this;
		call func;
	}
}

// 0x4309D0: eax = this
void Coin::ScoreCoin()
{
	uintptr_t func = 0x4309D0;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x430E40: ecx = this
void Coin::UpdateCollected()
{
	uintptr_t func = 0x430E40;
	_asm
	{
		mov ecx, this;
		call func;
	}
}

// 0x4316F0: ecx = this, esi = output Color (returns the same pointer in eax)
Sexy::Color Coin::GetColor()
{
	uintptr_t func = 0x4316F0;
	Sexy::Color result;
	Sexy::Color* pResult = &result;
	_asm
	{
		mov esi, pResult;
		mov ecx, this;
		call func;
	}
	return result;
}

// 0x430970: eax = this, result in al
bool Coin::IsMoney()
{
	uintptr_t func = 0x430970;
	bool result = false;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x430990: eax = this, result in al
bool Coin::IsSun()
{
	uintptr_t func = 0x430990;
	bool result = false;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x4317D0: ecx = this, result in eax
SeedType Coin::GetFinalSeedPacketType()
{
	uintptr_t func = 0x4317D0;
	int result = 0;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return (SeedType)result;
}

// 0x432F80: eax = this, result in al
bool Coin::IsLevelAward()
{
	uintptr_t func = 0x432F80;
	bool result = false;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x432FE0: ecx = this, result in al
bool Coin::CoinGetsBouncyArrow()
{
	uintptr_t func = 0x432FE0;
	bool result = false;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x431F30: edi = this, theNumCoins/theCoinType on the stack (callee pops 8)
void Coin::FanOutCoins(CoinType theCoinType, int theNumCoins)
{
	uintptr_t func = 0x431F30;
	_asm
	{
		mov edi, this;
		push theNumCoins;
		push theCoinType;
		call func;
	}
}

// 0x433050: ecx = this, result in eax
int Coin::GetDisappearTime()
{
	uintptr_t func = 0x433050;
	int result = 0;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

// 0x432B00: edx = this
void Coin::PlayCollectSound()
{
	uintptr_t func = 0x432B00;
	_asm
	{
		mov edx, this;
		call func;
	}
}

// 0x432000: esi = this
void Coin::TryAutoCollectAfterLevelAward()
{
	uintptr_t func = 0x432000;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x4309B0: eax = this, result in al
bool Coin::IsPresentWithAdvice()
{
	uintptr_t func = 0x4309B0;
	bool result = false;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x432A00: ecx = this
void Coin::PlayLaunchSound()
{
	uintptr_t func = 0x432A00;
	_asm
	{
		mov ecx, this;
		call func;
	}
}

// 0x432A90: eax = this
void Coin::PlayGroundSound()
{
	uintptr_t func = 0x432A90;
	_asm
	{
		mov eax, this;
		call func;
	}
}

void Coin::StartFade()
{
	mFadeCount = 15;
}

void Coin::UpdateFade()
{
	// Inlined in Coin::Update at 0x431550. A level award stays until it is collected.
	if (mFadeCount <= 0)
		return;

	const GameMode aMode = mApp->mGameMode;
	if (LawnApp::IsEndlessIZombie(aMode) || LawnApp::IsEndlessScaryPotter(aMode) ||
		mType == COIN_NOTE || !IsLevelAward())
	{
		if (--mFadeCount == 0)
			Die();
	}
}

float Coin::GetSunScale()
{
	if (mType == COIN_SMALLSUN)
		return 0.5f;
	if (mType == COIN_LARGESUN)
		return 2.0f;
	return 1.0f;
}

void Coin::DroppedUsableSeed()
{
	mIsBeingCollected = false;
	if (mTimesDropped == 0 && mDisappearCounter > 1200)
		mDisappearCounter = 1200;
	++mTimesDropped;
}
