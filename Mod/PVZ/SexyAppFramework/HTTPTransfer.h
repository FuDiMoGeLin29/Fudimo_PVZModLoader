#pragma once
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class HTTPTransfer
{
public:
	int mTransferId;	// +0x4
	int mSocket;	// +0x8
	std_string_PVZ mSendStr;	// +0xC
	std_string_PVZ mSpecifiedBaseURL;	// +0x28
	std_string_PVZ mSpecifiedRelURL;	// +0x44
	std_string_PVZ mURL;	// +0x60
	std_string_PVZ mProto;	// +0x7C
	std_string_PVZ mHost;	// +0x98
	int mPort;	// +0xB4
	std_string_PVZ mPath;	// +0xB8
	int mContentLength;	// +0xD4
	std_string_PVZ mContent;	// +0xD8
	bool mTransferPending;	// +0xF4
	bool mThreadRunning;	// +0xF5
	bool mExiting;	// +0xF6
	bool mAborted;	// +0xF7
	int mResult;	// +0xF8
	int mDemoLastKnownResult;	// +0xFC
	enum
	{
		RESULT_DONE = 0,
		RESULT_NOT_STARTED = 1,
		RESULT_NOT_COMPLETED = 2,
		RESULT_NOT_FOUND = 3,
		RESULT_HTTP_ERROR = 4,
		RESULT_ABORTED = 5,
		RESULT_SOCKET_ERROR = 6,
		RESULT_INVALID_ADDR = 7,
		RESULT_CONNECT_FAIL = 8,
		RESULT_DISCONNECTED = 9,
	};

	HTTPTransfer();  // 0x5ABA40
	virtual ~HTTPTransfer();  // 0x5ABB10
	static std_string_PVZ GetAbsURL(const std_string_PVZ& theBaseURL, const std_string_PVZ& theRelURL);  // 0x5ABC60
	void Fail(int theResult);  // 0x5ABF00
	bool SocketWait(bool checkRead, bool checkWrite);  // 0x5ABF10
	void GetThreadProc();  // 0x5AC020
	static void GetThreadProcStub(void* theArg);  // 0x5AC890
	void PrepareTransfer(const std_string_PVZ& theURL);  // 0x5AC8A0
	void StartTransfer();  // 0x5ACB20
	void GetHelper(const std_string_PVZ& theURL);  // 0x5ACB60
	void Get(const std_string_PVZ& theBaseURL, const std_string_PVZ& theRelURL);  // 0x5ACD10
	static void SendRequestString(const std_string_PVZ& theSendString);  // 0x5ACDA0
	void Abort();  // 0x5ACDF0
	void Reset();  // 0x5ACE00
	void UpdateStatus();  // 0x5ACE80
	void WaitFor();  // 0x5AD070
	int GetResultCode();  // 0x5AD0A0
	std_string_PVZ GetContent();  // 0x5AD0B0
};
}
