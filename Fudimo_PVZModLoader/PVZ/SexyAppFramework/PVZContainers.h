#pragma once
#include "../UnknownClass.h"

// VC8 containers in the 32-bit game. Borrowed storage only.
// Keep allocation and destruction in the game runtime.
template<class T> class PVZVector : public UnknownClass<0x10> {};
template<class T> class PVZList : public UnknownClass<0xC>
{
public:
	class Iterator;
};
class PVZResourceMap : public UnknownClass<0xC> {};
