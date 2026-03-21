#include "main.h"
#include "HookAsm/HookAsm.h"
#include "PVZ/PVZ.h"

namespace Main
{
	void init_hook(HMODULE hModule)
	{
		//这里写初始化Hook的代码
		//例如：HookBegin((LPVOID)0x114514,Hookcallback);

	}

	void run(HMODULE hModule)
	{
		//这里写运行的代码
		char theStr[100];
		sprintf_s(theStr, "%X,%X,%X,%X,%X,%X,%X,%X", sizeof(Sexy::Widget), sizeof(Sexy::Slider), sizeof(Sexy::Checkbox), sizeof(Sexy::DialogButton), sizeof(NewLawnButton), sizeof(Sexy::Dialog), sizeof(LawnDialog), sizeof(Sexy::ButtonWidget));
		MessageBoxA(0, theStr, "information", MB_OK | MB_ICONINFORMATION);
		Sleep(1);
		FreeLibraryAndExitThread(hModule, 0);
	}

	void dll_exit()
	{
		//这里写退出Hook的代码

	}
}