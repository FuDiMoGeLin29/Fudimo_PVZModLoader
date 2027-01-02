// The native 1051 decoder is simulated only after the real hook has chosen its page and index.
extern "C" uintptr_t TestSourceVTable[];
struct TestSource
{
	uintptr_t* table = TestSourceVTable;
	void* duplicate = this;
	std::string path;
	unsigned releases = 0;
};
static std::deque<TestSource> sources;
static bool noIds = false;

extern "C" ULONG __stdcall TestReleaseBuffer(TestSource* source)
{
	CHECK(++source->releases == 1);
	return 0;
}

extern "C" void* __fastcall TestDeleteInstance(Sexy::DSoundInstance* p, void*, unsigned flags)
{
	CHECK(flags == 1);
	::operator delete(p);
	return nullptr;
}

extern "C" int __fastcall TestFindChannel(Sexy::DSoundManager* manager, void*)
{
	for (int i = 0; i < 32; ++i)
		if (!manager->mPlayingSounds[i]) return i;
	return -1;
}

static int QuerySound(Sexy::DSoundManager* manager, int address)
{
	Register r = {};
	r.ecx = (int)manager;
	callbacks.at(address)(r);
	CHECK(r.eip == 100);
	return r.eax;
}

extern "C" int __fastcall TestFreeSoundId(Sexy::DSoundManager* manager, void*)
{
	return noIds ? -1 : QuerySound(manager, 0x5C6C70);
}

static void ReleaseSlot(auto* bank, int index)
{
	CHECK(index >= 0 && index < 256);
	auto& source = bank->mSourceSounds[index];
	if (source)
	{
		TestReleaseBuffer((TestSource*)source);
		source = nullptr;
	}
}

extern "C" void __fastcall TestReleaseSound(Sexy::DSoundManager* manager, void*, unsigned id)
{
	int args[] = { 0, (int)id };
	Register r = {};
	r.esp = (int)args;
	r.ecx = (int)manager;
	callbacks.at(0x5C6C20)(r);
	if (r.eip) { CHECK(r.eip == 104); return; }
	if (id < 256)
	{
		CHECK(r.ecx == (int)manager);
		ReleaseSlot(manager, args[1]);
	}
	else
	{
		CHECK(r.ecx != (int)manager && args[1] == (int)(id % 256));
		ReleaseSlot((ModSoundManager::SoundPage*)r.ecx, args[1]);
	}
}

static bool DecodeSlot(auto* bank, int index, const char* path)
{
	CHECK(index >= 0 && index < 256 && !bank->mSourceSounds[index]);
	auto& source = sources.emplace_back();
	source.path = path;
	auto key = source.path.c_str();
	memcpy(bank->mSourceFileNames[index].data, &key, sizeof(key));
	if ((!haveMissingSound && strstr(path, "missing")) || strstr(path, "bad-sample"))
	{
		source.releases = 1; // no buffer was allocated
		return false;
	}
	bank->mSourceSounds[index] = &source;
	bank->mSourceDataSizes[index] = 640;
	return true;
}

extern "C" bool __fastcall TestLoadSound(Sexy::DSoundManager* manager, void*, unsigned id, const std_string_PVZ& path)
{
	if (ModResourceFiles::gOwner) paths.push_back(path.c_str());
	int frame[] = { 0, 0, (int)id, (int)&path };
	Register r = {};
	r.ebp = (int)frame;
	r.ecx = (int)manager;
	callbacks.at(0x5C6750)(r);
	bool ok;
	if (!r.eip)
	{
		if (id >= 256) return false;
		manager->ReleaseSound(id);
		r.ebx = (int)manager;
		ok = DecodeSlot(manager, (int)id, path.c_str());
	}
	else
	{
		CHECK(r.eip == 0x5C676C && r.edi == (int)&path && r.esi == frame[2] && r.esi == (int)(id % 256));
		auto page = (ModSoundManager::SoundPage*)r.ebx;
		CHECK(page->mDirectSound == manager->mDirectSound && page->mHaveFMod == manager->mHaveFMod);
		ok = DecodeSlot(page, r.esi, path.c_str());
	}
	if (strstr(path.c_str(), "bad-lock")) ok = false;
	r.eax = 0x12340000 | (int)ok;
	callbacks.at(0x5C6B5F)(r);
	return ok;
}

static int LoadNamed(Sexy::DSoundManager* manager, const char* path)
{
	std_string_PVZ file(path);
	Register r = {};
	r.ebp = (int)manager;
	r.ebx = (int)&file;
	callbacks.at(0x5C6B9C)(r);
	CHECK(r.eip == 0x5C6BFB);
	return r.eax;
}

static void FillUntil(Sexy::DSoundManager* manager, int last)
{
	while (manager->GetFreeSoundId() < last)
	{
		int id = manager->GetFreeSoundId();
		CHECK(id >= 0 && manager->LoadSound(id, std_string_PVZ("stock")));
		CHECK(manager->GetFreeSoundId() == id + 1);
	}
}

static Sexy::DSoundInstance* MakeInstance(Sexy::DSoundManager* manager, int id)
{
	int args[] = { 0, id };
	Register r = {};
	r.ecx = (int)manager;
	r.esp = (int)args;
	callbacks.at(0x5C7650)(r);
	CHECK(r.eip == 104);
	return (Sexy::DSoundInstance*)r.eax;
}

static void ReleaseSources(Sexy::DSoundManager* manager)
{
	Register r = {};
	r.ecx = (int)manager;
	callbacks.at(0x5C77B0)(r);
	CHECK(!r.eip && !ModSoundManager::gPages.contains(manager));
	for (int i = 0; i < 256; ++i)
		ReleaseSlot(manager, i);
	CHECK(!manager->GetFreeSoundId() && QuerySound(manager, 0x5C6C90) == 0);
}

static void TestSoundPages(Sexy::DSoundManager* manager, int& missing, int& a, int& alias)
{
	using namespace ModSoundManager;
	CHECK(missing == 256 && QuerySound(manager, 0x5C6C90) == 258);
	auto firstPage = FindPage(manager, 256);
	CHECK(firstPage && firstPage->mBaseVolumes[0] == 1.0 && firstPage->mBasePans[0] == 0);
	CHECK(!MakeInstance(manager, -1) && !MakeInstance(manager, 258) && !MakeInstance(manager, INT_MAX));
	CHECK(!manager->LoadSound(UINT_MAX, std_string_PVZ("bad")));
	manager->ReleaseSound(UINT_MAX);
	CHECK(!manager->LoadSound(258, std_string_PVZ("bad-lock")));
	CHECK(sources.back().releases == 1 && manager->GetFreeSoundId() == 258);
	CHECK(!manager->LoadSound(258, std_string_PVZ("bad-sample")));
	CHECK(LoadNamed(manager, "bad-sample") == -1 && LoadNamed(manager, "bad-sample") == -1);
	CHECK(LoadNamed(manager, "unique") == 511 && LoadNamed(manager, "unique") == 511);
	CHECK(QuerySound(manager, 0x5C6C90) == 259);
	manager->ReleaseSound(511);
	CHECK(!MakeInstance(manager, 511));

	for (int id = 258; id < 1280; ++id)
	{
		auto path = "sounds/test" + std::to_string(id);
		CHECK(resources.LoadNewSound(path.c_str()) == id);
	}
	CHECK(manager->GetFreeSoundId() == 1280 && QuerySound(manager, 0x5C6C90) == 1280);
	CHECK(FindPage(manager, 256) == firstPage && gPages.at(manager).size() == 4);
	auto loaded = Sources(manager);
	CHECK(!loaded.empty() && loaded.back().mId == 1279);
	auto old = manager->mSourceSounds[0], staged = firstPage->mSourceSounds[0];
	auto name = std::string(firstPage->mSourceFileNames[0].c_str());
	firstPage->mSourceDataSizes[0] = 777;
	CHECK(!SwapBuffers(manager, 0, 1280) && !SwapBuffers(manager, 0, -1));
	CHECK(SwapBuffers(manager, 256, 0) && firstPage->mSourceSounds[0] == old);
	CHECK(manager->mSourceSounds[0] == staged && manager->mSourceDataSizes[0] == 777);
	CHECK(name == firstPage->mSourceFileNames[0].c_str() && SwapBuffers(manager, 0, 256));
	CHECK(firstPage->mSourceSounds[0] == staged && firstPage->mSourceDataSizes[0] == 777);
	firstPage->mSourceDataSizes[0] = 640;
	CHECK(LoadNamed(manager, "mods\\First\\sounds\\test1024") == 1024);
	CHECK(manager->LoadSound(1000000, std_string_PVZ("sparse")) && gPages.at(manager).size() == 5);
	CHECK(manager->GetFreeSoundId() == 1280 && QuerySound(manager, 0x5C6C90) == 1281);
	manager->ReleaseSound(1000000);
	CHECK(LoadNamed(manager, "another") == 1535);
	CHECK(gPages.at(manager).size() == 6 && !FindPage(manager, 1536));

	Fixture<Sexy::DSoundManager> other;
	auto secondManager = other.get(TestSoundVTable);
	CHECK(!secondManager->LoadSound(0, std_string_PVZ("bad-lock")));
	CHECK(sources.back().releases == 1 && secondManager->GetFreeSoundId() == 0);
	CHECK(!IsValid(secondManager, 256) && secondManager->LoadSound(256, std_string_PVZ("different")));
	CHECK(FindPage(secondManager, 256) != firstPage && QuerySound(secondManager, 0x5C6C90) == 1);
	ReleaseSources(secondManager);
	CHECK(missing == 256 && firstPage->mSourceSounds[0]);

	for (int id : { 256, 257, 511, 512, 1024, 1279, 1535 })
	{
		auto page = FindPage(manager, id);
		for (int address : { 0x5C6CD0, 0x5C6CF0 })
		{
			int args[] = { 0, id };
			Register r = {};
			r.esp = (int)args;
			r.ecx = (int)manager;
			callbacks.at(address)(r);
			CHECK(!r.eip && r.ecx == (int)page && args[1] == id % 256);
			if (address == 0x5C6CD0) page->mBaseVolumes[args[1]] = 0.75;
			else page->mBasePans[args[1]] = -id;
		}
		auto instance = MakeInstance(manager, id);
		CHECK(instance && instance == manager->mPlayingSounds[0] && instance->mSoundManagerP == manager);
		CHECK(instance->mSourceSoundBuffer == page->mSourceSounds[id % 256]);
		CHECK(instance->mBaseVolume == 0.75 && instance->mBasePan == -id);
		delete instance;
		manager->mPlayingSounds[0] = nullptr;
		app->PlaySample(id);
		CHECK(sampleId == id);
	}
	auto source = (TestSource*)firstPage->mSourceSounds[0];
	source->duplicate = nullptr;
	CHECK(!MakeInstance(manager, 256) && !manager->mPlayingSounds[0]);
	source->duplicate = source;
	for (int i = 0; i < 32; ++i) CHECK(MakeInstance(manager, 256 + i));
	CHECK(!MakeInstance(manager, 1024));
	for (auto& channel : manager->mPlayingSounds)
	{
		delete channel;
		channel = nullptr;
	}

	// Low-level calls use the same page whether the manager is passed in ECX or on the stack.
	for (int address : { 0x5C5A30, 0x5C62D0, 0x5C73B0, 0x5C5E80, 0x5C6110, 0x5C6D60, 0x5C70C0 })
	{
		bool stream = address == 0x5C5E80 || address == 0x5C6110;
		bool cache = address == 0x5C70C0;
		bool write = cache || address == 0x5C6D60;
		int id = write ? 1025 : 1281;
		int args[] = { 0, stream ? id : (int)manager, id, 123 };
		Register r = {};
		r.esp = (int)args;
		r.ecx = cache ? id : (int)manager;
		callbacks.at(address)(r);
		CHECK(!r.eip && (stream ? r.ecx : args[1]) == (int)FindPage(manager, id));
		CHECK((cache ? r.ecx : stream ? args[1] : args[2]) == 1);
		if (stream) args[1] = -1;
		else { args[1] = (int)manager; args[2] = -1; }
		r.ecx = cache ? -1 : (int)manager;
		callbacks.at(address)(r);
		CHECK(!r.eax && r.eip == (stream ? 104 : write ? 108 : 112));
	}
	// Release, refill the hole with another source and restore the original registration.
	CHECK(manager->LoadSound(256, std_string_PVZ("replacement")));
	CHECK(missing == -1 && !TestNativeAudio::table[NUM_FOLEY].mSfxID[0]);
	CHECK(resources.LoadNewSound("sounds/missing.ogg") == 1280 && missing == 1280);
	CHECK(TestNativeAudio::table[NUM_FOLEY].mSfxID[0] == &missing);
	manager->ReleaseSound(512);
	CHECK(!MakeInstance(manager, 512) && manager->GetFreeSoundId() == 512);
	CHECK(resources.LoadNewSound("sounds/test512") == 512);
	ReleaseSources(manager);
	CHECK(a == -1 && alias == -1 && missing == -1 && gPages.empty());
	CHECK(!TestNativeAudio::table[NUM_FOLEY + 1].mSfxID[0]);
	CHECK(resources.LoadNewSound("sounds/a") == 0 && !a && !alias);
	ReleaseSources(manager);
	for (auto& source : sources) CHECK(source.releases == 1);
	puts("PASS: 1280 sources, sparse IDs, native channel ownership, 7 codec/cache paths, reuse and cleanup");
}
