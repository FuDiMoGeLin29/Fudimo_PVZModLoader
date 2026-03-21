#include "GameButton.h"
#include <stdint.h>

LawnStoneButton* MakeButton(int theId, Sexy::ButtonListener* theListener, const std_string_PVZ& theText)
{
    uintptr_t func = 0x448620;
    LawnStoneButton* result;
    _asm
    {
        push theText;
        push theListener;
        push theId;
        call func;
        add esp, 0xC;
        mov result, eax;
    }
    return result;
}

NewLawnButton* MakeNewButton(int theId, Sexy::ButtonListener* theListener, const std_string_PVZ& theText, Sexy::Font* theFont, Sexy::Image* theImageNormal, Sexy::Image* theImageOver, Sexy::Image* theImageDown)
{
    uintptr_t func = 0x448BC0;
    NewLawnButton* result;
    _asm
    {
        push theImageDown;
        mov ebx, theImageOver;
        mov edi, theImageNormal;
        push theFont;
        push theText;
        push theListener;
        push theId;
        call func;
        add esp, 0x14;
        mov result, eax;
    }
    return result;
}

NewLawnButton::NewLawnButton(Sexy::Image* theComponentImage, int theId, Sexy::ButtonListener* theListener)
{
    uintptr_t func = 0x4486C0;

    _asm
    {
        push theListener;
        mov ecx,theId;
        push this;
        call func;
    }
    mComponentImage = theComponentImage;
}

void NewLawnButton::SetLabel(const SexyString& theLabel)
{
    uintptr_t func = 0x4484E0;

    _asm
    {
        mov edx,theLabel;
        push this;
        call func;
    }
}

void LawnStoneButton::SetLabel(const SexyString& theLabel)
{
    uintptr_t func = 0x448550;

    _asm
    {
        mov edx,theLabel;
        push this;
        call func;
    }
}