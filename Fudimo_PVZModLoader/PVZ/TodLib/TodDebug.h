#pragma once
#include "../PVZForward.h"
#include "../SexyAppFramework/PerfTimer.h"
#include "StackWalk.h"
//
//#ifdef _DEBUG
//
//#define TOD_ASSERT(condition, ...) {										\
//		if (!bool(condition))													\
//		{																		\
//			TodAssertFailed(""#condition, __FILE__, __LINE__, ##__VA_ARGS__);	\
//			if (IsDebuggerPresent())											\
//			{																	\
//				__debugbreak();													\
//			}																	\
//			TodTraceMemory();													\
//		}																		\
//	}
//
//#else
//
//#define TOD_ASSERT(condition, ...)
//
//#endif

#define TOD_ASSERT(condition, ...)

class HesitationBuffer
{
public:
	int mCurrentPos;	// +0x0
	unsigned char mReserved4[0x4];
	Sexy::PerfTimer mTimer;	// +0x8
	int mLastTrace;	// +0x20
	int mIndent;	// +0x24
	bool mRecording;	// +0x28
	char mText[262144];	// +0x29
	unsigned char mReserved40029[0x7];

};

class TodHesitationBracket
{
public:
	char mMessage[256];	// +0x0
	int mBracketStartTime;	// +0x100

};

class TodMemoryAppData
{
public:
	bool mInitialized;	// +0x0
	UnknownClass<0x18> mCriticalSection;	// +0x4
	TodMemoryTrace* mTraceHead;	// +0x1C

};

class TodMemoryTrace
{
public:
	TodMemoryTrace* mNext;	// +0x0
	TodMemoryTrace* mPrev;	// +0x4
	StackWalkMiniStack mMiniStack;	// +0x8
	int mBytes;	// +0x3C

};

void TodErrorMessageBox(const char* theMessage);  // 0x514EA0
