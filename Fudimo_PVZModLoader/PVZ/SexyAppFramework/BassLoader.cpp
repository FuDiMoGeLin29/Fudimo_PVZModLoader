#include "BassLoader.h"
#include <stdint.h>

// The 1051 wrappers read the active instance themselves.
int Sexy::BASS_INSTANCE::BASS_MusicSetAmplify(unsigned long handle, unsigned long amp)
{
	uintptr_t func = 0x5C8600;
	int result;
	_asm
	{
		mov eax, amp;
		mov ecx, handle;
		call func;
		mov result, eax;
	}
	return result;
}

int Sexy::BASS_INSTANCE::BASS_MusicPlay(unsigned long handle)
{
	uintptr_t func = 0x5C8620;
	int result;
	_asm
	{
		mov ecx, handle;
		call func;
		mov result, eax;
	}
	return result;
}

int Sexy::BASS_INSTANCE::BASS_MusicPlayEx(unsigned long handle, unsigned long pos, int flags)
{
	uintptr_t func = 0x5C8630;
	int result;
	_asm
	{
		push flags;
		push pos;
		mov edi, handle;
		call func;
		mov result, eax;
	}
	return result;
}

int Sexy::BASS_INSTANCE::BASS_ChannelResume(unsigned long handle)
{
	uintptr_t func = 0x5C8670;
	int result;
	_asm
	{
		mov ecx, handle;
		call func;
		mov result, eax;
	}
	return result;
}

int Sexy::BASS_INSTANCE::BASS_StreamPlay(unsigned long handle, int flush, unsigned long flags)
{
	uintptr_t func = 0x5C8680;
	int result;
	_asm
	{
		push flush;
		mov eax, flags;
		mov edi, handle;
		call func;
		mov result, eax;
	}
	return result;
}
