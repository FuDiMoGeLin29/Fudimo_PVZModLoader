#pragma once
#include "EncodingParser.h"
#include "../PVZForward.h"
#include "../std_string_PVZ.h"
#include "../std_wstring_PVZ.h"

namespace Sexy
{
class DataElement
{
public:
	bool mIsList;	// +0x4

	DataElement();  // 0x5B8510
	virtual ~DataElement();  // 0x5B8540
	virtual Sexy::DataElement* Duplicate() = 0;
};
}

namespace Sexy
{
class DescParser : public Sexy::EncodingParser
{
public:
	int mCmdSep;	// +0x20
	std_string_PVZ mError;	// +0x24
	int mCurrentLineNum;	// +0x40
	std_wstring_PVZ mCurrentLine;	// +0x44
	UnknownClass<0xC> mDefineMap;	// +0x60
	enum
	{
		CMDSEP_SEMICOLON = 1,
		CMDSEP_NO_INDENT = 2,
	};

	DescParser();  // 0x5B8B60
	virtual bool Error(const std_string_PVZ& theError);  // 0x5B8CD0
	virtual Sexy::DataElement* Dereference(const std_string_PVZ& theString);  // 0x5B8CF0
	virtual bool HandleCommand(const Sexy::ListDataElement& theParams) = 0;
	virtual bool LoadDescriptor(const std_string_PVZ& theFileName);  // 0x5BA3C0
	virtual ~DescParser();  // 0x5B8C20
	static bool IsImmediate(const std_string_PVZ& theString);  // 0x5B8DD0
	static std_string_PVZ Unquote(const std_string_PVZ& theQuotedString);  // 0x5B8E40
	bool GetValues(Sexy::ListDataElement* theSource, Sexy::ListDataElement* theValues);  // 0x5B9030
	static std_string_PVZ DataElementToString(Sexy::DataElement* theDataElement, bool enclose);  // 0x5B9460
	bool DataToString(Sexy::DataElement* theSource, std_string_PVZ* theString);  // 0x5B96C0
	bool DataToInt(Sexy::DataElement* theSource, int* theInt);  // 0x5B9800
	bool DataToStringVector(Sexy::DataElement* theSource, PVZVector<std_string_PVZ>* theStringVector);  // 0x5B98F0
	bool DataToList(Sexy::DataElement* theSource, Sexy::ListDataElement* theValues);  // 0x5B9C00
	bool DataToIntVector(Sexy::DataElement* theSource, PVZVector<int>* theIntVector);  // 0x5B9C40
	bool DataToDoubleVector(Sexy::DataElement* theSource, PVZVector<double>* theDoubleVector);  // 0x5B9DB0
	bool ParseToList(const std_wstring_PVZ& theString, Sexy::ListDataElement* theList, bool expectedListEnd, int* theStringPos);  // 0x5B9F20
	bool ParseDescriptorLine(const std_wstring_PVZ& theDescriptorLine);  // 0x5BA2A0
};
}

namespace Sexy
{
class ListDataElement : public Sexy::DataElement
{
public:
	UnknownClass<0x10> mElementVector;	// +0x8

	ListDataElement();  // 0x5B87B0
	ListDataElement(const ListDataElement& theListDataElement);  // 0x5B88E0
	ListDataElement& operator=(const ListDataElement& theListDataElement);  // 0x5B89A0
	virtual ~ListDataElement();  // 0x5B8820
	virtual Sexy::DataElement* Duplicate() override;  // 0x5B8AF0
};
}

namespace Sexy
{
class SingleDataElement : public Sexy::DataElement
{
public:
	std_wstring_PVZ mString;	// +0x8
	Sexy::DataElement* mValue;	// +0x24

	SingleDataElement();  // 0x5B8550
	SingleDataElement(const std_string_PVZ& theString);  // 0x5B85A0
	SingleDataElement(const Sexy::SingleDataElement& __that);  // 0x5B8730
	virtual ~SingleDataElement();  // 0x5B8620
	virtual Sexy::DataElement* Duplicate() override;  // 0x5B86B0
};
}
