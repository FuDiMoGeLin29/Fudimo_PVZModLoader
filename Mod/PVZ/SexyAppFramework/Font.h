#pragma once
#include "Common.h"
#include "Color.h"
#include "Rect.h"

namespace Sexy
{
	class Graphics;

	class Font
	{
	public:
		int mAscent;
		int mAscentPadding;
		int mHeight;
		int mLineSpacingOffset;

		Font();
		Font(const Font& theFont) = default;
		virtual ~Font();

		virtual int				GetAscent();
		virtual int				GetAscentPadding();
		virtual int				GetDescent();
		virtual int				GetHeight();
		virtual int				GetLineSpacingOffset();
		virtual int				GetLineSpacing();
		virtual int				StringWidth(const SexyString& theString);
		virtual int				CharWidth(SexyChar theChar);
		virtual int				CharWidthKern(SexyChar theChar, SexyChar thePrevChar);

		virtual void			DrawString(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect& theClipRect);

		virtual Font*			Duplicate() = 0;
	};
}
