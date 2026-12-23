#include "HasWarning.h"
#include "../HookAsm/HookAsm.h"

bool HasWarning::AskCleanup()
{
	return MessageBoxA(nullptr,
		"存档中存在未安装或已禁用的 Mod 数据，是否清理并继续读取？\r\n\r\n"
		"是：移除未知 Mod 的对象和相关数据。下次保存时会写入清理结果。\r\n"
		"否：返回关卡选择，保留原存档。",
		"警告！", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

void HasWarning::InitHook()
{
	HookBegin((LPVOID)0x4819D0, [](Register&) {
		Reset();
		});
}
