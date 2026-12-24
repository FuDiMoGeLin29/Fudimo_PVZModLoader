#include "Font.h"

static_assert(sizeof(Sexy::Font) == 0x14);

Sexy::Font::Font() : mAscent(0), mAscentPadding(0), mHeight(0), mLineSpacingOffset(0)
{
}
