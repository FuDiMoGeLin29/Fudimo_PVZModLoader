#pragma once

// ---------------------------------------------------------------------------
// Compatibility shim for the HookAsm 1.23 / Zydis based framework.
//
// The framework moved its public API into namespace HookAsm, but the loader
// sources were written against the previous global-scope API and are stored in
// the GBK code page, so they are intentionally left byte-for-byte untouched.
//
// This header is included at the very end of HookAsm.h, which means every
// translation unit that includes the framework header keeps compiling without
// a single change to the game sources. It must stay ASCII-only (it is included
// from a GBK translation unit) and must never be included by asmjit/Zydis
// sources.
//
// When HookAsm.h is replaced by a newer framework release, just append
//   #include "HookAsmCompat.h"
// to the end of the new header again.
// ---------------------------------------------------------------------------

#ifdef __cplusplus

// Unqualified names (Register, HookCallBack, OriginalCodeLocation, Asm_*,
// OriginalCodeLocation_Front, ...) keep resolving exactly as before.
using namespace HookAsm;

// `::HookBegin` style calls need real declarations in the global namespace.
using HookAsm::HookBegin;
using HookAsm::HookStop;
using HookAsm::HookFunctionBegin;
using HookAsm::HookFunctionStop;

// The previous HookBegin took jmpBackAddress as its fourth argument; the new
// one inserts minDisAsmSize before it. Preserve the old four-argument shape
// (used by FudimoObjectRegistry) by forwarding with minDisAsmSize = 0.
inline HookAsm::HookError HookBegin(LPVOID hookAddress, HookAsm::HookCallBack callBack,
	HookAsm::OriginalCodeLocation originalCodeLocation, LPCVOID jmpBackAddress)
{
	return HookAsm::HookBegin(hookAddress, callBack, originalCodeLocation, 0, jmpBackAddress);
}

#endif // __cplusplus
