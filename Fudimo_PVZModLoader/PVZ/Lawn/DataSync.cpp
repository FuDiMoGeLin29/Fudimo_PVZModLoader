#include "DataSync.h"
#include <stdint.h>

void DataReader::ReadString(std_string_PVZ& theStr)
{
	// 0x441C90 reads the length through EBX and writes the string through ESI.
	uintptr_t func = 0x441C90;
	_asm
	{
		mov ebx, this;
		mov esi, theStr;
		call func;
	}
}
