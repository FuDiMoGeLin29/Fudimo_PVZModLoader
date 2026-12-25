// Offline test fixture only. If the launcher loads it, the process environment records the mistake.
#include <Windows.h>

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
		SetEnvironmentVariableW(L"FUDIMO_TEST_MOD_EXECUTED", L"DllMain");
	return TRUE;
}

#define EXPORT extern "C" __declspec(dllexport)
EXPORT const char* ModId()
{
	SetEnvironmentVariableW(L"FUDIMO_TEST_MOD_EXECUTED", L"ModId");
	return "Probe";
}
EXPORT const char* ModName() { return "Probe"; }
EXPORT const char* ModDescription() { return ""; }
EXPORT const char* ModVersion() { return "1"; }
EXPORT const char* ModAuthor() { return "Test"; }
EXPORT void DependModIds(const char***, int* count) { *count = 0; }
EXPORT bool ModInit(void*) { return true; }
