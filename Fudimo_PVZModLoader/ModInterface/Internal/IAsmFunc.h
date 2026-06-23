#pragma once
#include "IHookAsm.h"

#ifdef MODLOADOR_EXPORTS
#define MODLOADOR_API __declspec(dllexport)
#else
#pragma comment(lib, "Fudimo_PVZModLoader.lib")
#define MODLOADOR_API __declspec(dllimport)
#endif

extern "C"
{
	//使用汇编cmp指令取得标志位
	MODLOADOR_API IEflags IAsm_Cmp(int num1, int num2);
	//使用汇编test指令取得标志位
	MODLOADOR_API IEflags IAsm_Test(int num1, int num2);
	//保存全部浮点数寄存器
	MODLOADOR_API IFXSAVE_Area IAsm_Fxsave();
	//恢复全部浮点数寄存器
	MODLOADOR_API void IAsm_Fxrstor(const IFXSAVE_Area& theFxsaveArea);
	/// <summary>
	/// 生成ret XXXX指令的EIP地址
	/// </summary>
	/// <param name="theEspAdd">ESP增加的值(填写0则会内部调用不含参数的Asm_Ret重载函数)</param>
	/// <returns>EIP地址(0则失败)</returns>
	MODLOADOR_API int32_t IAsm_Ret2(int16_t theEspAdd);
	/// <summary>
	/// 生成Ret指令的EIP地址
	/// </summary>
	/// <returns>EIP地址(0则失败)</returns>
	MODLOADOR_API int32_t IAsm_Ret();
	/// <summary>
	/// 释放生成的ret/ret XXXX指令的EIP地址
	/// </summary>
	/// <param name="theEspAdd">ESP增加的值</param>
	MODLOADOR_API void IAsm_Ret_Free(int16_t theEspAdd);
	/// <summary>
	/// 生成修改Esp并Jmp到指定地址的EIP地址
	/// </summary>
	/// <param name="theEsp">修改的ESP</param>
	/// <param name="theJmpAddress">Jmp到地址</param>
	/// <returns>EIP地址(0则失败)</returns>
	MODLOADOR_API int32_t IAsm_Mov_Esp_And_Jmp(int32_t theEsp, int32_t theJmpAddress);
	/// <summary>
	/// 释放生成的修改Esp并Jmp到指定地址的EIP地址
	/// </summary>
	/// <param name="theEsp">修改的ESP</param>
	/// <param name="theJmpAddress">Jmp到地址</param>
	MODLOADOR_API void IAsm_Mov_Esp_And_Jmp_Free(int32_t theEsp, int32_t theJmpAddress);
}