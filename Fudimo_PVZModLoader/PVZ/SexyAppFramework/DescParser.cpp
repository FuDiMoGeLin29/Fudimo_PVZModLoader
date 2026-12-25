#include "DescParser.h"
#include <stdint.h>

Sexy::ListDataElement::ListDataElement(const ListDataElement& theListDataElement)
{
	uintptr_t func = 0x5B88E0;
	_asm
	{
		push this;
		mov edi, theListDataElement;
		call func;
	}
}

Sexy::ListDataElement& Sexy::ListDataElement::operator=(const ListDataElement& theListDataElement)
{
	if (this == &theListDataElement)
		return *this;

	uintptr_t func = 0x5B89A0;
	_asm
	{
		push theListDataElement;
		push this;
		call func;
	}
	return *this;
}
