#include "FModLoader.h"
#include <stdint.h>

static_assert(sizeof(Sexy::FMOD_INSTANCE) == 0x80);

Sexy::FMOD_INSTANCE::FMOD_INSTANCE()
{
	uintptr_t func = 0x5C99F0;
	_asm
	{
		mov esi, this;
		call func;
	}
}
