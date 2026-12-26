#include "TodStringFile.h"
#include "TodTextLayout.h"
#include "../SexyAppFramework/Font.h"
#include "../Lawn/Resources.h"
#include "../SexyAppFramework/ImageFont.h"
#include "../SexyAppFramework/TextWidget.h"
#include <climits>

#pragma comment(lib, "gdi32.lib")

using namespace Sexy;

// These adapters need the original font's virtual dispatch, including Mod overrides.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4996)
#endif
// In the localized bitmap renderer the three small UI fonts allocate a
// surface only 11-16 pixels high for an 18-pixel Chinese glyph. Use the
// game's larger UI font for those exact resources, including measurement.
// FreeType and user-supplied fonts keep their own glyphs and metrics.
Font* TodText::ResolveFont(Font* theFont)
{
	if (!theFont || theFont->GetHeight() >= 18 || theFont == FONT_BRIANNETOD16) return theFont;
	if (theFont != FONT_BRIANNETOD12 && theFont != GetFontById(FONT_TINYBOLD_ID) &&
		theFont != GetFontById(FONT_PICO129_ID)) return theFont;
	if (!FONT_BRIANNETOD16 || FONT_BRIANNETOD16->GetHeight() < 18) return theFont;
	int w = theFont->StringWidth("W");
	return (w == 6 || w == 7) && theFont->StringWidth("i") == w ? FONT_BRIANNETOD16 : theFont;
}

namespace
{
	bool LimitTextRange(int& theOffset, int& theLength, int theMaxChars)
	{
		theOffset = (std::max)(0, theOffset);
		if (theMaxChars < 0) return true;
		if (theOffset >= theMaxChars) return false;
		if (theLength < 0 || theLength > theMaxChars - theOffset) theLength = theMaxChars - theOffset;
		return true;
	}

	int ToInt(long long theValue)
	{
		return (int)(std::max)((long long)INT_MIN, (std::min)((long long)INT_MAX, theValue));
	}

	int Alignment(DrawStringJustification theJustification)
	{
		switch (theJustification)
		{
		case DS_ALIGN_CENTER:
		case DS_ALIGN_CENTER_VERTICAL_MIDDLE: return 0;
		case DS_ALIGN_RIGHT:
		case DS_ALIGN_RIGHT_VERTICAL_MIDDLE: return 1;
		default: return -1;
		}
	}

	int AlignedX(int x, int theWidth, int theTextWidth, int theJustification)
	{
		long long aSpare = (long long)theWidth - theTextWidth;
		if (theJustification == 0) return ToInt(x + aSpare / 2);
		if (theJustification == 1) return ToInt(x + aSpare);
		return x;
	}

	// The localized 1051 bitmap path sizes a temporary surface by byte count.
	// Its padding is invisible and must never affect alignment or hit testing.
	class TextFont
	{
	public:
		Font* mFont;
		int mByteWidth;

		explicit TextFont(Font* theFont) : mFont(TodText::ResolveFont(theFont)), mByteWidth(0)
		{
			int w = mFont->StringWidth("W");
			if (w > 0 && w == mFont->StringWidth("i") && w < mFont->CharWidth('W') &&
				mFont->StringWidth("WW") == 2LL * w)
				mByteWidth = w;
		}

		int Width(const SexyString& theString) const
		{
			if (!theString._Mysize) return 0;
			if (mByteWidth)
			{
				// The Chinese 1051 ImageFont sends TextOutA to a compatible DC
				// with its stock system font. Its advertised fixed width is only
				// the allocation unit. Include room for bold and shadow pixels.
				HDC dc = CreateCompatibleDC(nullptr);
				if (dc)
				{
					SIZE size = {};
					BOOL ok = GetTextExtentPoint32A(dc, theString.c_str(), theString._Mysize, &size);
					DeleteDC(dc);
					if (ok) return ToInt((long long)size.cx + 2);
				}
			}
			return (std::max)(0, mFont->StringWidth(theString));
		}

		SexyString Padded(const SexyString& s) const
		{
			return TodText::PadBitmapLine(s.c_str(), mByteWidth, Width(s)).c_str();
		}

		void Draw(Graphics* g, int x, int y, const SexyString& s, const Color& theColor, const Rect& theClip) const
		{
			if (!g || !*s.c_str()) return;
			Rect aClip = g->mClipRect.Intersection(theClip);
			if (aClip.mWidth <= 0 || aClip.mHeight <= 0) return;
			if (mByteWidth)
				mFont->DrawString(g, x, y, Padded(s), theColor, aClip);
			else
				mFont->DrawString(g, x, y, s, theColor, aClip);
		}
	};

#ifdef _MSC_VER
#pragma warning(pop)
#endif

	struct TextRun
	{
		size_t mStart;
		TextFont mFont;
		Color mColor;
		int mSpacingOffset;
	};

	struct Line
	{
		size_t mStart, mEnd;
		int mWidth, mAscent, mDescent, mSpacing;
	};

	bool ReadColor(const std::string& s, size_t i, const Color& theOriginal, Color& theColor)
	{
		if (s.size() - i < 8 || s[i + 7] != '^') return false;
		if (s.compare(i + 1, 6, "oldclr") == 0)
		{
			theColor = theOriginal;
			return true;
		}
		int rgb = 0;
		for (size_t j = i + 1; j < i + 7; ++j)
		{
			char c = s[j];
			rgb *= 16;
			if (c >= '0' && c <= '9') rgb += c - '0';
			else if (c >= 'a' && c <= 'f') rgb += c - 'a' + 10;
			else if (c >= 'A' && c <= 'F') rgb += c - 'A' + 10;
			else return false;
		}
		theColor = Color(rgb, theColor.mAlpha);
		return true;
	}

	// One stream of printable bytes and style changes for both measuring and
	// drawing. A line break never resets a color, a font or the current format.
	class TextLayout
	{
		std::string mText;
		std::vector<TextRun> mRuns;
		UINT mCodePage = GetACP();

		void Style(Font* theFont, const Color& theColor, int theSpacing)
		{
			if (!mRuns.empty() && mRuns.back().mStart == mText.size()) mRuns.pop_back();
			mRuns.push_back({ mText.size(), TextFont(theFont), theColor, theSpacing });
		}

		template<class Visitor>
		void Visit(size_t i, size_t theEnd, Visitor visit) const
		{
			auto aRun = std::upper_bound(mRuns.begin(), mRuns.end(), i,
				[](size_t p, const TextRun& run) { return p < run.mStart; }) - 1;
			do
			{
				auto aNext = aRun + 1;
				size_t j = aNext == mRuns.end() ? theEnd : (std::min)(theEnd, aNext->mStart);
				visit(*aRun, i, j);
				i = j;
				aRun = aNext;
			}
			while (i < theEnd);
		}

	public:
		TextLayout(Font* theFont, const Color& theColor, int theSpacing = 0)
		{
			Style(theFont, theColor, theSpacing);
		}

		void ParseTod(const SexyString& theText, Font* theFont, const Color& theColor)
		{
			TodStringListFormat format = { "", &theFont, theColor, 0, 0 };
			ParseTod(TodStringTranslateFix(theText).c_str(), format);
		}

		void ParseTod(const std::string& s, TodStringListFormat& theFormat)
		{
			mText.reserve(s.size());
			for (size_t i = 0; i < s.size(); )
			{
				if (s[i] == '{')
				{
					size_t j = i + 1;
					while (j < s.size() && s[j] != '}' && s[j] != '{' && s[j] != '\r' && s[j] != '\n')
						j = TodText::Next(s, j, mCodePage);
					if (j < s.size() && s[j] == '}' && j > i + 1)
					{
						// 1051 always sets the spacing on a match (0x519858).
						// Preserve unregistered {names} in user-provided text.
						TodStringListFormat next = theFormat;
						next.mLineSpacingOffset = INT_MIN;
						TodWriteStringSetFormat(s.substr(i + 1, j - i - 1).c_str(), next);
						if (next.mLineSpacingOffset == INT_MIN)
							mText.append(s, i, j - i + 1);
						else
						{
							if (!next.mNewFont || !*next.mNewFont) next.mNewFont = theFormat.mNewFont;
							theFormat = next;
							Style(*next.mNewFont, next.mNewColor, next.mLineSpacingOffset);
						}
						i = j + 1;
						continue;
					}
				}
				if ((theFormat.mFormatFlags & (1u << TOD_FORMAT_IGNORE_NEWLINES)) &&
					(s[i] == ' ' || s[i] == '\r' || s[i] == '\n'))
				{
					if (mText.empty() || mText.back() != ' ') mText += ' ';
					++i;
					continue;
				}
				size_t j = TodText::Next(s, i, mCodePage);
				mText.append(s, i, j - i);
				i = j;
			}
		}

		void ParseGraphics(const std::string& s, bool theColored, const Color& theOriginal, bool theUseColors = true)
		{
			if (!theColored)
			{
				mText = s;
				return;
			}
			mText.reserve(s.size());
			Color aColor = mRuns.front().mColor;
			for (size_t i = 0; i < s.size(); )
			{
				if (s[i] == '^')
				{
					if (i + 1 < s.size() && s[i + 1] == '^')
					{
						mText += '^';
						i += 2;
						continue;
					}
					if (ReadColor(s, i, theOriginal, aColor))
					{
						if (theUseColors) Style(mRuns.back().mFont.mFont, aColor, 0);
						i += 8;
						continue;
					}
				}
				size_t j = TodText::Next(s, i, mCodePage);
				mText.append(s, i, j - i);
				i = j;
			}
		}

		Line Measure(size_t i, size_t j) const
		{
			Line aLine = { i, j, 0, 0, 0, 1 };
			Visit(i, j, [&](const TextRun& run, size_t a, size_t b)
			{
				Font* f = run.mFont.mFont;
				if (a != b)
					aLine.mWidth = ToInt((long long)aLine.mWidth + run.mFont.Width(mText.substr(a, b - a).c_str()));
				aLine.mAscent = (std::max)(aLine.mAscent, f->GetAscent() - f->GetAscentPadding());
				aLine.mDescent = (std::max)(aLine.mDescent, f->GetDescent());
				aLine.mSpacing = (std::max)(aLine.mSpacing, ToInt((long long)f->GetLineSpacing() + run.mSpacingOffset));
			});
			return aLine;
		}

		void Draw(Graphics* g, int x, int y, const Line& line) const
		{
			Visit(line.mStart, line.mEnd, [&](const TextRun& run, size_t a, size_t b)
			{
				if (a == b) return;
				SexyString s(mText.substr(a, b - a).c_str());
				run.mFont.Draw(g, x, y, s, run.mColor, g->mClipRect);
				if (b < line.mEnd) x = ToInt((long long)x + run.mFont.Width(s));
			});
		}

		int Write(Graphics* g, int x, int y, int theWidth, int theJustification) const
		{
			if (mText.empty()) return 0;
			auto aLine = Measure(0, mText.size());
			if (g) Draw(g, AlignedX(x, theWidth, aLine.mWidth, theJustification), y, aLine);
			return aLine.mWidth;
		}

		int Wrap(int theWidth, int theLineSpacing, std::vector<Line>* theLines) const
		{
			if (mText.empty() || theWidth <= 0) return 0;
			long long aTop = 0, aHeight = 0;
			TodText::ForLines(mText, theWidth,
				[&](size_t i, size_t j) { return Measure(i, j).mWidth; },
				[&](size_t i, size_t j)
				{
					auto line = Measure(i, j);
					if (theLineSpacing > 0) line.mSpacing = theLineSpacing;
					aHeight = (std::max)(aHeight, aTop + line.mAscent + line.mDescent);
					aTop += line.mSpacing;
					if (theLines) theLines->push_back(line);
				}, mCodePage);
			return ToInt(aHeight);
		}

		void DrawLines(Graphics* g, const Rect& r, int theJustification, bool theMiddle,
			const std::vector<Line>& aLines, int aHeight) const
		{
			if (aLines.empty() || r.mHeight < 0) return;
			GraphicsAutoState aState(g);
			if (r.mHeight > 0)
				g->ClipRect(r.mX, r.mY, r.mWidth, r.mHeight);
			else
				g->ClipRect(r.mX, g->mClipRect.mY - (int)g->mTransY, r.mWidth, g->mClipRect.mHeight);

			long long aTop = r.mY;
			if (theMiddle && r.mHeight > 0) aTop += (r.mHeight - aHeight) / 2;
			long long aClipTop = g->mClipRect.mY - (int)g->mTransY;
			long long aClipBottom = aClipTop + g->mClipRect.mHeight;
			for (const auto& line : aLines)
			{
				if (aTop >= aClipBottom) break;
				if (aTop + line.mAscent + line.mDescent > aClipTop)
					Draw(g, AlignedX(r.mX, r.mWidth, line.mWidth, theJustification), ToInt(aTop + line.mAscent), line);
				aTop += line.mSpacing;
			}
		}

		int Wrapped(Graphics* g, const Rect& r, int theLineSpacing, int theJustification, bool theMiddle = false) const
		{
			std::vector<Line> lines;
			int height = Wrap(r.mWidth, theLineSpacing, g ? &lines : nullptr);
			if (g) DrawLines(g, r, theJustification, theMiddle, lines, height);
			return height;
		}
	};

	int WriteGraphics(Graphics* g, const std::string& s, int x, int y, int theWidth, int theJustification,
		bool drawString, int theOldColor)
	{
		if (!g || !g->mFont || s.empty()) return 0;
		TextLayout aLayout(g->mFont, g->mColor);
		Color aOriginal = theOldColor == -1 ? g->mColor : Color(theOldColor, g->mColor.mAlpha);
		aLayout.ParseGraphics(s, g->mWriteColoredString, aOriginal);
		return aLayout.Write(drawString ? g : nullptr, x, y, theWidth, theJustification);
	}
}

int Font::StringWidthFix(const SexyString& theString)
{
	if (!*theString.c_str()) return 0;
	return TextFont(this).Width(theString);
}

void Font::DrawStringFix(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect& theClipRect)
{
	if (g) TextFont(this).Draw(g, theX, theY, theString, theColor, theClipRect);
}

void ImageFont::DrawStringExFix(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor,
	const Rect* theClipRect, PVZList<Rect>* theDrawnAreas, int* theWidth)
{
	TextFont aFont(this);
	if (theWidth) *theWidth = aFont.Width(theString);
	if (!g) return;
	Rect aClip = theClipRect ? g->mClipRect.Intersection(*theClipRect) : g->mClipRect;
	if (!theDrawnAreas)
	{
		aFont.Draw(g, theX, theY, theString, theColor, aClip);
		return;
	}
	// The VC8 rectangle list belongs to the original font implementation.
	SexyString aText = aFont.mByteWidth ? aFont.Padded(theString) : theString;
#pragma warning(suppress: 4996)
	DrawStringEx(g, theX, theY, aText, theColor, &aClip, theDrawnAreas, nullptr);
}

// 1051 checks the first '[' only, then discards the last byte even when it
// belongs to a Chinese character. Translate a complete key only.
SexyString TodStringTranslateFix(const SexyString& theString)
{
	const char* p = theString.c_str();
	if (theString._Mysize < 3 || p[0] != '[' || p[theString._Mysize - 1] != ']') return theString;
	std::string s(p);
	const UINT cp = GetACP();
	for (size_t i = 1; i < s.size(); i = TodText::Next(s, i, cp))
	{
		// Only a complete, validated token is handed to the game's translator.
#pragma warning(suppress: 4996)
		if (i == s.size() - 1 && s[i] == ']') return TodStringTranslate(theString);
		if (s[i] == '[' || s[i] == ']' || s[i] == '\n' || s[i] == '\r') break;
	}
	return theString;
}

SexyString TodStringTranslateFix(const SexyChar* theString)
{
	return TodStringTranslateFix(SexyString(theString ? theString : ""));
}

void TodDrawStringFix(Graphics* g, const SexyString& theText, int thePosX, int thePosY, Font* theFont,
	const Color& theColor, DrawStringJustification theJustification)
{
	if (!g || !theFont) return;
	SexyString aText = TodStringTranslateFix(theText);
	TextFont aFont(theFont);
	int aJustify = Alignment(theJustification);
	int x = aJustify == -1 ? thePosX : AlignedX(thePosX, 0, aFont.Width(aText), aJustify);
	aFont.Draw(g, x, thePosY, aText, theColor, g->mClipRect);
}

int TodWriteStringFix(Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat,
	int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength)
{
	if (!theCurrentFormat.mNewFont || !*theCurrentFormat.mNewFont) return 0;
	TextLayout aLayout(*theCurrentFormat.mNewFont, theCurrentFormat.mNewColor, theCurrentFormat.mLineSpacingOffset);
	TodStringListFormat aFormat = theCurrentFormat;
	aLayout.ParseTod(TodText::Slice(theString.c_str(), theOffset, theLength), aFormat);
	if (drawString && g) theCurrentFormat = aFormat;
	return aLayout.Write(drawString ? g : nullptr, theX, theY, theWidth, Alignment(theJustification));
}

int TodWriteWordWrappedHelperFix(Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat,
	int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength, int theMaxChars)
{
	if (!LimitTextRange(theOffset, theLength, theMaxChars)) return -1;
	return TodWriteStringFix(g, theString, theX, theY, theCurrentFormat, theWidth, theJustification, drawString, theOffset, theLength);
}

class TodWrappedText::Data
{
public:
	TextLayout mLayout;
	std::vector<Line> mLines;
	int mWidth;
	int mHeight;

	Data(const SexyString& theText, int theWidth, Font* theFont, const Color& theColor)
		: mLayout(theFont, theColor), mWidth(theWidth)
	{
		mLayout.ParseTod(theText, theFont, theColor);
		mHeight = mLayout.Wrap(theWidth, -1, &mLines);
	}
};

TodWrappedText::TodWrappedText() = default;
TodWrappedText::~TodWrappedText() = default;

int TodWrappedText::SetText(const SexyString& theText, int theWidth, Font* theFont, const Color& theColor)
{
	if (!theFont || theWidth <= 0 || !theText._Mysize)
	{
		mData.reset();
		return 0;
	}
	mData = std::make_unique<Data>(theText, theWidth, theFont, theColor);
	return mData->mHeight;
}

void TodDrawStringWarppedFix(Graphics* g, const TodWrappedText& theText, const Rect& theRect, DrawStringJustification theJustification)
{
	auto data = theText.mData.get();
	if (!g || !data || theRect.mWidth <= 0) return;
	int align = Alignment(theJustification);
	bool middle = theJustification >= DS_ALIGN_LEFT_VERTICAL_MIDDLE;
	if (theRect.mWidth == data->mWidth)
		data->mLayout.DrawLines(g, theRect, align, middle, data->mLines, data->mHeight);
	else
		data->mLayout.Wrapped(g, theRect, -1, align, middle);
}

int TodDrawStringWrappedHelperFix(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont,
	DrawStringJustification theJustification, bool drawString, Color theColor)
{
	if (!theFont || theRect.mWidth <= 0) return 0;
	TextLayout aLayout(theFont, theColor);
	aLayout.ParseTod(theText, theFont, theColor);
	return aLayout.Wrapped(drawString ? g : nullptr, theRect, -1, Alignment(theJustification),
		theJustification >= DS_ALIGN_LEFT_VERTICAL_MIDDLE);
}

int TodDrawStringWrappedHelperFix(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont,
	const Color& theColor, DrawStringJustification theJustification, bool drawString)
{
	return TodDrawStringWrappedHelperFix(g, theText, theRect, theFont, theJustification, drawString, theColor);
}

void TodDrawStringWarppedFix(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont,
	const Color& theColor, DrawStringJustification theJustification)
{
	if (!g) return;
	TodDrawStringWrappedHelperFix(g, theText, theRect, theFont, theJustification, true, theColor);
}

int TodGetStringWrappedHeightFix(int theWidth, const SexyString& theText, Font* theFont)
{
	return TodDrawStringWrappedHelperFix(nullptr, theText, Rect(0, 0, theWidth, 0), theFont, DS_ALIGN_LEFT, false, Color::Black);
}

int Graphics::StringWidthFix(const SexyString& theString)
{
	return mFont ? mFont->StringWidthFix(theString) : 0;
}

void Graphics::DrawStringFix(const SexyString& theString, int theX, int theY)
{
	if (mFont) mFont->DrawStringFix(this, theX, theY, theString, mColor, mClipRect);
}

int Graphics::WriteStringFix(const SexyString& theString, int theX, int theY, int theWidth, int theJustification,
	bool drawString, int theOffset, int theLength, int theOldColor)
{
	return WriteGraphics(this, TodText::Slice(theString.c_str(), theOffset, theLength), theX, theY,
		theWidth, theJustification, drawString, theOldColor);
}

int WriteWordWrappedHelperFix(Graphics* g, const SexyString& theString, int theX, int theY, int theWidth,
	int theJustification, int theOffset, int theLength, int theOldColor, int theMaxChars)
{
	if (!g) return 0;
	if (!LimitTextRange(theOffset, theLength, theMaxChars)) return -1;
	return g->WriteStringFix(theString, theX, theY, theWidth, theJustification, true, theOffset, theLength, theOldColor);
}

int Graphics::WriteWordWrappedFix(const Rect& theRect, const SexyString& theLine, int theLineSpacing, int theJustification)
{
	if (!mFont) return 0;
	TextLayout aLayout(mFont, mColor);
	aLayout.ParseGraphics(theLine.c_str(), mWriteColoredString, mColor);
	return aLayout.Wrapped(this, theRect, theLineSpacing, theJustification);
}

int Graphics::DrawStringWordWrappedFix(const SexyString& theLine, int theX, int theY, int theWrapWidth, int theLineSpacing, int theJustification)
{
	if (!mFont) return 0;
	Font* font = TodText::ResolveFont(mFont);
	int y = ToInt((long long)theY - font->GetAscent() + font->GetAscentPadding());
	if (theWrapWidth < 0) theWrapWidth = ToInt((long long)mClipRect.mX + mClipRect.mWidth - (int)mTransX - theX);
	return WriteWordWrappedFix(Rect(theX, y, theWrapWidth, 0), theLine, theLineSpacing, theJustification);
}

int Graphics::GetWordWrappedHeightFix(int theWidth, const SexyString& theLine, int theLineSpacing)
{
	if (!mFont) return 0;
	TextLayout aLayout(mFont, mColor);
	aLayout.ParseGraphics(theLine.c_str(), mWriteColoredString, mColor);
	return aLayout.Wrapped(nullptr, Rect(0, 0, theWidth, 0), theLineSpacing, -1);
}

Rect Widget::WriteCenteredLineFix(Graphics* g, int anOffset, const SexyString& theLine)
{
	if (!g || !g->mFont) return Rect();
	int width = g->StringWidthFix(theLine);
	int x = (mWidth - width) / 2;
	g->DrawStringFix(theLine, x, anOffset);
	Font* font = TodText::ResolveFont(g->mFont);
	return Rect(x, anOffset - font->GetAscent(), width, font->GetHeight());
}

Rect Widget::WriteCenteredLineFix(Graphics* g, int anOffset, const SexyString& theLine,
	Color theColor, Color theShadowColor, const Point& theShadowOffset)
{
	if (!g || !g->mFont) return Rect();
	int width = g->StringWidthFix(theLine);
	int x = (mWidth - width) / 2;
	int dx = theShadowOffset.mX, dy = theShadowOffset.mY;
	g->mFont->DrawStringFix(g, x + dx, anOffset + dy, theLine, theShadowColor, g->mClipRect);
	g->mFont->DrawStringFix(g, x, anOffset, theLine, theColor, g->mClipRect);
	Font* font = TodText::ResolveFont(g->mFont);
	return Rect(x + (std::min)(0, dx), anOffset - font->GetAscent() + (std::min)(0, dy),
		width + std::abs(dx), font->GetHeight() + std::abs(dy));
}

int Widget::WriteStringFix(Graphics* g, const SexyString& theString, int theX, int theY, int theWidth,
	int theJustification, bool drawString, int theOffset, int theLength)
{
	return g ? g->WriteStringFix(theString, theX, theY, theWidth, theJustification, drawString, theOffset, theLength) : 0;
}

int Widget::WriteWordWrappedFix(Graphics* g, const Rect& theRect, const SexyString& theLine, int theLineSpacing, int theJustification)
{
	return g ? g->WriteWordWrappedFix(theRect, theLine, theLineSpacing, theJustification) : 0;
}

int Widget::GetWordWrappedHeightFix(Graphics* g, int theWidth, const SexyString& theLine, int theLineSpacing)
{
	return g ? g->GetWordWrappedHeightFix(theWidth, theLine, theLineSpacing) : 0;
}

namespace
{
	// Preserve offsets into the caller's original byte string. Neither the
	// inside of a glyph nor the middle of a color escape is a cursor position.
	struct TextPosition
	{
		size_t mSource;
		size_t mVisible;
	};

	std::vector<TextPosition> TextPositions(const std::string& s)
	{
		std::vector<TextPosition> aPositions(1, { 0, 0 });
		size_t aVisible = 0;
		UINT aCodePage = GetACP();
		Color aColor;
		for (size_t i = 0; i < s.size(); )
		{
			if (s[i] == '^' && i + 1 < s.size() && s[i + 1] == '^')
			{
				i += 2;
				++aVisible;
			}
			else if (s[i] == '^' && ReadColor(s, i, Color::Black, aColor))
			{
				i += 8;
				aPositions.push_back({ i, aVisible });
				continue;
			}
			else
			{
				size_t j = TodText::Next(s, i, aCodePage);
				aVisible += j - i;
				i = j;
			}
			aPositions.push_back({ i, aVisible });
		}
		return aPositions;
	}
}

void TextWidget::DrawColorStringFix(Graphics* g, const SexyString& theString, int x, int y, bool useColors)
{
	if (!g || !g->mFont) return;
	TextLayout aLayout(g->mFont, useColors ? Color::Black : g->mColor);
	aLayout.ParseGraphics(theString.c_str(), true, Color::Black, useColors);
	aLayout.Write(g, x, y, -1, -1);
}

int TextWidget::GetColorStringWidthFix(const SexyString& theString)
{
	if (!mFont) return 0;
	TextLayout aLayout(mFont, Color::Black);
	aLayout.ParseGraphics(theString.c_str(), true, Color::Black);
	return aLayout.Write(nullptr, 0, 0, -1, -1);
}

int TextWidget::GetStringIndexFix(const SexyString& theString, int thePixel)
{
	if (!mFont || thePixel <= 0) return 0;
	std::string s = theString.c_str();
	auto aPositions = TextPositions(s);
	TextLayout aLayout(mFont, Color::Black);
	aLayout.ParseGraphics(s, true, Color::Black);
	size_t aLow = 0, aHigh = aPositions.size() - 1;
	while (aLow < aHigh)
	{
		size_t aMid = (aLow + aHigh) / 2;
		int aLeft = aLayout.Measure(0, aPositions[aMid].mVisible).mWidth;
		int aRight = aLayout.Measure(0, aPositions[aMid + 1].mVisible).mWidth;
		if (thePixel >= aLeft + (aRight - aLeft) / 2) aLow = aMid + 1;
		else aHigh = aMid;
	}
	return (int)aPositions[aLow].mSource;
}

void TextWidget::DrawColorStringHilitedFix(Graphics* g, const SexyString& theString, int x, int y, int theStartPos, int theEndPos)
{
	if (!g || !g->mFont) return;
	TextLayout aLayout(g->mFont, Color::Black);
	aLayout.ParseGraphics(theString.c_str(), true, Color::Black);
	aLayout.Write(g, x, y, -1, -1);
	if (theEndPos <= theStartPos) return;

	size_t aStart = 0, aEnd = 0;
	for (const auto& p : TextPositions(theString.c_str()))
	{
		if ((int)p.mSource <= theStartPos) aStart = p.mVisible;
		if ((int)p.mSource > theEndPos) break;
		aEnd = p.mVisible;
	}
	int aLeft = aLayout.Measure(0, aStart).mWidth;
	int aWidth = aLayout.Measure(0, aEnd).mWidth - aLeft;
	if (aWidth <= 0) return;
	GraphicsAutoState aState(g);
	Font* font = TodText::ResolveFont(g->mFont);
	Rect r(x + aLeft, y - font->GetAscent(), aWidth, font->GetHeight());
	g->ClipRect(r.mX, r.mY, r.mWidth, r.mHeight);
	g->SetColor(Color(0, 0, 128));
	g->FillRect(r);
	g->SetColor(Color::White);
	DrawColorStringFix(g, theString, x, y, false);
}
