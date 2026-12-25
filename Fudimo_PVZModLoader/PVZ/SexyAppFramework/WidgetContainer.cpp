#include "WidgetContainer.h"

Sexy::WidgetContainer::WidgetContainer()
{
	uintptr_t func = 0x536F00;

	_asm
	{
		mov esi, this;
		call func;
	}
}

void Sexy::WidgetContainer::InsertWidgetHelper(const WidgetIteratorList& where, Widget* theWidget)
{
	uintptr_t func = 0x537580;
	_asm
	{
		push theWidget;
		mov eax, where;
		mov ecx, this;
		call func;
	}
}
