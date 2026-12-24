#pragma once
#include "../PVZForward.h"

class DataReader
{
public:
	FILE* mFile;	// +0x4
	char* mData;	// +0x8
	unsigned long mDataLen;	// +0xC
	unsigned long mDataPos;	// +0x10
	bool mOwnData;	// +0x14

	virtual ~DataReader();  // 0x441B80
	void ReadBytes(void* theMem, unsigned long theNumBytes);  // 0x441BE0
	void ReadString(std_string_PVZ& theStr);  // 0x441C90
};

class DataReaderException
{
public:
	unsigned char mReserved4[0x8];

	DataReaderException(const DataReaderException& __that);  // 0x441BC0
	virtual ~DataReaderException();  // 0x441B10
};

class DataSync
{
public:
	DataReader* mReader;	// +0x4
	DataWriter* mWriter;	// +0x8
	int mVersion;	// +0xC
	UnknownClass<0xC> mPointerToIntMap;	// +0x10
	UnknownClass<0xC> mIntToPointerMap;	// +0x1C
	UnknownClass<0xC> mPointerSyncList;	// +0x28
	int mCurPointerIndex;	// +0x34

	DataSync(DataReader& theReader);  // 0x441E70
	DataSync(DataWriter& theWriter);  // 0x441F10
	virtual ~DataSync();  // 0x441FB0
	void ResetPointerTable();  // 0x442020
};

class DataWriter
{
public:
	FILE* mFile;	// +0x4
	char* mData;	// +0x8
	unsigned long mDataLen;	// +0xC
	unsigned long mCapacity;	// +0x10

	virtual ~DataWriter();  // 0x4436F0
	void EnsureCapacity(unsigned long theNumBytes);  // 0x443730
	void WriteLong(unsigned long theLong);  // 0x443770
	void WriteShort(unsigned short theShort);  // 0x4437C0
	void WriteString(const std_string_PVZ& theStr);  // 0x443810
};
