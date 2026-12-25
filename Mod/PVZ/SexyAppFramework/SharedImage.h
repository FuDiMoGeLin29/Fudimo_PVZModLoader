#pragma once
#include "../PVZForward.h"
#include "Image.h"
#include <stdint.h>
#include "../UnknownClass.h"

namespace Sexy
{
	class Image;
	class DDImage;
	class MemoryImage;

	class SharedImage
	{
	public:
		DDImage* mImage;
		int						mRefCount;

		//SharedImage();

public:
	SharedImage();  // 0x59A880
};

	typedef UnknownClass<0xC> SharedImageMap;

	class SharedImageRef
	{
	public:
		Sexy::SharedImage* mSharedImage; // 0x0
		Sexy::MemoryImage* mUnsharedImage; // 0x4
		bool mOwnsUnshared; // 0x8
	public:
		SharedImageRef();
		SharedImageRef(const SharedImageRef& theSharedImageRef);  // 0x59A890
		SharedImageRef(SharedImage* theSharedImage);
		~SharedImageRef();

		void Release();  // 0x59A8D0
		SharedImageRef& operator=(const SharedImageRef& theSharedImageRef);
		SharedImageRef& operator=(SharedImage* theSharedImage);
		SharedImageRef& operator=(MemoryImage* theUnsharedImage);
		SharedImageRef& operator=(decltype(nullptr));
		operator Image*();
		operator MemoryImage*();
		operator DDImage*();
		explicit operator bool() const;
	};
}
