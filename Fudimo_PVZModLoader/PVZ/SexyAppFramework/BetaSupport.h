#pragma once
#include "Buffer.h"
#include "../PVZForward.h"
#include "WinInetHTTPTransfer.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class DataLogEntry
{
public:
	Sexy::Buffer mBuffer;	// +0x0
	std_string_PVZ mFileName;	// +0x20
	std_string_PVZ mFileExt;	// +0x3C

};
}

namespace Sexy
{
class BetaSupport
{
public:
	Sexy::SexyApp* mApp;	// +0x4
	void* mDialogFont;	// +0x8
	void* mItalicsFont;	// +0xC
	void* mBoldFont;	// +0x10
	int mPeriodCount;	// +0x14
	HWND__* mHWnd;	// +0x18
	HWND__* mTextHWnd;	// +0x1C
	HWND__* mNameHWnd;	// +0x20
	HWND__* mPasswordHWnd;	// +0x24
	Sexy::WinInetHTTPTransfer mWinInetHTTPTransfer;	// +0x28
	bool mAborted;	// +0x1CC
	bool mDialogClosed;	// +0x1CD
	std_string_PVZ mBetaCommentURL;	// +0x1D0
	std_string_PVZ mDemoUploadFile;	// +0x1EC
	std_string_PVZ mName;	// +0x208
	std_string_PVZ mPassword;	// +0x224
	bool mValidated;	// +0x240
	UnknownClass<0xC> mDataLogs;	// +0x244

	BetaSupport(Sexy::SexyApp* theApp);  // 0x5B18B0
	virtual ~BetaSupport();  // 0x5B1A70
	static void PositionDialog(HWND theHwnd);  // 0x5B1BC0
	void WaitForDialogClose();  // 0x5B1C40
	static long ValidateWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);  // 0x5B1CB0
	static long LoginWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);  // 0x5B1E20
	void ReadFromRegistry();  // 0x5B2040
	void WriteToRegistry();  // 0x5B2170
	std_string_PVZ GetBetaSiteDomainName();  // 0x5B2230
	bool GetLoginInfo();  // 0x5B2280
	bool ValidateWithServer();  // 0x5B25E0
	bool Validate();  // 0x5B3800
};
}
