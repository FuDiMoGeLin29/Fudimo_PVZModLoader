#include "LawnMower.h"
#include "Zombie.h"
#include "../SexyAppFramework/Graphics.h"
#include <stdint.h>

// ---------------------------------------------------------------------------
// LawnMower member functions.
// Addresses and calling conventions come from
// Docs/pvz1051 function table workbook (see build/analysis/table_griditem_lawnmower.txt).
// ---------------------------------------------------------------------------

// 0x458000, eax = theRow, this on the stack (callee pops 4)
void LawnMower::LawnMowerInitialize(int theRow)
{
	uintptr_t func = 0x458000;
	_asm
	{
		mov eax, theRow;
		push this;
		call func;
	}
}

// 0x4581E0, edi = this
void LawnMower::UpdatePool()
{
	uintptr_t func = 0x4581E0;
	_asm
	{
		mov edi, this;
		call func;
	}
}

// 0x458540, eax = this, Zombie* on the stack (callee pops 4)
void LawnMower::MowZombie(Zombie* theZombie)
{
	uintptr_t func = 0x458540;
	_asm
	{
		mov eax, this;
		push theZombie;
		call func;
	}
}

// 0x4586E0, this on the stack (callee pops 4)
void LawnMower::Update()
{
	uintptr_t func = 0x4586E0;
	_asm
	{
		push this;
		call func;
	}
}

// 0x458A80, ecx = Graphics*, edx = this
void LawnMower::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x458A80;
	_asm
	{
		mov ecx, g;
		mov edx, this;
		call func;
	}
}

// 0x458D10, eax = this
void LawnMower::Die()
{
	uintptr_t func = 0x458D10;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x458DA0, esi = this
void LawnMower::StartMower()
{
	uintptr_t func = 0x458DA0;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x458EB0, ecx = this
void LawnMower::SquishMower()
{
	uintptr_t func = 0x458EB0;
	_asm
	{
		mov ecx, this;
		call func;
	}
}

// 0x458F60, eax = this
void LawnMower::EnableSuperMower()
{
	uintptr_t func = 0x458F60;
	_asm
	{
		mov eax, this;
		call func;
	}
}

Sexy::Rect LawnMower::GetLawnMowerAttackRect()
{
	return Sexy::Rect(static_cast<int>(mPosX), static_cast<int>(mPosY), 50, 80);
}
