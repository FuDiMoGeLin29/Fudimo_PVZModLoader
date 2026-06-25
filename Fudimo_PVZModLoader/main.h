#pragma once
#include <Windows.h>
extern "C"
{
	__declspec(dllexport) void _stdcall ModLoaderInit(HMODULE hModule);
}

namespace Main
{
	void init_hook(HMODULE hModule);

	void run(HMODULE hModule);

	void dll_exit();
}