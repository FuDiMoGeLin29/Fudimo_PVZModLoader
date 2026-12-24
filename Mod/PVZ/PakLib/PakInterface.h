#pragma once
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

class PFILE
{
public:
	PakRecord* mRecord;	// +0x0
	int mPos;	// +0x4
	FILE* mFP;	// +0x8

};

class PFindData
{
public:
	void* mWHandle;	// +0x0
	std_string_PVZ mLastFind;	// +0x4
	std_string_PVZ mFindCriteria;	// +0x20

};

class PakCollection
{
public:
	void* mFileHandle;	// +0x0
	void* mMappingHandle;	// +0x4
	void* mDataPtr;	// +0x8

};

class PakInterfaceBase
{
public:

	virtual PFILE* FOpen(const char* theFileName, const char* theAccess) = 0;
	virtual PFILE* FOpen(const wchar_t* theFileName, const wchar_t* theAccess);  // 0x5D7AF0
	virtual int FClose(PFILE* theFile) = 0;
	virtual int FSeek(PFILE* theFile, int theOffset, int theOrigin) = 0;
	virtual int FTell(PFILE* theFile) = 0;
	virtual unsigned int FRead(void* thePtr, int theElemSize, int theCount, PFILE* theFile) = 0;
	virtual int FGetC(PFILE* theFile) = 0;
	virtual int UnGetC(int theChar, PFILE* theFile) = 0;
	virtual char* FGetS(char* theArg1, int theArg2, PFILE* theArg3) = 0;
	virtual wchar_t* FGetS(wchar_t* theArg1, int theArg2, PFILE* theArg3);  // vftable + 0x20
	virtual int FEof(PFILE* theFile) = 0;
	virtual void* FindFirstFileA(const char* theArg1, WIN32_FIND_DATAA* theArg2) = 0;
	virtual int FindNextFileA(void* theArg1, WIN32_FIND_DATAA* theArg2) = 0;
	virtual int FindClose(void* hFindFile) = 0;
};

class PakRecord
{
public:
	PakCollection* mCollection;	// +0x0
	std_string_PVZ mFileName;	// +0x4
	UnknownClass<0x8> mFileTime;	// +0x20
	int mStartPos;	// +0x28
	int mSize;	// +0x2C

};

PakInterfaceBase* GetPakPtr();  // 0x5D7B10

void FixFileName(const char* theFileName, char* theUpperName);  // 0x5D84D0

class PakInterface : public PakInterfaceBase
{
public:
	static bool AddPakFile(const std_string_PVZ& theFileName);
	virtual PFILE* FOpen(const char* theFileName, const char* theAccess) override;  // 0x5D85C0
	virtual int FClose(PFILE* theFile) override;  // 0x5D8780
	virtual int FSeek(PFILE* theFile, int theOffset, int theOrigin) override;  // 0x5D87B0
	virtual int FTell(PFILE* theFile) override;  // 0x5D8830
	virtual unsigned int FRead(void* thePtr, int theElemSize, int theCount, PFILE* theFile) override;  // 0x5D8850
	virtual int FGetC(PFILE* theFile) override;  // 0x5D88D0
	virtual int UnGetC(int theChar, PFILE* theFile) override;  // 0x5D8930
	virtual char* FGetS(char* theArg1, int theArg2, PFILE* theArg3) override;  // 0x5D8970
	virtual int FEof(PFILE* theFile) override;  // 0x5D8A00
	virtual void* FindFirstFileA(const char* theArg1, WIN32_FIND_DATAA* theArg2) override;  // 0x5D8D10
	virtual int FindNextFileA(void* theArg1, WIN32_FIND_DATAA* theArg2) override;  // 0x5D8E50
	virtual int FindClose(void* hFindFile) override;  // 0x5D8EB0
	bool PFindNext(PFindData* theFindData, WIN32_FIND_DATAA* lpFindFileData);  // 0x5D8A30
};