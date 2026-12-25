#include "D3DTester.h"
#include <stdint.h>

bool Sexy::D3DTester::Init(HWND theHWND, IDirectDraw7* theDDraw)
{
	uintptr_t func = 0x569DD0;
	bool result;
	_asm
	{
		push theHWND;
		mov edx, theDDraw;
		mov ecx, this;
		call func;
		mov result, al;
	}
	return result;
}

void Sexy::D3DTester::TestD3D(HWND theHWND, IDirectDraw7* theDDraw)
{
	// DDInterface::Do3DTest passes the window in ECX at 0x561709.
	uintptr_t func = 0x56B7D0;
	_asm
	{
		mov ecx, theHWND;
		mov edx, theDDraw;
		mov eax, this;
		call func;
	}
}
