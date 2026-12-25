#include "GridItem.h"
#include "Board.h"
#include "Zombie.h"
#include "../SexyAppFramework/Graphics.h"
#include "../PVZ.h"
#include <stdint.h>

// ---------------------------------------------------------------------------
// GridItem member functions.
// Addresses and calling conventions come from
// Docs/pvz1051 function table workbook (see build/analysis/table_griditem_lawnmower.txt).
// The non standard register conventions are documented on every function.
// ---------------------------------------------------------------------------

// 0x44CFA0, eax = this
GridItem::GridItem()
{
	uintptr_t func = 0x44CFA0;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x44D000, esi = this
void GridItem::GridItemDie()
{
	uintptr_t func = 0x44D000;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x44D070, esi = this, Graphics* on the stack (callee pops 4)
void GridItem::DrawGridItemOverlay(Sexy::Graphics* g)
{
	uintptr_t func = 0x44D070;
	_asm
	{
		mov esi, this;
		push g;
		call func;
	}
}

// 0x44D140, ecx = Graphics*, edx = this
void GridItem::DrawGridItem(Sexy::Graphics* g)
{
	uintptr_t func = 0x44D140;
	_asm
	{
		mov ecx, g;
		mov edx, this;
		call func;
	}
}

// 0x44D250, ebx = Graphics*, this on the stack (callee pops 4)
void GridItem::DrawIZombieBrain(Sexy::Graphics* g)
{
	uintptr_t func = 0x44D250;
	_asm
	{
		mov ebx, g;
		push this;
		call func;
	}
}

// 0x44D3A0, g and this on the stack (callee pops 8)
void GridItem::DrawGraveStone(Sexy::Graphics* g)
{
	uintptr_t func = 0x44D3A0;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x44D690, esi = Graphics*, this on the stack (callee pops 4)
void GridItem::DrawStinky(Sexy::Graphics* g)
{
	uintptr_t func = 0x44D690;
	_asm
	{
		mov esi, g;
		push this;
		call func;
	}
}

// 0x44D860, g and this on the stack (callee pops 8)
void GridItem::DrawCrater(Sexy::Graphics* g)
{
	uintptr_t func = 0x44D860;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x44DB00, g and this on the stack (callee pops 8)
void GridItem::DrawScaryPot(Sexy::Graphics* g)
{
	uintptr_t func = 0x44DB00;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x44DFD0, g and this on the stack (callee pops 8)
void GridItem::DrawLadder(Sexy::Graphics* g)
{
	uintptr_t func = 0x44DFD0;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

// 0x44E090, this on the stack (callee pops 4)
void GridItem::AddGraveStoneParticles()
{
	uintptr_t func = 0x44E090;
	_asm
	{
		push this;
		call func;
	}
}

// 0x44E1B0, eax = this
void GridItem::OpenPortal()
{
	uintptr_t func = 0x44E1B0;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x44E360, esi = this
void GridItem::ClosePortal()
{
	uintptr_t func = 0x44E360;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x44E400, edi = this
void GridItem::UpdatePortal()
{
	uintptr_t func = 0x44E400;
	_asm
	{
		mov edi, this;
		call func;
	}
}

// 0x44E520, edi = this
void GridItem::UpdateScaryPot()
{
	uintptr_t func = 0x44E520;
	_asm
	{
		mov edi, this;
		call func;
	}
}

// 0x44E5E0, eax = this
void GridItem::Update()
{
	uintptr_t func = 0x44E5E0;
	_asm
	{
		mov eax, this;
		call func;
	}
}

// 0x44E6A0, this on the stack (callee pops 4), result in eax
Zombie* GridItem::RakeFindZombie()
{
	uintptr_t func = 0x44E6A0;
	Zombie* result = nullptr;
	_asm
	{
		push this;
		call func;
		mov result, eax;
	}
	return result;
}

// 0x44E780, eax = this
void GridItem::UpdateRake()
{
	uintptr_t func = 0x44E780;
	_asm
	{
		mov eax, this;
		call func;
	}
}

bool GridItem::IsOpenPortal()
{
	return (mGridItemType == GRIDITEM_PORTAL_CIRCLE || mGridItemType == GRIDITEM_PORTAL_SQUARE)
		&& mGridItemState != GRIDITEM_STATE_PORTAL_CLOSED;
}

void GridItem::UpdateBrain()
{
	if (mGridItemState == GRIDITEM_STATE_BRAIN_SQUISHED && --mGridItemCounter <= 0)
		GridItemDie();

	if (mTransparentCounter > 0)
		--mTransparentCounter;
}
