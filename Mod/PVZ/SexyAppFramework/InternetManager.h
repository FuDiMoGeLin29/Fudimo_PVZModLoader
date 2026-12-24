#pragma once
#include "HTTPTransfer.h"
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
enum AdType
{
	AdType_None,
	AdType_Popup,
	AdType_MoreGames,
};
}

namespace Sexy
{
class AdInstance
{
public:
	Sexy::AdType mType;	// +0x0
	int mWidth;	// +0x4
	int mHeight;	// +0x8
	UnknownClass<0xC> mResourceList;	// +0xC
	bool mHasAllResources;	// +0x18
	bool mIsNew;	// +0x19
	bool mRemove;	// +0x1A
	bool mJustDownloaded;	// +0x1B
	std_string_PVZ mClickURL;	// +0x1C
	std_string_PVZ mInstanceName;	// +0x38

	~AdInstance();  // 0x5AA770
};
}

namespace Sexy
{
class InternetManager
{
public:
	int mNumMoreGamesAds;	// +0x4
	Sexy::HTTPTransfer mVersionCheckTransfer;	// +0x8
	Sexy::HTTPTransfer mFileTransfers[4];	// +0x108
	bool mParsed;	// +0x508
	bool mIsUpToDate;	// +0x509
	bool mDoingTransfers;	// +0x50A
	std_string_PVZ mUpdateURL;	// +0x50C
	UnknownClass<0xC> mAdInstanceList;	// +0x528
	UnknownClass<0xC> mOldAdInstanceList;	// +0x534
	UnknownClass<0xC> mPendingResourceList;	// +0x540

	InternetManager();  // 0x5A9BD0
	virtual void ParseAdLine(const std_string_PVZ& theAdLine, bool isJustDownloaded);  // 0x5AA100
	virtual ~InternetManager();  // 0x5A9CD0
	void Init();  // 0x5A9DD0
	bool ConfirmParsed();  // 0x5A9E80
	void EnsureSufficientMoreGamesAds();  // 0x5AA7D0
	bool LoadAdList();  // 0x5AAD70
	static void GenAdLine(Sexy::AdInstance& theAdInstance, std_string_PVZ& theAdLine);  // 0x5AAEB0
	bool SaveAdList();  // 0x5AB080
	void Update();  // 0x5AB200
	std_string_PVZ GetUpdateURL();  // 0x5AB5A0
	static void CheckAdResources(Sexy::AdInstance& theAdInstance);  // 0x5AB600
	void CheckAdResources();  // 0x5AB660
	bool HasNewAds();  // 0x5AB6B0
	void TryShowAd();  // 0x5AB710
};
}
