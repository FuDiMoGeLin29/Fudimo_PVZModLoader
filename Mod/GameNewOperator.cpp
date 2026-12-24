#include "GameNewOperator.h"

// PVZ 1.0.0.1051 (Win32)
void* __cdecl operator new(size_t size)
{
    auto gameNew = reinterpret_cast<void* (__cdecl*)(size_t)>(0x61C130);
    return gameNew(size);
}

void __cdecl operator delete(void* ptr) noexcept
{
    auto gameDelete = reinterpret_cast<void (__cdecl*)(void*)>(0x61C19A);
    gameDelete(ptr);
}

// The game also forwards array allocation and deletion to the scalar operators.
void* __cdecl operator new[](size_t size)
{
    return ::operator new(size);
}

void __cdecl operator delete[](void* ptr) noexcept
{
    ::operator delete(ptr);
}

void __cdecl operator delete(void* ptr, size_t) noexcept
{
    ::operator delete(ptr);
}

void __cdecl operator delete[](void* ptr, size_t) noexcept
{
    ::operator delete[](ptr);
}
