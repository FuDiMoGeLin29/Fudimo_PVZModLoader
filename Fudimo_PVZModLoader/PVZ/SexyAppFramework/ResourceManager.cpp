#include "ResourceManager.h"
#include "../../PtrAPI.h"

bool Sexy::ResourceManager::ParseResourcesFile(const std_string_PVZ& theFilename)
{
	uintptr_t func = 0x5B6A20;
	bool result;

	_asm
	{
		mov ecx, theFilename;
		push this;
        call func;
        mov result, al;
	}
    return result;
}
