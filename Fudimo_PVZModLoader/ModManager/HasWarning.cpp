#include "HasWarning.h"
#include "../HookAsm/HookAsm.h"

bool gHasWarning = false;

void HasWarning::InitHook()
{
	//Hook SyncBoard
	HookBegin((LPVOID)0x4819D0, [](Register& reg) {
		gHasWarning = false;
		});
}
