#include "std_string_PVZ.h"

std_string_PVZ::std_string_PVZ()
{
	uintptr_t func = 0x404400;

	_asm
	{
		mov ecx, this;
		call func;
	}
}

std_string_PVZ::std_string_PVZ(const char* _Ptr)
{
	uintptr_t func = 0x404450;

	_asm
	{
		push _Ptr;
		mov ecx, this;
		call func;
	}
}

std_string_PVZ::std_string_PVZ(const std_string_PVZ& theOther)
{
	uintptr_t func = 0x41F160;
	_asm
	{
		push theOther;
		mov ecx, this;
		call func;
	}
}

std_string_PVZ& std_string_PVZ::operator=(const std_string_PVZ& theOther)
{
	uintptr_t func = 0x403E20;
	_asm
	{
		push -1;
		push 0;
		push theOther;
		mov ecx, this;
		call func;
	}
	return *this;
}

std_string_PVZ::~std_string_PVZ()
{
	uintptr_t func = 0x404420;

	_asm
	{
		mov ecx, this;
		call func;
	}
}

void std_string_PVZ::append(const char* _Ptr, unsigned int _Count)
{
	uintptr_t func = 0x41E3E0;

	_asm
	{
		push _Count;
		push _Ptr;
		mov ecx, this;
		call func;
	}
}

void std_string_PVZ::append(const char* _Ptr)
{
	append(_Ptr, strlen(_Ptr));
}

const char* std_string_PVZ::c_str() const
{
	uintptr_t func = 0x4042D0;
	const char* result;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, eax;
	}
    return result;
}

_NODISCARD bool operator<(
	const std_string_PVZ& _Left, const std_string_PVZ& _Right) noexcept
{
	return std::string(_Left.c_str(), _Left._Mysize) < std::string(_Right.c_str(), _Right._Mysize);
}