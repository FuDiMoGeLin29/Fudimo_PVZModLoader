#include "SharedImage.h"

Sexy::SharedImageRef::SharedImageRef()
{
	uintptr_t func = 0x59A8B0;
	_asm
	{
		mov eax, this;
		call func;
	}
}

Sexy::SharedImageRef::~SharedImageRef()
{
	uintptr_t func = 0x59A8C0;
	_asm
	{
		mov esi, this;
		call func;
	}
}

Sexy::SharedImageRef::SharedImageRef(SharedImage* theSharedImage) : SharedImageRef()
{
	if (theSharedImage)
		*this = theSharedImage;
}

Sexy::SharedImageRef& Sexy::SharedImageRef::operator=(const SharedImageRef& theSharedImageRef)
{
	if (this == &theSharedImageRef)
		return *this;

	uintptr_t func = 0x59A920;
	_asm
	{
		push theSharedImageRef;
		mov eax, this;
		call func;
	}
	return *this;
}

Sexy::SharedImageRef& Sexy::SharedImageRef::operator=(SharedImage* theSharedImage)
{
	// The original entry unconditionally increments the pointed-to reference count.
	if (!theSharedImage)
		return *this = nullptr;

	uintptr_t func = 0x59A940;
	_asm
	{
		mov edi, theSharedImage;
		mov eax, this;
		call func;
	}
	return *this;
}

Sexy::SharedImageRef& Sexy::SharedImageRef::operator=(MemoryImage* theUnsharedImage)
{
	if (theUnsharedImage && mUnsharedImage == theUnsharedImage)
		return *this;

	uintptr_t func = 0x59A960;
	_asm
	{
		push theUnsharedImage;
		mov eax, this;
		call func;
	}
	return *this;
}

Sexy::SharedImageRef& Sexy::SharedImageRef::operator=(decltype(nullptr))
{
	Release();
	mOwnsUnshared = false;
	return *this;
}

Sexy::SharedImageRef::operator Sexy::Image*()
{
	uintptr_t func = 0x59A980;
	Image* result;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

Sexy::SharedImageRef::operator Sexy::MemoryImage*()
{
	uintptr_t func = 0x59A990;
	MemoryImage* result;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

Sexy::SharedImageRef::operator Sexy::DDImage*()
{
	uintptr_t func = 0x59A9A0;
	DDImage* result;
	_asm
	{
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

Sexy::SharedImageRef::operator bool() const
{
	return mUnsharedImage || (mSharedImage && mSharedImage->mImage);
}
