#include "Common.h"
#include <stdint.h>

float RandRangeFloat(float theMin, float theMax)
{
	uintptr_t func = 0x511CB0;
	float result;
	_asm
	{
		push theMax;
		push theMin;
		call func;
		add esp, 0x8;
		fstp result;
	}
	return result;
}

bool Sexy::StringLessNoCase::operator()(const std_string_PVZ& s1, const std_string_PVZ& s2) const
{
	uintptr_t func = 0x46C6A0;
	bool result;
	_asm
	{
		mov eax, s2;
		mov ecx, s1;
		call func;
		mov result, al;
	}
	return result;
}

bool Sexy::StringGreaterNoCase::operator()(const std_string_PVZ& s1, const std_string_PVZ& s2) const
{
	return StringLessNoCase()(s2, s1);
}

bool Sexy::StringEqualNoCase::operator()(const std_string_PVZ& s1, const std_string_PVZ& s2) const
{
	StringLessNoCase aLess;
	return !aLess(s1, s2) && !aLess(s2, s1);
}
