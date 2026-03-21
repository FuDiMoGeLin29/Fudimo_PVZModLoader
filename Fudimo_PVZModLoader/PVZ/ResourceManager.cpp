#include "ResourceManager.h"
#include "../PtrAPI.h"

Sexy::SharedImageRef Sexy::ResourceManager::GetImageThrow(const std_string_PVZ& theId)
{
	uintptr_t func = ReadPtr(uintptr_t, ReadPtr(uintptr_t, this) + 0x40);
	Sexy::SharedImageRef result;
	Sexy::SharedImageRef* pImage = &result;
	_asm
	{
		push theId;
		push pImage;
		mov ecx, this;
		call func;
	}
	return result;
}
