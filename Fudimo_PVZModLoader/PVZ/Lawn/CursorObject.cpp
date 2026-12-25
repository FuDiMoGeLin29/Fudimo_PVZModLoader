#include "CursorObject.h"
#include "LawnApp.h"
#include "../SexyAppFramework/Graphics.h"
#include <stdint.h>

// ---------------------------------------------------------------------------
// CursorObject member functions (PVZ 1.0.0.1051 function table).
// A CursorObject is 0x4C bytes.
// ---------------------------------------------------------------------------

// 0x438640: edi = this, returns this in eax
CursorObject::CursorObject()
{
	uintptr_t func = 0x438640;
	_asm
	{
		mov edi, this;
		call func;
	}
}

// 0x438780: esi = this
void CursorObject::Update()
{
	uintptr_t func = 0x438780;
	_asm
	{
		mov esi, this;
		call func;
	}
}

// 0x438820: g and this on the stack (callee pops 8)
void CursorObject::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x438820;
	_asm
	{
		push g;
		push this;
		call func;
	}
}

void CursorObject::Die()
{
	mApp->RemoveReanimation(mReanimCursorID);
}
