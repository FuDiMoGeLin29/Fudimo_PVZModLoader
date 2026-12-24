#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class PerfInfo
{
public:
	const char* mPerfName;	// +0x0
	unsigned char mReserved4[0x4];
	__int64 mStartTime;	// +0x8
	__int64 mDuration;	// +0x10
	double mMillisecondDuration;	// +0x18
	double mLongestCall;	// +0x20
	int mStartCount;	// +0x28
	int mCallCount;	// +0x2C

};
}

namespace Sexy
{
class PerfTimer
{
public:
	UnknownClass<0x8> mStart;	// +0x0
	double mDuration;	// +0x8
	bool mRunning;	// +0x10
	unsigned char mReserved11[0x7];

	PerfTimer();  // 0x5A9230
	void CalcDuration();  // 0x5A9240
	void Start();  // 0x5A9290
	static void Stop();  // 0x5A92A0
	double GetDuration();  // 0x5A92C0
	int GetCPUSpeed();  // 0x5A92E0
};
}

namespace Sexy
{
class SexyAutoPerf
{
public:
	const char* mName;	// +0x0
	bool mIsStarted;	// +0x4

};
}

namespace Sexy
{
class SexyPerf
{
public:
	unsigned char mReserved0[0x1];

	static bool IsPerfOn();  // 0x5A9540
	static void BeginPerf();  // 0x5A9550
	static void EndPerf();  // 0x5A95B0
	static std_string_PVZ GetResults();  // 0x5A96B0
};
}

int CalcCPUSpeed();  // 0x5A9150

void CollatePerfRecords();  // 0x5A9480
