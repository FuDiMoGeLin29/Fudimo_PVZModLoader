#pragma once
#include "IHookAsm.h"

#include "ModLoaderAPI.h"

#ifndef MODLOADOR_EXPORTS
#pragma comment(lib, "Fudimo_PVZModLoader.lib")
#endif

extern "C"
{
	/// <summary>
	/// 取得 CMP 比较两个操作数后的标志位。
	/// </summary>
	/// <param name="num1">第一个比较值。</param>
	/// <param name="num2">第二个比较值。</param>
	/// <returns>比较得到的标志位。</returns>
	MODLOADOR_API IEflags IAsm_Cmp(int num1, int num2);
	/// <summary>
	/// 取得 TEST 对两个操作数按位与后的标志位。
	/// </summary>
	/// <param name="num1">第一个操作数。</param>
	/// <param name="num2">第二个操作数。</param>
	/// <returns>测试得到的标志位。</returns>
	MODLOADOR_API IEflags IAsm_Test(int num1, int num2);
	/// <summary>
	/// 保存浮点寄存器状态。
	/// </summary>
	/// <returns>本次保存的状态快照。</returns>
	MODLOADOR_API IFXSAVE_Area IAsm_Fxsave();
	/// <summary>
	/// 从快照恢复浮点寄存器状态。
	/// </summary>
	/// <param name="theFxsaveArea">由 IAsm_Fxsave 保存的快照。</param>
	MODLOADOR_API void IAsm_Fxrstor(const IFXSAVE_Area& theFxsaveArea);
	/// <summary>
	/// 获取带栈清理参数的返回指令地址。
	/// </summary>
	/// <param name="theEspAdd">额外清理的字节数，为 0 时使用 IAsm_Ret。</param>
	/// <returns>指令地址，失败时返回 0。</returns>
	MODLOADOR_API int32_t IAsm_Ret2(int16_t theEspAdd);
	/// <summary>
	/// 获取不带参数的返回指令地址。
	/// </summary>
	/// <returns>指令地址，失败时返回 0。</returns>
	MODLOADOR_API int32_t IAsm_Ret();
	/// <summary>
	/// 释放指定返回指令对应的资源。
	/// </summary>
	/// <param name="theEspAdd">获取地址时指定的栈清理字节数。</param>
	MODLOADOR_API void IAsm_Ret_Free(int16_t theEspAdd);
	/// <summary>
	/// 获取设置 ESP 后跳转的指令地址。
	/// </summary>
	/// <param name="theEsp">指定的 ESP 值。</param>
	/// <param name="theJmpAddress">跳转目标地址。</param>
	/// <returns>指令地址，失败时返回 0。</returns>
	MODLOADOR_API int32_t IAsm_Mov_Esp_And_Jmp(int32_t theEsp, int32_t theJmpAddress);
	/// <summary>
	/// 释放设置 ESP 后跳转的指令所用的资源。
	/// </summary>
	/// <param name="theEsp">获取地址时指定的 ESP 值。</param>
	/// <param name="theJmpAddress">获取地址时指定的跳转目标。</param>
	MODLOADOR_API void IAsm_Mov_Esp_And_Jmp_Free(int32_t theEsp, int32_t theJmpAddress);
}