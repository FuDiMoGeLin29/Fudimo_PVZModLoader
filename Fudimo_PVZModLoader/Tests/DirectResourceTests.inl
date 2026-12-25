// Use two loaded modules for address lookup. Only the game calls are replaced.
#include "ModManager/ModResourceFiles.h"

std_string_PVZ::std_string_PVZ(const char* value)
{
	memcpy(data, &value, sizeof(value));
}
std_string_PVZ::~std_string_PVZ() {}
const char* std_string_PVZ::c_str() const
{
	const char* value;
	memcpy(&value, data, sizeof(value));
	return value;
}

namespace
{
	using TestPath = const std_string_PVZ*;
	const ModInformation* expectedOwner;
	std::string cacheKey;

	int ReadCurrent(TestPath path)
	{
		CHECK(ModResourceFiles::gOwner == expectedOwner);
		auto file = ModResourceFiles::Resolve(path->c_str(), gModManager->getMods());
		return std::ifstream(file).get();
	}

	Sexy::DDImage* __fastcall FakeGetImage(void* self, void*, TestPath path, bool commit)
	{
		CHECK(self == (void*)123 && commit);
		return (Sexy::DDImage*)ReadCurrent(path);
	}

	Sexy::SharedImageRef* __fastcall FakeShared(void*, void*, Sexy::SharedImageRef* result,
		TestPath file, TestPath variant, bool* isNew)
	{
		CHECK(!strcmp(variant->c_str(), "variant"));
		cacheKey = file->c_str();
		CHECK(ReadCurrent(file) == (expectedOwner == &gModManager->getMods()[0] ? '0' : '1'));
		*isNew = true;
		return result;
	}

	Sexy::SharedImageRef* __fastcall FakeSetShared(void* self, void*, Sexy::SharedImageRef* result,
		TestPath file, TestPath variant, Sexy::DDImage* image, bool* isNew)
	{
		CHECK(image == (Sexy::DDImage*)123);
		return FakeShared(self, nullptr, result, file, variant, isNew);
	}

	ImageLib::Image* __cdecl FakeDecode(TestPath file, bool alpha)
	{
		CHECK(alpha);
		return (ImageLib::Image*)ReadCurrent(file);
	}

	int __fastcall FakeLoadSound(void*, void*, TestPath file)
	{
		cacheKey = file->c_str();
		return ReadCurrent(file);
	}

	bool __fastcall FakeLoadNumbered(void*, void*, int id, TestPath file)
	{
		return id == 17 && FakeLoadSound(nullptr, nullptr, file) == (expectedOwner == &gModManager->getMods()[0] ? '0' : '1');
	}

	bool __fastcall FakeParse(TestPath file, void*, Sexy::ResourceManager* manager)
	{
		return manager == (Sexy::ResourceManager*)321 && ReadCurrent(file) == (expectedOwner == &gModManager->getMods()[0] ? '0' : '1');
	}

	bool __stdcall FakeReadBuffer(Sexy::SexyAppBase* app, TestPath path, Sexy::Buffer* buffer, bool flag)
	{
		return app == (Sexy::SexyAppBase*)123 && buffer == (Sexy::Buffer*)321 && flag &&
			ReadCurrent(path) == (expectedOwner == &gModManager->getMods()[0] ? '0' : '1');
	}

	template<class Signature>
	Signature ResourceFunction(uintptr_t address)
	{
		switch (address)
		{
		case 0x5548E0: return (Signature)FakeGetImage;
		case 0x5B6A20: return (Signature)FakeParse;
		case 0x54AC80: return (Signature)FakeReadBuffer;
		case 0x5C6B90: return (Signature)FakeLoadSound;
		case 0x5C6710:
		case 0x5C8A10: return (Signature)FakeLoadNumbered;
		case 0x555520: return (Signature)FakeShared;
		case 0x555270: return (Signature)FakeSetShared;
		case 0x5D04D0: return (Signature)FakeDecode;
		default: CHECK(false); return nullptr;
		}
	}
}
#include "ModManager/DirectResourceHooks.inl"

static void TestDirectResources(std::vector<ModInformation>& mods)
{
	using namespace ModResourceFiles;
	auto& live = gModManager->getMods();
	live.swap(mods);
	live[0].mModuleHandle = GetModuleHandleW(L"kernel32.dll");
	live[1].mModuleHandle = GetModuleHandleW(L"ntdll.dll");
	CHECK(live[0].mModuleHandle && live[1].mModuleHandle);
	registered.clear();
	InstallDirectResourceHooks();
	CHECK(registered.size() == 9);
	std_string_PVZ image("images\\111.png"), nested("aaa\\bbb\\c.png"), variant("variant");
	std::string keys[2];
	for (int i = 0; i < 2; ++i)
	{
		auto& owner = live[i];
		expectedOwner = &owner;
		Scope outer(live[1 - i]);
		auto caller = (uintptr_t)owner.mModuleHandle + 0x1000;
		uintptr_t stack[] = { caller, (uintptr_t)&nested, 1 };
		Register reg = {};
		reg.esp = (int)stack;
		reg.ecx = 123;
		registered.at(0x5548E0)(reg);
		CHECK(reg.ecx == 123 && reg.edx == (int)&owner && reg.eip);
		auto load = (decltype(&LoadForMod<0x5548E0, Sexy::DDImage*, TestPath, bool>))reg.eip;
		CHECK((int)load((void*)reg.ecx, (ModInformation*)reg.edx, &image, true) == '0' + i);
		CHECK(gOwner == &live[1 - i]);
		registered.at(0x5D04D0)(reg);
		CHECK(reg.eax == '0' + i && reg.eip == 100 && gOwner == &live[1 - i]);
		auto result = (Sexy::SharedImageRef*)321;
		bool created = false;
		registered.at(0x555520)(reg);
		auto get = (decltype(&SharedForMod<0x555520, bool*>))reg.eip;
		CHECK(get(nullptr, &owner, result, &image, &variant, &created) == result && created);
		keys[i] = cacheKey;
		CHECK(!strcmp(image.c_str(), "images\\111.png"));
		CHECK(!strcmp(PakName(cacheKey.c_str(), live), image.c_str()));
		registered.at(0x555270)(reg);
		auto set = (decltype(&SharedForMod<0x555270, Sexy::DDImage*, bool*>))reg.eip;
		created = false;
		CHECK(set(nullptr, &owner, result, &image, &variant, (Sexy::DDImage*)123, &created) == result && created);
		CHECK(cacheKey == keys[i] && gOwner == &live[1 - i]);
		registered.at(0x5C6B90)(reg);
		auto sound = (decltype(&SoundForMod<0x5C6B90, int>))reg.eip;
		CHECK(sound(nullptr, &owner, &image) == '0' + i && cacheKey == keys[i]);
		registered.at(0x5C6710)(reg);
		auto numbered = (decltype(&SoundForMod<0x5C6710, bool, int>))reg.eip;
		CHECK(numbered(nullptr, &owner, 17, &image) && cacheKey == keys[i]);
		std_string_PVZ withExt("images/111.png.OGG");
		CHECK(sound(nullptr, &owner, &withExt) == '0' + i && cacheKey == keys[i]);
		CHECK(numbered(nullptr, &owner, 17, &withExt) && cacheKey == keys[i]);
		registered.at(0x5C8A10)(reg);
		auto music = (decltype(&LoadForMod<0x5C8A10, bool, int, TestPath>))reg.eip;
		CHECK(music(nullptr, &owner, 17, &nested));
		registered.at(0x5B6A20)(reg);
		auto parse = (decltype(&LoadForMod<0x5B6A20, bool, Sexy::ResourceManager*>))reg.eip;
		CHECK(parse(&nested, &owner, (Sexy::ResourceManager*)321));
		registered.at(0x54AC80)(reg);
		auto read = (decltype(&ReadBufferForMod))reg.eip;
		CHECK(read(nullptr, &owner, (Sexy::SexyAppBase*)123, &nested, (Sexy::Buffer*)321, true));
		CHECK(gOwner == &live[1 - i]);
		uintptr_t frame[] = { 0, caller, 0, 0, 0, caller };
		CHECK(FileCaller(frame) == &owner);
		for (auto wrapper : { 0x4439B0, 0x45A150, 0x5439C0, 0x5A1700, 0x5C5430, 0x5CC130 })
		{
			frame[1] = wrapper;
			CHECK(FileCaller(frame) == &owner);
			CHECK(std::ifstream(Resolve(nested.c_str(), live, FileCaller(frame))).get() == '0' + i);
		}
		stack[0] = (uintptr_t)&TestDirectResources;
		frame[5] = stack[0];
		CHECK(!FileCaller(frame));
		reg.eip = 0;
		for (auto& hook : registered)
		{
			hook.second(reg);
			CHECK(!reg.eip && gOwner == &live[1 - i]);
		}
	}
	CHECK(keys[0] != keys[1] && gOwner == nullptr);
	live.swap(mods);
	registered.clear();
	puts("PASS: direct native resource entry points, p_fopen, shared image cache and nested owner restoration");
}
