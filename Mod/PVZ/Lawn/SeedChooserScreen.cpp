#include "SeedChooserScreen.h"

bool SeedChooserScreen::DisplayRepickWarningDialog(const char* theMessage)
{
    uintptr_t func = 0x485340;
    bool result;

    _asm
    {
        mov eax, theMessage;
        mov ecx, this;
        call func;
        mov result, al;
    }
    return result;
}

bool SeedChooserScreen::PickedPlantType(SeedType theSeedType)
{
    uintptr_t func = 0x486CE0;
    bool result;

    _asm
    {
        mov edi, theSeedType;
        mov ecx, this;
        call func;
        mov result, al;
    }
    return result;
}

SeedChooserScreen::SeedChooserScreen()
{
	uintptr_t func = 0x483380;
	_asm
	{
		push this
		call func
	}
}

static_assert(sizeof(SeedChooserScreen) == 0xD40);

void SeedChooserScreen::CrazyDavePickSeeds()
{
	uintptr_t func = 0x483F70;
	_asm
	{
		push this
		call func
	}
}

bool SeedChooserScreen::Has7Rows()
{
	uintptr_t func = 0x484220;
	bool result;
	_asm
	{
		push this
		call func
		mov result, al
	}
	return result;
}

void SeedChooserScreen::GetSeedPositionInChooser(int theIndex, int& x, int& y)
{
	uintptr_t func = 0x484400;
	_asm
	{
		mov ebx, x
		mov ecx, theIndex
		mov edi, this
		push y
		call func
	}
}

void SeedChooserScreen::GetSeedPositionInBank(int theIndex, int& x, int& y)
{
	uintptr_t func = 0x484480;
	_asm
	{
		mov edi, theIndex
		mov esi, this
		push y
		push x
		call func
	}
}

unsigned int SeedChooserScreen::SeedNotRecommendedToPick(SeedType theSeedType)
{
	uintptr_t func = 0x4845E0;
	unsigned int result;
	_asm
	{
		mov esi, theSeedType
		push this
		call func
		mov result, eax
	}
	return result;
}

bool SeedChooserScreen::SeedNotAllowedDuringTrial(SeedType theSeedType)
{
	uintptr_t func = 0x484640;
	bool result;
	_asm
	{
		mov ebx, theSeedType
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void SeedChooserScreen::UpdateViewLawn()
{
	uintptr_t func = 0x484C30;
	_asm
	{
		push this
		call func
	}
}

void SeedChooserScreen::LandFlyingSeed(ChosenSeed& theChosenSeed)
{
	uintptr_t func = 0x484FD0;
	_asm
	{
		mov eax, theChosenSeed
		mov ecx, this
		call func
	}
}

void SeedChooserScreen::UpdateCursor()
{
	uintptr_t func = 0x485040;
	_asm
	{
		mov eax, this
		call func
	}
}

bool SeedChooserScreen::FlyersAreComming()
{
	uintptr_t func = 0x485370;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

bool SeedChooserScreen::FlyProtectionCurrentlyPlanted()
{
	uintptr_t func = 0x4853D0;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

bool SeedChooserScreen::CheckSeedUpgrade(SeedType theSeedTypeTo, SeedType theSeedTypeFrom)
{
	uintptr_t func = 0x485420;
	bool result;
	_asm
	{
		mov ecx, theSeedTypeFrom
		push theSeedTypeTo
		push this
		call func
		mov result, al
	}
	return result;
}

void SeedChooserScreen::OnStartButton()
{
	uintptr_t func = 0x485600;
	_asm
	{
		mov eax, this
		call func
	}
}

void SeedChooserScreen::PickRandomSeeds()
{
	uintptr_t func = 0x4859B0;
	_asm
	{
		push this
		call func
	}
}

SeedType SeedChooserScreen::SeedHitTest(int x, int y)
{
	uintptr_t func = 0x485D80;
	SeedType result;
	_asm
	{
		mov esi, this
		push y
		push x
		call func
		mov result, eax
	}
	return result;
}

SeedType SeedChooserScreen::FindSeedInBank(int theIndexInBank)
{
	uintptr_t func = 0x485E20;
	SeedType result;
	_asm
	{
		mov esi, this
		push theIndexInBank
		call func
		mov result, eax
	}
	return result;
}

void SeedChooserScreen::ClickedSeedInBank(ChosenSeed& theChosenSeed)
{
	uintptr_t func = 0x485E90;
	_asm
	{
		mov eax, this
		push theChosenSeed
		call func
	}
}

void SeedChooserScreen::ClickedSeedInChooser(ChosenSeed& theChosenSeed)
{
	uintptr_t func = 0x486030;
	_asm
	{
		mov eax, this
		push theChosenSeed
		call func
	}
}

void SeedChooserScreen::CancelLawnView()
{
	uintptr_t func = 0x486600;
	_asm
	{
		mov ecx, this
		call func
	}
}

void SeedChooserScreen::UpdateImitaterButton()
{
	uintptr_t func = 0x4866E0;
	_asm
	{
		push this
		call func
	}
}

void SeedChooserScreen::CloseSeedChooser()
{
	uintptr_t func = 0x486D20;
	_asm
	{
		mov ebx, this
		call func
	}
}

void SeedChooserScreen::UpdateAfterPurchase()
{
	uintptr_t func = 0x486F10;
	_asm
	{
		push this
		call func
	}
}
