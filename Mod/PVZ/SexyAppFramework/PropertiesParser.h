#pragma once
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class PropertiesParser
{
public:
	Sexy::SexyAppBase* mApp;	// +0x4
	Sexy::XMLParser* mXMLParser;	// +0x8
	std_string_PVZ mError;	// +0xC
	bool mHasFailed;	// +0x28

	PropertiesParser(Sexy::SexyAppBase* theApp);  // 0x5A7A10
	virtual ~PropertiesParser();  // 0x5A7BB0
	void Fail(const std_string_PVZ& theErrorText);  // 0x5A7A50
	bool ParseSingleElement(std_string_PVZ* aString);  // 0x5A7BE0
	bool ParseStringArray(PVZVector<std_string_PVZ>* theStringVector);  // 0x5A7DC0
	bool ParseProperties();  // 0x5A8140
	bool DoParseProperties();  // 0x5A8DA0
	bool ParsePropertiesBuffer(const Sexy::Buffer& theBuffer);  // 0x5A9060
	std_string_PVZ GetErrorText();  // 0x5A9120
};
}
