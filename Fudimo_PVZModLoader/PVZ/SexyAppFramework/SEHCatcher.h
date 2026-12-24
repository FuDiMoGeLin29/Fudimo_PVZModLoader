#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class SEHCatcher
{
public:
	unsigned char mReserved0[0x1];

	static long UnhandledExceptionFilter(EXCEPTION_POINTERS* lpExceptPtr);  // 0x5A3860
	static bool LoadImageHelp();  // 0x5A38A0
	static void UnloadImageHelp();  // 0x5A3A60
	static void GetSymbolsFromMapFile(std_string_PVZ& theDebugDump);  // 0x5A3B00
	static void DoHandleDebugEvent(EXCEPTION_POINTERS* lpEP);  // 0x5A4760
	static std_string_PVZ IntelWalk(CONTEXT* theContext);  // 0x5A4F80
	static std_string_PVZ ImageHelpWalk(CONTEXT* theContext);  // 0x5A5160
	static bool GetLogicalAddress(void* addr, char* szModule, unsigned long len, unsigned long& section, unsigned long& offset);  // 0x5A5580
	static std_string_PVZ GetFilename(const std_string_PVZ& thePath);  // 0x5A5630
	static long SEHWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);  // 0x5A5A20
	static long SubmitInfoWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);  // 0x5A5AD0
	static void WriteToFile(const std_string_PVZ& theErrorText);  // 0x5A5BD0
	static void SubmitReportThread(void* theArg);  // 0x5A5C90
	static void ShowSubmitInfoDialog();  // 0x5A6E90
	static void ShowErrorDialog(const std_string_PVZ& theErrorTitle, const std_string_PVZ& theErrorText);  // 0x5A7170
	static std_string_PVZ GetSysInfo();  // 0x5A7580
};
}

bool StrToLongHex(const std_string_PVZ& aString, unsigned long* theValue);  // 0x5A3A80

long SEHProgressWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);  // 0x5A56C0

void CreateProgressWindow();  // 0x5A58A0
