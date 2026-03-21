#pragma once
#include <Windows.h>

namespace Main
{
	void init_hook(HMODULE hModule);

	void run(HMODULE hModule);

	void dll_exit();
}