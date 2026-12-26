#pragma once
#include "../../ModInterface/Internal/PVZArray.h"
#include "DSoundInstance.h"
#include "../PVZForward.h"
#include "SoundManager.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class DSoundManager : public Sexy::SoundManager
{
public:
	PVZArray::List<PVZArray::Member::SourceSounds, void*, 256> mSourceSounds;	// +0x4
	PVZArray::List<PVZArray::Member::SourceFileNames, std_string_PVZ, 256> mSourceFileNames;	// +0x404
	void* mPrimaryBuffer;	// +0x2004
	PVZArray::List<PVZArray::Member::SourceDataSizes, unsigned long, 256> mSourceDataSizes;	// +0x2008
	PVZArray::List<PVZArray::Member::BaseVolumes, double, 256> mBaseVolumes;	// +0x2408
	PVZArray::List<PVZArray::Member::BasePans, int, 256> mBasePans;	// +0x2C08
	Sexy::DSoundInstance* mPlayingSounds[32];	// +0x3008
	double mMasterVolume;	// +0x3088
	unsigned long mLastReleaseTick;	// +0x3090
	void* mDirectSound;	// +0x3094
	bool mHaveFMod;	// +0x3098
	unsigned char mReserved3099[0x7];

	DSoundManager(HWND theHWnd, bool haveFMod);  // 0x5C5580
	virtual ~DSoundManager();  // 0x5C5860
	virtual bool Initialized() override;  // 0x5C59A0
	virtual int LoadSound(const std_string_PVZ& theFileName) override;  // 0x5C6B90
	virtual bool LoadSound(unsigned int theSfxId, const std_string_PVZ& theFileName) override;  // 0x5C6710
	virtual void ReleaseSound(unsigned int theSfxId) override;  // 0x5C6C20
	virtual void SetVolume(double theVolume) override;  // 0x5C59F0
	virtual bool SetBaseVolume(unsigned int theSfxID, double theBaseVolume) override;  // 0x5C6CD0
	virtual bool SetBasePan(unsigned int theSfxID, int theBasePan) override;  // 0x5C6CF0
	virtual Sexy::DSoundInstance* GetSoundInstance(unsigned int theSfxID) override;  // 0x5C7650
	virtual void ReleaseSounds() override;  // 0x5C77B0
	virtual void ReleaseChannels() override;  // 0x5C77E0
	virtual double GetMasterVolume() override;  // 0x5C7890
	virtual void SetMasterVolume(double theVolume) override;  // 0x5C79B0
	virtual void SetCooperativeWindow(HWND theHWnd, bool isWindowed) override;  // 0x5C7AF0
	virtual void StopAllSounds() override;  // 0x5C7850
	virtual int GetFreeSoundId() override;  // 0x5C6C70
	virtual int GetNumSounds() override;  // 0x5C6C90
	int FindFreeChannel();  // 0x5C5920
	static int VolumeToDB(double theVolume);  // 0x5C59B0
	bool LoadWAVSound(unsigned int theSfxId, const std_string_PVZ& theFileName);  // 0x5C5A30
	bool LoadFModSound(unsigned int theSfxId, const std_string_PVZ& theFileName);  // 0x5C5E80
	bool LoadOGGSound(unsigned int theSfxId, const std_string_PVZ& theFileName);  // 0x5C6110
	bool LoadAUSound(unsigned int theSfxId, const std_string_PVZ& theFileName);  // 0x5C62D0
	static bool GetTheFileTime(const std_string_PVZ& theDepFile, FILETIME* theFileTime);  // 0x5C6D10
	bool WriteWAV(int theSfxID, const std_string_PVZ& theFilename, const std_string_PVZ& theDepFile);  // 0x5C6D60
	bool WriteToSexyCache(int theSfxID, const std_string_PVZ& theFilePath);  // 0x5C70C0
	bool ReadFromSexyCache(int theSfxID, const std_string_PVZ& theFilePath);  // 0x5C73B0
	void ReleaseFreeChannels();  // 0x5C7810
};
}

PakInterfaceBase* GetPakPtr_DSoundManager();  // 0x5C5370

PFILE* p_fopen_DSoundManager(const char* theFileName);  // 0x5C5410

int p_fclose_DSoundManager(PFILE* theFile);  // 0x5C5470

int p_fseek_DSoundManager(PFILE* theFile, long theOffset, int theOrigin);  // 0x5C54B0

int p_ftell_DSoundManager(PFILE* theFile);  // 0x5C54E0

int p_fread_DSoundManager(void* thePtr, int theSize, int theCount, PFILE* theFile);  // 0x5C5510

int p_feof_DSoundManager(PFILE* theFile);  // 0x5C5550

int p_fseek64_wrap(PFILE* f, __int64 off, int whence);  // 0x5C60A0
