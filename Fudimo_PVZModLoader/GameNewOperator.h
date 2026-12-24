#ifndef GAME_NEW_OPERATOR_H
#define GAME_NEW_OPERATOR_H

#if defined(__cplusplus) && defined(_M_IX86)
#include <stddef.h>

// Link GameNewOperator.cpp once per DLL to use the PVZ 1051 heap.
void* __cdecl operator new(size_t size);
void* __cdecl operator new[](size_t size);
void __cdecl operator delete(void* ptr) noexcept;
void __cdecl operator delete[](void* ptr) noexcept;
void __cdecl operator delete(void* ptr, size_t size) noexcept;
void __cdecl operator delete[](void* ptr, size_t size) noexcept;
#endif

#endif
