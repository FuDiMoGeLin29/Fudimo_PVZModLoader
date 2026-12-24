#pragma once
#include "../PVZForward.h"

enum EDownloaderStatus
{
	STATUS_Done,
	STATUS_NotStarted,
	STATUS_Pending,
	STATUS_FileNotFound,
	STATUS_ServerError,
	STATUS_Aborted,
	STATUS_SocketError,
	STATUS_InvalidAddress,
	STATUS_ConnectFailed,
	STATUS_Disconnected,
	STATUS_InternalError,
};

class PopDRMComm
{
public:
	HWND mHwnd;	// +0x0
	HWND mDRMHwnd;	// +0x4
	void* mFileHandle;	// +0x8
	void* mDataPtr;	// +0xC
	bool mConnected;	// +0x10
	void* mEvent;	// +0x14
	void* mThread;	// +0x18
	unsigned int mThreadID;	// +0x1C
	unsigned int mRequiredThread;	// +0x20
	int mLockMsg;	// +0x24
	int mTimingMsg;	// +0x28
	int mQueryMsg;	// +0x2C
	int mConnectMsg;	// +0x30
	int mResponseMsg;	// +0x34
	int mForceLockMsg;	// +0x38
	int mBuyGameMsg;	// +0x3C
	int mShowScreenMsg;	// +0x40
	int mWaitMsg;	// +0x44
	UnknownClass<0x18> mStringCritSection;	// +0x48
	class Web { public: using EDownloaderStatus = ::EDownloaderStatus; };

	PopDRMComm();  // 0x5D5AC0
	~PopDRMComm();  // 0x5D5B60
	void Start();  // 0x5D5BC0
	void CreateData();  // 0x5D5C10
	void EnableLocking();  // 0x5D5C80
	bool QueryData();  // 0x5D5CB0
	void BuyGame();  // 0x5D5CE0
	bool Connect();  // 0x5D5D60
	static void ShowWindow(void* lpThreadParameter);  // 0x5D5DC0
	static long WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);  // 0x5D5EC0
};
