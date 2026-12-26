// This fixture replaces only the game constructors. Calls, ownership and callbacks go through the real catalog.
extern "C" uintptr_t TestFontVTable[];
static Fixture<Sexy::Font> xmlFont, fileFont, otherFileFont, sysFont, customFont;
static std::vector<Sexy::Font*> deletedFonts;
static int nativeFonts = 0;
static Sexy::Font *xmlResult, *imageResult, *otherImageResult, *sysResult, *customResult, *missingFont, *invalidAlias;

extern "C" void* __fastcall TestDeleteFont(Sexy::Font* font, void*, unsigned flags)
{
	CHECK(flags == 1 && ModResourceFiles::gOwner);
	CHECK(font != xmlFont.get() && std::find(deletedFonts.begin(), deletedFonts.end(), font) == deletedFonts.end());
	deletedFonts.push_back(font);
	return nullptr;
}

Sexy::Font* ModFont::LoadNative(LawnApp* lawn, const Registration& font)
{
	CHECK(lawn == app && ModResourceFiles::gOwner == font.mMod);
	++nativeFonts;
	switch (font.mSource)
	{
	case Source::Resource:
		CHECK(font.mName == "FONT_DEMO");
		return xmlFont.get(TestFontVTable);
	case Source::File:
		if (font.mName == "mods\\First\\fonts\\missing.txt") return nullptr;
		if (font.mName == "mods\\Second\\fonts\\a.txt") return otherFileFont.get(TestFontVTable);
		CHECK(font.mName == "mods\\First\\fonts\\a.txt");
		return fileFont.get(TestFontVTable);
	case Source::System:
		CHECK(font.mName == "Arial" && font.mSettings.mPointSize == 19 && font.mSettings.mBold);
		CHECK(!font.mSettings.mItalic && font.mSettings.mUnderline && font.mSettings.mShadow);
		return sysFont.get(TestFontVTable);
	default:
		CHECK(false);
		return nullptr;
	}
}

class TestFontFactory : public INewFont
{
public:
	bool alias = false;
	int calls = 0;
	Sexy::Font* CreateFont(LawnApp* lawn) override
	{
		CHECK(lawn == app && ModResourceFiles::gOwner == &first && xmlResult);
		++calls;
		return alias ? xmlResult : customFont.get(TestFontVTable);
	}
};
static TestFontFactory customFactory, aliasFactory;

static void RegisterFonts()
{
	using ModFont::Source;
	auto& catalog = resources.GetFonts();
	CHECK(!catalog.Add(nullptr, Source::Resource, "a", xmlResult));
	CHECK(!catalog.Add(&first, Source::File, "../a.txt", xmlResult));
	CHECK(!catalog.Add(&first, Source::File, "fonts/../a.txt", xmlResult));
	CHECK(!catalog.Add(&first, Source::System, "Arial", xmlResult, { 0 }));
	CHECK(!catalog.Add(&first, Source::Resource, "", xmlResult));
	CHECK(!catalog.Add(&first, Source::Custom, nullptr, xmlResult));
	CHECK(catalog.Add(&first, Source::Resource, "FONT_DEMO", xmlResult));
	CHECK(!catalog.Add(&first, Source::File, "fonts/a.txt", xmlResult));
	CHECK(catalog.Add(&first, Source::File, "fonts/a.txt", imageResult));
	CHECK(catalog.Add(&second, Source::File, "fonts/a.txt", otherImageResult));
	CHECK(catalog.Add(&first, Source::File, "fonts/missing.txt", missingFont));
	CHECK(catalog.Add(&first, Source::System, "Arial", sysResult, { 19, true, false, true, true }));
	CHECK(catalog.Add(&first, Source::Custom, nullptr, customResult, {}, &customFactory));
	aliasFactory.alias = true;
	CHECK(catalog.Add(&first, Source::Custom, nullptr, invalidAlias, {}, &aliasFactory));
	CHECK(!xmlResult && !imageResult && !sysResult && !customResult && !nativeFonts);
}

static void CheckFonts()
{
	CHECK(!resources.GetFonts().Add(&first, ModFont::Source::File, "late", missingFont));
	CHECK(nativeFonts == 5 && customFactory.calls == 1 && aliasFactory.calls == 1);
	CHECK(xmlResult == xmlFont.get() && imageResult == fileFont.get() && otherImageResult == otherFileFont.get());
	CHECK(sysResult == sysFont.get() && customResult == customFont.get() && !missingFont && !invalidAlias);
	CHECK(deletedFonts.empty() && !ModResourceFiles::gOwner);
}

static void CheckReleasedFonts()
{
	CHECK(deletedFonts.size() == 4 && deletedFonts.front() == customFont.get() && deletedFonts.back() == fileFont.get());
	CHECK(!xmlResult && !imageResult && !otherImageResult && !sysResult && !customResult && !ModResourceFiles::gOwner);
	puts("PASS: XML, two descriptor folders, system style, factory, failed load, duplicate and font lifetime");
}
