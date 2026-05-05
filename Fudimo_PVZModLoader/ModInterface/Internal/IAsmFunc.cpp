#include "IAsmFunc.h"
#include "../../HookAsm/HookAsm.h"

MODLOADOR_API IEflags IAsm_Cmp(int num1, int num2)
{
    return Asm_Cmp(num1, num2);
}

MODLOADOR_API IEflags IAsm_Test(int num1, int num2)
{
    return Asm_Test(num1, num2);
}

#pragma pack(push, 1)        // 取消结构体对齐填充
alignas(16) volatile IFXSAVE_Area gFxsave_area;
#pragma pack(pop)              // 恢复默认对齐

MODLOADOR_API IFXSAVE_Area IAsm_Fxsave()
{
    IFXSAVE_Area result;
    _fxsave((void*)&gFxsave_area);
    memcpy(&result, (void*)&gFxsave_area, sizeof(FXSAVE_Area));
    return result;
}

MODLOADOR_API void IAsm_Fxrstor(const IFXSAVE_Area& theFxsaveArea)
{
    memcpy((void*)&gFxsave_area, &theFxsaveArea, sizeof(FXSAVE_Area));
    _fxrstor((void*)&gFxsave_area);
}

MODLOADOR_API int32_t IAsm_Ret2(int16_t theEspAdd)
{
    return Asm_Ret(theEspAdd);
}

MODLOADOR_API int32_t IAsm_Ret()
{
    return Asm_Ret();
}

MODLOADOR_API void IAsm_Ret_Free(int16_t theEspAdd)
{
    return Asm_Ret_Free(theEspAdd);
}

MODLOADOR_API int32_t IAsm_Mov_Esp_And_Jmp(int32_t theEsp, int32_t theJmpAddress)
{
    return Asm_Mov_Esp_And_Jmp(theEsp, theJmpAddress);
}

MODLOADOR_API void IAsm_Mov_Esp_And_Jmp_Free(int32_t theEsp, int32_t theJmpAddress)
{
    return Asm_Mov_Esp_And_Jmp_Free(theEsp, theJmpAddress);
}
