#ifndef GAME_NEW_OPERATOR_H
#define GAME_NEW_OPERATOR_H

#if defined(__cplusplus) && defined(_M_IX86)
#include <stddef.h>

/// <summary>
/// 通过 PVZ 1051 的游戏堆为单个对象分配内存。
/// </summary>
/// <param name="size">需要分配的字节数。</param>
/// <returns>由游戏分配器返回的内存地址。</returns>
/// <remarks>每个 Win32 DLL 只链接一份 GameNewOperator.cpp，释放时使用对应的删除运算符。</remarks>
void* __cdecl operator new(size_t size);
/// <summary>
/// 通过 PVZ 1051 的游戏堆为对象数组分配内存。
/// </summary>
/// <param name="size">需要分配的字节数。</param>
/// <returns>由游戏分配器返回的内存地址。</returns>
/// <remarks>每个 Win32 DLL 只链接一份 GameNewOperator.cpp，释放时使用对应的删除运算符。</remarks>
void* __cdecl operator new[](size_t size);
/// <summary>
/// 通过游戏堆释放单个对象占用的内存。
/// </summary>
/// <param name="ptr">由对应分配运算符返回的地址。</param>
void __cdecl operator delete(void* ptr) noexcept;
/// <summary>
/// 通过游戏堆释放对象数组占用的内存。
/// </summary>
/// <param name="ptr">由对应分配运算符返回的地址。</param>
void __cdecl operator delete[](void* ptr) noexcept;
/// <summary>
/// 通过带大小的重载释放单个对象占用的内存。
/// </summary>
/// <param name="ptr">由对应分配运算符返回的地址。</param>
/// <param name="size">编译器传入的字节数，转交游戏分配器时忽略此值。</param>
void __cdecl operator delete(void* ptr, size_t size) noexcept;
/// <summary>
/// 通过带大小的重载释放对象数组占用的内存。
/// </summary>
/// <param name="ptr">由对应分配运算符返回的地址。</param>
/// <param name="size">编译器传入的字节数，转交游戏分配器时忽略此值。</param>
void __cdecl operator delete[](void* ptr, size_t size) noexcept;
#endif

#endif
