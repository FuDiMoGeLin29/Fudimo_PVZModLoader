#include "Buffer.h"

const unsigned char* Sexy::Buffer::GetDataPtr() const
{
    uintptr_t func = 0x5D6990;
    const unsigned char* result;
    _asm
    {
        mov esi, this;
        call func;
        mov result, eax;
    }
    return result;
}

int Sexy::Buffer::GetBitsRequired(int theNum, bool isSigned)
{
	unsigned int aValue = theNum < 0 ? ~theNum : theNum;
	int aBits = isSigned ? 1 : 0;
	while (aValue)
	{
		++aBits;
		aValue >>= 1;
	}
	return aBits;
}

int Sexy::Buffer::GetDataLenBits() const
{
	return mDataBitSize;
}

bool Sexy::Buffer::PastEnd() const
{
	return mReadBitPos > mDataBitSize;
}
