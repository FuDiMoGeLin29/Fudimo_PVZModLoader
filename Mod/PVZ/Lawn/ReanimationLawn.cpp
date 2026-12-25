#include "ReanimationLawn.h"
#include "../../ModInterface/Internal/IAsmFunc.h"
#include <stdint.h>

void ReanimatorCache::DrawReanimatorFrame(Sexy::Graphics* g, float thePosX, float thePosY, ReanimationType theReanimationType, const char* theTrackName, DrawVariation theDrawVariation)
{
	uintptr_t func = 0x46F100;

	IFXSAVE_Area fxsave_area = IAsm_Fxsave();
	_asm
	{
		push theDrawVariation;
		mov ecx, theTrackName;
		mov edx, theReanimationType;
		push thePosY;
		push thePosX;
		push g;
		call func;
	}
	IAsm_Fxrstor(fxsave_area);
}

Sexy::MemoryImage* ReanimatorCache::MakeBlankMemoryImage(int theWidth, int theHeight)
{
	uintptr_t func = 0x46F280;
	Sexy::MemoryImage* result;
	_asm
	{
		mov ebx, theHeight;
		mov ecx, theWidth;
		call func;
		mov result, eax;
	}
	return result;
}

Sexy::MemoryImage* ReanimatorCache::MakeCachedPlantFrame(SeedType theSeedType, DrawVariation theDrawVariation)
{
	uintptr_t func = 0x46F550;
    Sexy::MemoryImage* result;
	_asm
	{
		push theDrawVariation;
		mov ecx, theSeedType;
		call func;
        mov result, eax;
	}
    return result;
}

Sexy::MemoryImage* ReanimatorCache::MakeCachedMowerFrame(LawnMowerType theMowerType)
{
	uintptr_t func = 0x46F330;
	Sexy::MemoryImage* result;
	_asm
	{
		push theMowerType;
		call func;
		mov result, eax;
	}
	return result;
}

void ReanimatorCache::GetPlantImageSize(SeedType theSeedType, int& theOffsetX, int& theOffsetY, int& theWidth, int& theHeight)
{
	theOffsetX = -20;
	theOffsetY = -20;
	theWidth = 120;
	theHeight = 120;
	switch (theSeedType)
	{
	case SEED_TALLNUT:
		theOffsetY = -40;
		theHeight = 160;
		break;
	case SEED_MELONPULT:
	case SEED_WINTERMELON:
		theOffsetX = -40;
		theWidth = 160;
		break;
	case SEED_COBCANNON:
		theWidth = 200;
		break;
	}
}
