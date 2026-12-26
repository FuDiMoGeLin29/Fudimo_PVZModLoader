// Offline smoke test for the public SDK. No game, hooks or linked PVZ addresses.
// Compile this translation unit alone. See Tests/README.md.
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static UINT sCodePage = 936;
static UINT TestCodePage() { return sCodePage; }

#include "../PVZ/SexyAppFramework/Font.cpp"
#include "../PVZ/SexyAppFramework/Color.cpp"
#include "../PVZ/TodLib/TodStringFile.h"
#define GetACP TestCodePage
#include "../PVZ/TodLib/TodTextLayout.cpp"
#undef GetACP

using namespace Sexy;

static_assert(sizeof(Font) == 0x14, "Do not extend the game font layout");

// The real VC8 string lives in the game. Keep a private owning copy in this test.
std_string_PVZ::std_string_PVZ() : std_string_PVZ("") {}
std_string_PVZ::std_string_PVZ(const char* s)
{
	_Mysize = _Myres = (unsigned int)std::strlen(s);
	auto p = new char[_Mysize + 1];
	std::memcpy(p, s, _Mysize + 1);
	std::memcpy(data, &p, sizeof p);
}
std_string_PVZ::std_string_PVZ(const std_string_PVZ& s) : std_string_PVZ(s.c_str()) {}
std_string_PVZ::~std_string_PVZ() { delete[] c_str(); }
const char* std_string_PVZ::c_str() const
{
	const char* p;
	std::memcpy(&p, data, sizeof p);
	return p;
}

struct Draw
{
	int x, y;
	std::string text;
	Color color;
	Rect clip;
	Font* font;
};
static std::vector<Draw> sDraws;
static std::vector<GraphicsState> sStates;
static const char sChinese[] = "\xD6\xD0\xCE\xC4"; // CP936
static Font* sLarge;
static Font* sSmall;
static Font* sRegular;
Font*& Sexy::FONT_BRIANNETOD16 = sRegular;
Font*& Sexy::FONT_BRIANNETOD12 = sSmall;
Font* Sexy::GetFontById(ResourceId) { return nullptr; }

Graphics::Graphics(Image*) : GraphicsState()
{
	mClipRect = Rect(0, 0, 800, 600);
	mColor = Color(10, 20, 30, 170);
	mWriteColoredString = true;
}
Graphics::~Graphics() = default;
GraphicsAutoState::GraphicsAutoState(Graphics* g) : mG(g) { sStates.push_back(*g); }
GraphicsAutoState::~GraphicsAutoState()
{
	static_cast<GraphicsState&>(*mG) = sStates.back();
	sStates.pop_back();
}
void Graphics::SetColor(const Color& c) { mColor = c; }
void Graphics::FillRect(const Rect&) {}
void Graphics::ClipRect(int x, int y, int w, int h)
{
	mClipRect = mClipRect.Intersection(Rect(x + (int)mTransX, y + (int)mTransY, w, h));
}

Font::~Font() = default;
int Font::GetAscent() { return mAscent; }
int Font::GetAscentPadding() { return mAscentPadding; }
int Font::GetDescent() { return mHeight - mAscent; }
int Font::GetHeight() { return mHeight; }
int Font::GetLineSpacingOffset() { return mLineSpacingOffset; }
int Font::GetLineSpacing() { return mHeight + mLineSpacingOffset; }
int Font::CharWidth(SexyChar) { return 8; }
int Font::CharWidthKern(SexyChar c, SexyChar) { return CharWidth(c); }
int Font::StringWidth(const SexyString& theString)
{
	const std::string s(theString.c_str());
	if (s == "AV") return 13; // a pair measured together
	int width = 0;
	for (size_t i = 0; i < s.size(); i = TodText::Next(s, i, sCodePage))
		width += (unsigned char)s[i] > 127 ? 16 : 8;
	return width;
}
void Font::DrawString(Graphics*, int x, int y, const SexyString& s, const Color& c, const Rect& clip)
{
	sDraws.push_back({ x, y, s.c_str(), c, clip, this });
}
struct MockFont : Font
{
	MockFont(int h = 20)
	{
		mAscent = h - 4;
		mHeight = h;
		mLineSpacingOffset = 2;
	}
	Font* Duplicate() override { return this; }
};
struct BitmapFont : MockFont
{
	int StringWidth(const SexyString& s) override { return s._Mysize * 9; }
	int CharWidth(SexyChar c) override { return c == 'W' ? 14 : 5; }
};

SexyString TodStringTranslate(const SexyString& s)
{
	if (s.c_str()[0] == '[') return sChinese;
	return s;
}
void TodWriteStringSetFormat(const char* tag, TodStringListFormat& f)
{
	if (std::strcmp(tag, "RED") && std::strcmp(tag, "BIG") && std::strcmp(tag, "INLINE")) return;
	f.mLineSpacingOffset = 0;
	if (!std::strcmp(tag, "RED")) f.mNewColor = Color(255, 0, 0);
	if (!std::strcmp(tag, "BIG")) f.mNewFont = &sLarge;
	if (!std::strcmp(tag, "INLINE")) f.mFormatFlags |= 1u << TOD_FORMAT_IGNORE_NEWLINES;
}

static void TestTod(Graphics& g, Font* font)
{
	const auto c = g.mColor;
	assert(!*TodStringTranslateFix(nullptr).c_str());
	assert(!std::strcmp(TodStringTranslateFix(SexyString("[TEST]")).c_str(), sChinese));
	assert(!std::strcmp(TodStringTranslateFix("[TEST]").c_str(), sChinese));
	assert(!std::strcmp(TodStringTranslateFix("[TEST] title").c_str(), "[TEST] title"));
	assert(!std::strcmp(TodStringTranslateFix("[\x81\x5D").c_str(), "[\x81\x5D"));
	const int x[] = { 10, 78, 44, 10, 78, 44 };
	for (int i = 0; i < 6; ++i)
	{
		sDraws.clear();
		TodDrawStringWarppedFix(&g, "[TEST]", Rect(10, 20, 100, 60), font, c, (DrawStringJustification)i);
		assert(sDraws.size() == 1 && sDraws[0].text == sChinese);
		assert(sDraws[0].x == x[i] && sDraws[0].y == (i < 3 ? 36 : 56));
		assert(sDraws[0].color == c && sDraws[0].clip.mWidth == 100);
		assert(g.mClipRect.mWidth == 800 && g.mColor == c && sStates.empty());
	}
	sDraws.clear();
	TodDrawStringFix(&g, "[TEST]", 100, 25, font, c, DS_ALIGN_CENTER);
	assert(sDraws.size() == 1 && sDraws[0].x == 84 && sDraws[0].y == 25);
	sDraws.clear();
	const char* t = "AV\r\n\r\n{RED}\xD6\xD0{BIG}\xCE\xC4";
	assert(TodGetStringWrappedHeightFix(32, t, font) == 74);
	assert(TodDrawStringWrappedHelperFix(nullptr, t, Rect(0, 0, 32, 10), font, DS_ALIGN_RIGHT, false, c) == 74);
	assert(TodDrawStringWrappedHelperFix(nullptr, t, Rect(0, 0, 32, 10), font, c, DS_ALIGN_RIGHT, false) == 74);
	assert(sDraws.empty());
	TodDrawStringWarppedFix(&g, t, Rect(0, 0, 32, 74), font, c, DS_ALIGN_RIGHT);
	assert(sDraws.size() == 3 && sDraws[0].text == "AV" && sDraws[0].x == 19);
	assert(sDraws[1].y == 70 && sDraws[2].y == 70 && sDraws[2].font == sLarge);
	assert(sDraws[2].color == Color(255, 0, 0) && sDraws[2].x == 16);
	assert(TodGetStringWrappedHeightFix(30, "a\n", font) == 42);
	assert(TodGetStringWrappedHeightFix(30, "{INLINE}a\r\nb", font) == 20);
	assert(TodGetStringWrappedHeightFix(8, "{a}", font) == 64);
	assert(TodGetStringWrappedHeightFix(1, sChinese, font) == 42);
	assert(TodGetStringWrappedHeightFix(32, "", font) == 0);
	assert(TodGetStringWrappedHeightFix(0, sChinese, font) == 0);
	assert(TodGetStringWrappedHeightFix(32, sChinese, nullptr) == 0);
	TodStringListFormat f = { "", &font, c, 0, 0 };
	// A byte limit ending inside a Chinese character must exclude the whole character.
	assert(TodWriteWordWrappedHelperFix(&g, sChinese, 0, 20, f, 100, DS_ALIGN_LEFT, false, 0, -1, 3) == 16);
	assert(TodWriteWordWrappedHelperFix(&g, sChinese, 0, 20, f, 100, DS_ALIGN_LEFT, false, 1, INT_MAX, 4) == 16);
	assert(TodWriteWordWrappedHelperFix(&g, sChinese, 0, 20, f, 100, DS_ALIGN_LEFT, false, 2, 1, 2) == -1);
	sDraws.clear();
	assert(TodWriteStringFix(&g, "{RED}AV", 10, 20, f, 100, DS_ALIGN_CENTER, false) == 13);
	assert(f.mNewColor == c && sDraws.empty());
	assert(TodWriteStringFix(&g, "{RED}AV", 10, 20, f, 100, DS_ALIGN_CENTER) == 13);
	assert(f.mNewColor == Color(255, 0, 0) && sDraws[0].x == 53);
	sDraws.clear();
	TodDrawStringWarppedFix(&g, "\x81\x7B" "RED\x81\x7D", Rect(0, 0, 100, 100), font, c, DS_ALIGN_LEFT);
	assert(sDraws.size() == 1 && sDraws[0].text == "\x81\x7B" "RED\x81\x7D");
}

static void TestGraphics(Graphics& g)
{
	sDraws.clear();
	auto c = g.mColor;
	const char* text = "A^c01022^\xD6\xD0^oldclr^B^^";
	assert(g.WriteStringFix(text, 5, 20, 80, 0) == 40);
	assert(sDraws.size() == 3 && sDraws[0].x == 25 && sDraws[1].x == 33);
	assert(sDraws[1].color == Color(192, 16, 34, 170) && sDraws[1].text == "\xD6\xD0");
	assert(sDraws[2].text == "B^" && sDraws[2].color == c && sDraws[2].x == 49);
	assert(g.mColor == c);
	sDraws.clear();
	assert(g.WriteStringFix("AV", 10, 25, 100, 1, false) == 13 && sDraws.empty());
	assert(g.WriteStringFix("\x81\x5E" "ff0000^X", 10, 20) == 80);
	assert(sDraws.size() == 1 && sDraws[0].text == "\x81\x5E" "ff0000^X");
	assert(g.WriteStringFix("^xx0000^", 0, 20) == 64);
	g.mWriteColoredString = false;
	assert(g.WriteStringFix("^ff0000^", 0, 20) == 64);
	g.mWriteColoredString = true;
	sDraws.clear();
	assert(g.WriteStringFix(sChinese, 0, 20, 50, 1, true, 1, 3) == 16);
	assert(sDraws.size() == 1 && sDraws[0].text == "\xCE\xC4" && sDraws[0].x == 34);
	assert(WriteWordWrappedHelperFix(&g, sChinese, 0, 20, 50, -1, 0, -1, -1, 3) == 16);
	assert(sDraws.back().text == "\xD6\xD0");
	assert(WriteWordWrappedHelperFix(&g, sChinese, 0, 20, 50, -1, 2, -1, -1, 2) == -1);

	sDraws.clear();
	g.mTransX = 17;
	g.mTransY = 6;
	const char* lines = "^ff0000^AB\r\n\xD6\xD0\xCE\xC4";
	int h = g.GetWordWrappedHeightFix(16, lines, 25);
	assert(h == 70 && sDraws.empty());
	assert(g.WriteWordWrappedFix(Rect(32, -26, 16, 45), lines, 25) == h);
	assert(sDraws.size() == 1 && sDraws[0].text == "\xD6\xD0");
	assert(sDraws[0].clip.mX == 49 && sDraws[0].clip.mY == 0 && sDraws[0].clip.mHeight == 25);
	assert(sDraws[0].color == Color(255, 0, 0, 170));
	assert(g.mClipRect.mX == 0 && g.mClipRect.mHeight == 600 && g.mColor == c);
	g.mTransX = g.mTransY = 0;
	sDraws.clear();
	assert(g.DrawStringWordWrappedFix(sChinese, 784, 52) == 42);
	assert(sDraws.size() == 2 && sDraws[0].y == 52);
	auto p = TextPositions("\xD6\xD0^ff0000^\xCE\xC4^^");
	assert(p.size() == 5 && p[1].mSource == 2 && p[2].mSource == 10 && p[2].mVisible == 2);
	assert(p[3].mSource == 12 && p[4].mVisible == 5);

	Font* font = g.mFont;
	BitmapFont bitmap;
	g.mFont = &bitmap;
	sDraws.clear();
	HDC dc = CreateCompatibleDC(nullptr);
	SIZE size = {};
	assert(dc && GetTextExtentPoint32A(dc, "WWWWWW", 6, &size));
	DeleteDC(dc);
	assert(g.StringWidthFix("WWWWWW") == size.cx + 2);
	g.DrawStringFix("WWWWWW", 0, 20);
	assert(sDraws.size() == 1 && sDraws[0].text.substr(0, 6) == "WWWWWW");
	assert(sDraws[0].text.size() * 9 >= (size_t)size.cx + 2);
	g.mFont = nullptr;
	assert(!g.StringWidthFix("A") && !g.GetWordWrappedHeightFix(20, "A"));
	g.mFont = font;
}

static void TestCachedText(Graphics& g)
{
	TodWrappedText prepared;
	sDraws.clear();
	assert(prepared.SetText("A\n{RED}B", 40, g.mFont, g.mColor) == 42);
	TodDrawStringWarppedFix(&g, prepared, Rect(5, -22, 40, 42), DS_ALIGN_LEFT);
	assert(sDraws.size() == 1 && sDraws[0].text == "B" && sDraws[0].color == Color(255, 0, 0));
	sDraws.clear();
	assert(prepared.SetText(sChinese, 40, g.mFont, g.mColor) == 20);
	TodDrawStringWarppedFix(&g, prepared, Rect(0, 0, 16, 90), DS_ALIGN_LEFT);
	assert(sDraws.size() == 2 && sDraws[1].text == "\xCE\xC4");
	assert(!prepared.SetText("", 40, nullptr, g.mColor));
	sDraws.clear();
	TodDrawStringWarppedFix(&g, prepared, Rect(0, 0, 16, 90), DS_ALIGN_LEFT);
	assert(sDraws.empty());

	struct Tiny : MockFont
	{
		Tiny() : MockFont(12) {}
		int StringWidth(const SexyString& s) override { return 6 * s._Mysize; }
	} tiny, custom;
	sRegular = g.mFont;
	sSmall = &tiny;
	assert(TodGetStringWrappedHeightFix(40, sChinese, &tiny) == 20);
	assert(TodGetStringWrappedHeightFix(40, sChinese, &custom) == 12);
	TodDrawStringWarppedFix(&g, sChinese, Rect(0, 0, 40, 20), &tiny, g.mColor, DS_ALIGN_LEFT);
	assert(sDraws.size() == 1 && sDraws[0].font == sRegular);
	sRegular = sSmall = nullptr;
}

static void TestBoundaries(Graphics& g)
{
	std::string longLine;
	for (int i = 0; i < 500; ++i) longLine += sChinese;
	sDraws.clear();
	assert(g.GetWordWrappedHeightFix(160, longLine.c_str()) == 2198);
	assert(g.WriteWordWrappedFix(Rect(0, -2178, 160, 2198), longLine.c_str()) == 2198);
	assert(sDraws.size() == 1 && sDraws[0].text == longLine.substr(0, 20));
	assert(TodText::Slice("A\x81\x30\x81\x30" "B", 1, 3, 54936).empty());
	assert(TodText::Slice(sChinese, 1, 2, 936).empty());
	sCodePage = CP_UTF8;
	sDraws.clear();
	auto utf = "\xE4\xB8\xAD\xE6\x96\x87\xF0\x9F\x8C\xBB";
	assert(TodText::Slice(utf, 1, 8, CP_UTF8) == "\xE6\x96\x87");
	TodDrawStringWarppedFix(&g, utf, Rect(0, 0, 16, 100), g.mFont, g.mColor, DS_ALIGN_LEFT);
	assert(sDraws.size() == 3 && sDraws[2].text.size() == 4);
	assert(sDraws[0].text + sDraws[1].text + sDraws[2].text == utf);
	sCodePage = 936;
}

int main()
{
	MockFont normal, large(30);
	sLarge = &large;
	Graphics g;
	g.mFont = &normal;
	TestTod(g, &normal);
	TestGraphics(g);
	TestCachedText(g);
	TestBoundaries(g);
	assert(sStates.empty());
	std::puts("Tod text layout and drawing tests passed.");
}
