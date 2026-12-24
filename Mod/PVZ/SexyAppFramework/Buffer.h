#pragma once
#include "../PVZForward.h"
#ifndef __BUFFER_H__
#define __BUFFER_H__

#include <string>
#include "Common.h"
#include <stdint.h>
#include "../UnknownClass.h"

namespace Sexy
{

//typedef std::vector<uchar> ByteVector;
	typedef UnknownClass<0x10> ByteVector;

class Buffer
{
public:
	ByteVector				mData;
	int						mDataBitSize;
	mutable int				mReadBitPos;
	mutable int				mWriteBitPos;	

public:
	//Buffer();
	//virtual ~Buffer();
	//		
	//void					SeekFront() const;
	//void					Clear();

	//void					FromWebString(const std::string& theString);
	//void					WriteByte(uchar theByte);
	//void					WriteNumBits(int theNum, int theBits);
	//static int				GetBitsRequired(int theNum, bool isSigned);
	//void					WriteBoolean(bool theBool);
	//void					WriteShort(short theShort);
	//void					WriteLong(long theLong);
	//void					WriteString(const std::string& theString);
	//void					WriteUTF8String(const std::wstring& theString);
	//void					WriteLine(const std::string& theString);	
	//void					WriteBuffer(const ByteVector& theBuffer);
	//void					WriteBytes(const uchar* theByte, int theCount);
	//void					SetData(const ByteVector& theBuffer);
	//void					SetData(uchar* thePtr, int theCount);

	//std::string				ToWebString() const;
	//std::wstring			UTF8ToWideString() const;
	//uchar					ReadByte() const;
	//int						ReadNumBits(int theBits, bool isSigned) const;
	//bool					ReadBoolean() const;
	//short					ReadShort() const;
	//long					ReadLong() const;
	//std::string				ReadString() const;	
	//std::wstring			ReadUTF8String() const;
	//std::string				ReadLine() const;
	//void					ReadBytes(uchar* theData, int theLen) const;
	//void					ReadBuffer(ByteVector* theByteVector) const;

	const unsigned char*			GetDataPtr() const;
	//int						GetDataLen() const;	
	//int						GetDataLenBits() const;
	//ulong					GetCRC32(ulong theSeed = 0) const;

	//bool					AtEnd() const;
	//bool					PastEnd() const;

public:
	Buffer();  // 0x5D60A0
	virtual ~Buffer();  // 0x5D60C0
	std_wstring_PVZ UTF8ToWideString();  // 0x5D60F0
	void SeekFront();  // 0x5D61E0
	void Clear();  // 0x5D61F0
	void WriteByte(unsigned char theByte);  // 0x5D6240
	void WriteNumBits(int theNum, int theBits);  // 0x5D62E0
	void WriteBoolean(bool theBool);  // 0x5D63E0
	void WriteShort(short theShort);  // 0x5D6400
	void WriteLong(long theLong);  // 0x5D6420
	void WriteString(const std_string_PVZ& theString);  // 0x5D6450
	void WriteLine(const std_string_PVZ& theString);  // 0x5D64A0
	void WriteBytes(const unsigned char* theBytes, int theCount);  // 0x5D6530
	void SetData(unsigned char* thePtr, int theCount);  // 0x5D6560
	unsigned char ReadByte();  // 0x5D6600
	int ReadNumBits(int theBits, bool isSigned);  // 0x5D66E0
	bool ReadBoolean();  // 0x5D67C0
	short ReadShort();  // 0x5D67D0
	long ReadLong();  // 0x5D6800
	std_string_PVZ ReadString();  // 0x5D6840
	std_string_PVZ ReadLine();  // 0x5D68D0
	void ReadBytes(unsigned char* theData, int theLen);  // 0x5D6960
	int GetDataLen();  // 0x5D69C0
	bool AtEnd();  // 0x5D69D0
};

}

#endif //__BUFFER_H__