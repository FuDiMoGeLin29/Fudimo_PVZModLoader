// Compile and link the calls, but never execute them outside the game.
#include "PVZ/PVZ.h"

using namespace Sexy;

#ifdef TEST_LEGACY_TOD_TEXT
// /sdl promotes C4996 to an error. Relax it just around deliberate calls.
#pragma warning(push)
#pragma warning(3: 4996)
#define TEXT_API(name) name
#else
#define TEXT_API(name) name##Fix
#endif

extern "C" void TEXT_API(TestTextCalls)(Graphics* g, const SexyString& text, const Rect& rect, const Color& color,
	const Point& point, const SexyMatrix3& matrix, TodStringListFormat& format,
	Font* font, ImageFont* bitmap, SysFont* system, Widget* widget, TextWidget* list,
	ToolTipWidget* tip, MessageWidget* message)
{
#ifdef TEST_LEGACY_TOD_TEXT
	TodDrawStringWrapped(g, text, rect, font, color, DS_ALIGN_LEFT);
#else
	TodDrawStringWarppedFix(g, text, rect, font, color, DS_ALIGN_LEFT);
#endif
	TEXT_API(TodStringTranslate)(text);
	TEXT_API(TodStringTranslate)("literal");
	TEXT_API(TodWriteString)(g, text, 0, 0, format, 100, DS_ALIGN_LEFT, true, 0, -1);
	TEXT_API(TodWriteWordWrappedHelper)(g, text, 0, 0, format, 100, DS_ALIGN_LEFT, true, 0, 8, 6);
	TEXT_API(TodDrawStringWrappedHelper)(g, text, rect, font, color, DS_ALIGN_LEFT, true);
	TEXT_API(TodDrawStringWrappedHelper)(g, text, rect, font, DS_ALIGN_LEFT, false, color);
	TEXT_API(TodGetStringWrappedHeight)(100, text, font);
	TEXT_API(TodDrawString)(g, text, 0, 0, font, color, DS_ALIGN_LEFT);
	TEXT_API(TodDrawStringMatrix)(g, font, matrix, text, color);

	font->TEXT_API(StringWidth)(text);
	font->TEXT_API(DrawString)(g, 0, 0, text, color, rect);
	bitmap->TEXT_API(StringWidth)(text);
	bitmap->TEXT_API(DrawString)(g, 0, 0, text, color, rect);
	bitmap->TEXT_API(DrawStringEx)(g, 0, 0, text, color, &rect, nullptr, nullptr);
	system->TEXT_API(StringWidth)(text);
	system->TEXT_API(DrawString)(g, 0, 0, text, color, rect);

	g->TEXT_API(StringWidth)(text);
	g->TEXT_API(DrawString)(text, 0, 0);
	g->TEXT_API(WriteString)(text, 0, 0, 100, -1, true, 0, -1, -1);
	g->TEXT_API(WriteWordWrapped)(rect, text, -1, -1);
	g->TEXT_API(DrawStringWordWrapped)(text, 0, 0);
	g->TEXT_API(GetWordWrappedHeight)(100, text, -1);
	TEXT_API(WriteWordWrappedHelper)(g, text, 0, 0, 100, -1, 0, 8, -1, 6);

	widget->TEXT_API(WriteCenteredLine)(g, 0, text);
	widget->TEXT_API(WriteCenteredLine)(g, 0, text, color, color, point);
	widget->TEXT_API(WriteString)(g, text, 0, 0);
	widget->TEXT_API(WriteWordWrapped)(g, rect, text, -1, -1);
	widget->TEXT_API(GetWordWrappedHeight)(g, 100, text, -1);
	list->TEXT_API(DrawColorString)(g, text, 0, 0, false);
	list->TEXT_API(DrawColorStringHilited)(g, text, 0, 0, 1, 3);
	list->TEXT_API(GetStringIndex)(text, 3);
	list->TEXT_API(GetColorStringWidth)(text);

	AwardScreen::TEXT_API(DrawBottom)(g, text, text, text);
	TEXT_API(DrawStoneButton)(g, 0, 0, 100, 20, false, false, text);
	message->TEXT_API(DrawReanimatedText)(g, font, color, 0.0f);
	tip->TEXT_API(CalculateSize)();
	tip->TEXT_API(Draw)(g);
}
#undef TEXT_API
#ifdef TEST_LEGACY_TOD_TEXT
#pragma warning(pop)
#else
// Unrelated names must stay usable under /sdl /WX, as must the parsing APIs.
extern "C" void TestOtherCalls(Widget* widget, Graphics* g, DataWriter* writer, Buffer* buffer,
	const SexyChar*& ptr, SexyString& value, std::string& name, TodStringListFormat& format)
{
	widget->Draw(g);
	writer->WriteString(value);
	buffer->WriteString(value);
	TodStringListSetColors(&format, 1);
	TodWriteStringSetFormat("NORMAL", format);
	CharIsSpaceInFormat(' ', format);
	TodStringListReadName(ptr, name);
	TodStringListReadName(ptr, value);
	TodStringListReadValue(ptr, value);
	TodStringRemoveReturnChars(value);
	TodStringListReadItems(ptr);
	TodStringListReadFile();
	TodStringListReadFile("strings.txt");
	TodStringListLoad();
	TodStringListLoad("strings.txt");
	TodStringListFind(value);
	TodStringListExists(value);
}
#endif
