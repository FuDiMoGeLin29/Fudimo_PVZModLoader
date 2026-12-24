#pragma once
#include "EncodingParser.h"
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class XMLElement
{
public:
	int mType;	// +0x0
	std_string_PVZ mSection;	// +0x4
	std_string_PVZ mValue;	// +0x20
	std_string_PVZ mValueEncoded;	// +0x3C
	std_string_PVZ mInstruction;	// +0x58
	UnknownClass<0xC> mAttributes;	// +0x74
	UnknownClass<0xC> mAttributesEncoded;	// +0x80
	UnknownClass<0xC> mAttributeIteratorList;	// +0x8C
	UnknownClass<0xC> mAttributeEncodedIteratorList;	// +0x98
	enum
	{
		TYPE_NONE = 0,
		TYPE_START = 1,
		TYPE_END = 2,
		TYPE_ELEMENT = 3,
		TYPE_INSTRUCTION = 4,
		TYPE_COMMENT = 5,
	};

	XMLElement();  // 0x4439F0
	~XMLElement();  // 0x443AE0
};
}

namespace Sexy
{
class XMLParam
{
public:
	std_string_PVZ mKey;	// +0x0
	std_string_PVZ mValue;	// +0x1C

};
}

namespace Sexy
{
class XMLParser : public Sexy::EncodingParser
{
public:
	std_string_PVZ mFileName;	// +0x20
	std_string_PVZ mErrorText;	// +0x3C
	int mLineNum;	// +0x58
	bool mHasFailed;	// +0x5C
	bool mAllowComments;	// +0x5D
	std_string_PVZ mSection;	// +0x60

	XMLParser();  // 0x5A18A0
	virtual bool NextElement(Sexy::XMLElement* theArg1);  // 0x5A1D60
	virtual ~XMLParser();  // 0x5A1900
	virtual bool OpenFile(const std_string_PVZ& theFileName) override;  // 0x5A1C80
	virtual void SetStringSource(const std_wstring_PVZ& theString) override;  // 0x5A35E0
	void Fail(const std_string_PVZ& theErrorText);  // 0x5A1980
	void Init();  // 0x5A19A0
	static bool AddAttribute(Sexy::XMLElement* theElement, const std_string_PVZ& theAttributeKey, const std_string_PVZ& theAttributeValue);  // 0x5A19D0
	static bool AddAttributeEncoded(Sexy::XMLElement* theElement, const std_string_PVZ& theAttributeKey, const std_string_PVZ& theAttributeValue);  // 0x5A1B20
	bool HasFailed();  // 0x5A3560
	std_string_PVZ GetErrorText();  // 0x5A3570
	int GetCurrentLineNum();  // 0x5A35A0
	std_string_PVZ GetFileName();  // 0x5A35B0
};
}

PakInterfaceBase* GetPakPtr_XMLParser();  // 0x5A1640

PFILE* p_fopen_XMLParser(const char* theFileName);  // 0x5A16E0

int p_fclose_XMLParser(PFILE* theFile);  // 0x5A1740

int p_fseek_XMLParser(PFILE* theFile, int theOrigin);  // 0x5A1780

int p_ftell_XMLParser(PFILE* theFile);  // 0x5A17B0

int p_fread_XMLParser(void* thePtr, int theCount, PFILE* theFile);  // 0x5A17E0

int p_fgetc_XMLParser(PFILE* theFile);  // 0x5A1810

int p_feof_XMLParser(PFILE* theFile);  // 0x5A1870

int p_unget_XMLParser(int theChar, PFILE* theFile);  // 0x5A1840
