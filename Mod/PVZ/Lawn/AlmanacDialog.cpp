#include "AlmanacDialog.h"
#include "../SexyAppFramework/Graphics.h"
#include <stdint.h>

// 0x401010: theApp and this on the stack (callee pops 8), returns this
AlmanacDialog::AlmanacDialog(LawnApp* theApp)
{
	uintptr_t func = 0x401010;
	_asm
	{
		push theApp;
		push this;
		call func;
	}
}

// 0x401970: eax = this
void AlmanacDialog::ClearPlantsAndZombies()
{
	uintptr_t func = 0x401970;
	_asm
	{
		mov eax, this;
		call func;
	}
}


// 0x401A30: esi = this
void AlmanacDialog::SetupPlant()
{
	uintptr_t func = 0x401A30;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x401B70: esi = this
void AlmanacDialog::SetupZombie()
{
	uintptr_t func = 0x401B70;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x401BE0: eax = thePage, ecx = this
void AlmanacDialog::SetPage(AlmanacPage thePage)
{
	uintptr_t func = 0x401BE0;
	_asm
	{
		mov eax, thePage;
		mov ecx, this;
		call func;
	}
}


// 0x401E70: g and this on the stack (callee pops 8)
void AlmanacDialog::DrawIndex(Sexy::Graphics* g)
{
	uintptr_t func = 0x401E70;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x402060: g and this on the stack (callee pops 8)
void AlmanacDialog::DrawPlants(Sexy::Graphics* g)
{
	uintptr_t func = 0x402060;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x402C00: g and this on the stack (callee pops 8)
void AlmanacDialog::DrawZombies(Sexy::Graphics* g)
{
	uintptr_t func = 0x402C00;
	_asm
	{
		push g;
		push this;
		call func;
	}
}


// 0x403940: x/y/this on the stack (callee pops 0xC), result in eax
SeedType AlmanacDialog::SeedHitTest(int x, int y)
{
	uintptr_t func = 0x403940;
	int result = -1;
	_asm
	{
		push y;
		push x;
		push this;
		call func;
		mov result, eax;
	}
	return (SeedType)result;
}

// 0x403A10: ebx = theZombieType, this on the stack (callee pops 4)
bool AlmanacDialog::ZombieIsShown(ZombieType theZombieType)
{
	uintptr_t func = 0x403A10;
	bool result = false;
	_asm
	{
		mov ebx, theZombieType;
		push this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x403B30: ecx = theZombieType, eax = this, result in al
bool AlmanacDialog::ZombieHasDescription(ZombieType theZombieType)
{
	uintptr_t func = 0x403B30;
	bool result = false;
	_asm
	{
		mov ecx, theZombieType;
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

// 0x403BB0: esi = y, edi = x, this on the stack (callee pops 4), result in eax
ZombieType AlmanacDialog::ZombieHitTest(int x, int y)
{
	uintptr_t func = 0x403BB0;
	int result = -1;
	_asm
	{
		mov esi, y;
		mov edi, x;
		push this;
		call func;
		mov result, eax;
	}
	return (ZombieType)result;
}



static_assert(sizeof(AlmanacDialog) == 0x7E4);
