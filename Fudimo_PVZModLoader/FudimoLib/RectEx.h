#pragma once
#include "../PVZ/SexyAppFramework/Rect.h"
#include "../PVZ/SexyAppFramework/SexyVector.h"

namespace Fudimo
{
	class RectEx :
		public Sexy::Rect
	{
		// Round odd extents away from zero without converting large pixel coordinates to float.
		static int Half(int value) { return value / 2 + value % 2; }

	public:
		/*RectEx(Sexy::Rect& theRect)
		{
			mX = theRect.mX;
			mY = theRect.mY;
			mWidth = theRect.mWidth;
			mHeight = theRect.mHeight;
		}*/
		RectEx(Sexy::Rect theRect)
		{
			mX = theRect.mX;
			mY = theRect.mY;
			mWidth = theRect.mWidth;
			mHeight = theRect.mHeight;
		}
		operator Sexy::Rect()
		{
			return *this;
		}

		Sexy::Point getCenter() const
		{
			return Sexy::Point(this->mX + Half(mWidth), this->mY + Half(mHeight));
		}

		Sexy::Point getTopCenter() const
		{
			return Sexy::Point(this->mX + Half(mWidth), this->mY);
		}

		Sexy::Point getBottomCenter() const
		{
			return Sexy::Point(this->mX + Half(mWidth), this->mY + this->mHeight);
		}

		Sexy::Point getLeftCenter() const
		{
			return Sexy::Point(this->mX, this->mY + Half(mHeight));
		}

		Sexy::Point getRightCenter() const
		{
			return Sexy::Point(this->mX + this->mWidth, this->mY + Half(mHeight));
		}

		Sexy::Point getTopLeft() const
		{
			return Sexy::Point(this->mX, this->mY);
		}

		Sexy::Point getTopRight() const
		{
			return Sexy::Point(this->mX + this->mWidth, this->mY);
		}

		Sexy::Point getBottomLeft() const
		{
			return Sexy::Point(this->mX, this->mY + this->mHeight);
		}

		Sexy::Point getBottomRight() const
		{
			return Sexy::Point(this->mX + this->mWidth, this->mY + this->mHeight);
		}
	};
}