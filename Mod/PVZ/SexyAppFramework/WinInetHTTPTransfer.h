#pragma once
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
enum EResult
{
	RESULT_DONE,
	RESULT_NOT_STARTED,
	RESULT_NOT_COMPLETED,
	RESULT_NOT_FOUND,
	RESULT_HTTP_ERROR,
	RESULT_HTTP_REDIRECT,
	RESULT_ABORTED,
	RESULT_SOCKET_ERROR,
	RESULT_INVALID_ADDR,
	RESULT_CONNECT_FAIL,
	RESULT_DISCONNECTED,
	RESULT_INTERNAL_ERROR,
};
}

namespace Sexy
{
class WinInetHTTPTransfer
{
public:
	std_string_PVZ mSpecifiedBaseURL;	// +0x4
	std_string_PVZ mSpecifiedRelURL;	// +0x20
	std_string_PVZ mURL;	// +0x3C
	std_string_PVZ mProto;	// +0x58
	std_string_PVZ mUserName;	// +0x74
	std_string_PVZ mUserPass;	// +0x90
	std_string_PVZ mHost;	// +0xAC
	int mPort;	// +0xC8
	std_string_PVZ mPath;	// +0xCC
	std_string_PVZ mAction;	// +0xE8
	std_string_PVZ mUserAgent;	// +0x104
	std_string_PVZ mPostContentType;	// +0x120
	std_string_PVZ mPostData;	// +0x13C
	FILE* mFP;	// +0x158
	bool mUsingFile;	// +0x15C
	std_string_PVZ mContent;	// +0x160
	int mContentLength;	// +0x17C
	int mCurContentLength;	// +0x180
	bool mTransferPending;	// +0x184
	bool mThreadRunning;	// +0x185
	bool mExiting;	// +0x186
	bool mAborted;	// +0x187
	Sexy::EResult mResult;	// +0x188
	UnknownClass<0x18> mFileCritSection;	// +0x18C

	WinInetHTTPTransfer();  // 0x5AD110
	virtual ~WinInetHTTPTransfer();  // 0x5AD230
	void Get(const std_string_PVZ& theURL);  // 0x5AD450
	void Reset();  // 0x5AD480
	void Abort();  // 0x5AD540
	void WaitFor();  // 0x5AD550
	std_string_PVZ GetContent();  // 0x5AD570
	static void TransferThreadProcStub(void* theArg);  // 0x5AD710
	void GetHelper(const std_string_PVZ& theURL);  // 0x5AD730
	void PrepareTransfer(const std_string_PVZ& theURL);  // 0x5AD790
	void StartTransfer();  // 0x5ADC70
	void TransferThreadProc();  // 0x5ADCD0
	void Fail(Sexy::EResult theResult);  // 0x5AE170
};
}
