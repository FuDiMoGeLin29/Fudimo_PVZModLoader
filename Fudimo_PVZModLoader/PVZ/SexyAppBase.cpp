#include "SexyAppBase.h"

namespace Sexy
{ 

	bool SexyAppBase::RegistryWriteInteger(const std_string_PVZ& theValueName, int theValue)
	{
		uintptr_t func = 0x549900;
		bool result = false;

		_asm
		{
			push theValue;
			mov ebx, theValueName;
			mov ecx, this;
			call func;
			mov result, al;
		}
		return result;
	}

	bool SexyAppBase::RegistryWriteBoolean(const std_string_PVZ& theValueName, bool theValue)
	{
		uintptr_t func = 0x549920;
		bool result = false;

		_asm
		{
			push theValue;
			mov ebx, theValueName;
			mov edx, this;
			call func;
			mov result, al;
		}
		return result;
	}

	bool SexyAppBase::RegistryReadInteger(const std_string_PVZ& theValueName, int* theValue)
	{
		uintptr_t func = 0x54A3F0;
		bool result = false;

		_asm
		{
			push theValue;
			push theValueName;
			mov edx, this;
			call func;
			mov result, al;
		}
		return result;
	}

	bool SexyAppBase::RegistryReadBoolean(const std_string_PVZ& theValueName, bool* theValue)
	{
		uintptr_t func = 0x54A440;
		bool result = false;

		_asm
		{
			push theValue;
			mov ecx, theValueName;
			mov edx, this;
			call func;
			mov result, al;
		}
		return result;
	}
	void SexyAppBase::ClearUpdateBacklog()
	{
		uintptr_t func = 0x5456A0;

		_asm
		{
			mov esi, this;
			call func;
		}
	}
}
