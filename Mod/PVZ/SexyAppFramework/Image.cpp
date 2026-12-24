#include "Image.h"
#include <stdint.h>
#include "../../PtrAPI.h"

int Sexy::Image::GetWidth()
{
    uintptr_t func = 0x588A10;
    int result;
    _asm
    {
        mov eax, this;
        call func;
        mov result, eax;
    }
    return result;
}

int Sexy::Image::GetHeight()
{
    uintptr_t func = 0x588A20;
    int result;
    _asm
    {
        mov eax, this;
        call func;
        mov result, eax;
    }
    return result;
}

int Sexy::Image::GetCelWidth()
{
    uintptr_t func = 0x588A40;
    int result;
    _asm
    {
        mov ecx, this;
        call func;
        mov result, eax;
    }
    return result;
}

int Sexy::Image::GetCelHeight()
{
    uintptr_t func = 0x588A30;
    int result;
    _asm
    {
        mov ecx, this;
        call func;
        mov result, eax;
    }
    return result;
}
