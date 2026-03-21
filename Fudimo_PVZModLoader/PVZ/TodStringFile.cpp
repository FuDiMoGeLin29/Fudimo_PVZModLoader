#include "TodDebug.h"
#include "TodCommon.h"
#include "TodStringFile.h"

using namespace Sexy;

SexyString TodStringTranslate(const SexyString& theString)
{
	uintptr_t func = 0x519520;
	SexyString result;
	SexyString* resultPtr = &result;
	_asm
	{
		mov edx, theString;
		mov edi, resultPtr;
		call func;
	}
	return result;
}
