#include "INewProjectile.h"
#include <Windows.h>
#include <tchar.h>

void* GetProjectileExtraClass(const char* theModId, Projectile* theProjectile)
{
	HMODULE hModule = GetModuleHandle(_T("..\\Fudimo_PVZModLoader.dll"));
	return nullptr;
}
