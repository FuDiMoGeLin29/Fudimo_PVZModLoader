#pragma once
#include "../PVZForward.h"

class ProfileMgr
{
public:
	UnknownClass<0xC> mProfileMap;	// +0x4
	unsigned long mNextProfileId;	// +0x10
	unsigned long mNextProfileUseSeq;	// +0x14

	ProfileMgr();  // 0x46A6E0
	virtual ~ProfileMgr();
	PlayerInfo* GetAnyProfile();  // 0x46A7C0
	void Clear();  // 0x46A7F0
	void SyncState(DataSync& theSync);  // 0x46A830
	void Load();  // 0x46ABC0
	void Save();  // 0x46AD80
	bool DeleteProfile(const std_string_PVZ& theName);  // 0x46AF70
	bool RenameProfile(const std_string_PVZ& theOldName, const std_string_PVZ& theNewName);  // 0x46AFF0
	void DeleteOldestProfile();  // 0x46B1C0
	PlayerInfo* GetProfile(const std_string_PVZ& theName);  // 0x46B290
	PlayerInfo* AddProfile(const std_string_PVZ& theName);  // 0x46B310
};
