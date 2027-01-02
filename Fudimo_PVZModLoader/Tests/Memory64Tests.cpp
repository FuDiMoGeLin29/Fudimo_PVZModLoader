// Build as Win32. Pass the absolute path to the x64 Fudimo_Memory64.exe.
#include "../ModManager/SharedMapTiles.h"
#include "../ModManager/SharedImagePixels.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <cwchar>
#include <thread>
#include <vector>

using namespace Memory64;
static_assert(sizeof(void*) == 4);
#define CHECK(test) do { if (!(test)) { std::printf("FAIL line %d: %s (error %lu)\n", __LINE__, #test, GetLastError()); return 1; } } while (0)

// The same cache as the game hooks, with standalone buffers owned by this test.
struct TestImage
{
	int mWidth = 64, mHeight = 32;
	bool mIsVolatile = false;
	void* mD3DData = nullptr;
	unsigned long *mBits = nullptr, *mColorTable = nullptr, *mNativeAlphaData = nullptr;
	unsigned char *mColorIndices = nullptr, *mRLAlphaData = nullptr, *mRLAdditiveData = nullptr;

	~TestImage()
	{
		delete[] mBits;
		delete[] mColorTable;
		delete[] mColorIndices;
		delete[] mNativeAlphaData;
		delete[] mRLAlphaData;
		delete[] mRLAdditiveData;
	}
};

static int ImageTests(IMemory64* storage)
{
	MEMORYSTATUSEX memory{ sizeof(memory) };
	CHECK(GlobalMemoryStatusEx(&memory));
	const uint64_t budget = ImageCache<TestImage>::ProcessBudget();
	CHECK(budget == (memory.ullTotalVirtual > (2ULL << 30) ? 2048ULL : 1024ULL) * 1024 * 1024);
	std::printf("PASS image budget: %llu MiB\n", budget >> 20);

	ImageCache<TestImage> cache;
	auto tick = [&] { cache.Update(); };
	auto idle = [&] { for (unsigned i = 0; i < cache.IdleTicks + 4; ++i) tick(); };
	constexpr int count = 64 * 32;
	Memory64Stats stats{};
	TestImage image, palette, native, hot;
	image.mBits = new unsigned long[count + 1]{};
	image.mBits[0] = 0x00112233;
	image.mBits[count - 1] = 0xFF00ABCD;
	image.mRLAlphaData = new unsigned char[count];
	image.mRLAdditiveData = new unsigned char[count];
	image.mNativeAlphaData = new unsigned long[count];
	palette.mColorTable = new unsigned long[256]{};
	palette.mColorIndices = new unsigned char[count]{};
	palette.mColorTable[255] = 0x80445566;
	palette.mColorIndices[count - 1] = 255;
	native.mNativeAlphaData = new unsigned long[count]{};
	native.mNativeAlphaData[1] = 0x44332211;
	hot.mBits = new unsigned long[count + 1]{};
	auto pinned = hot.mBits;
	for (auto texture : { &image, &palette, &native, &hot, &image }) cache.Track(texture);
	for (unsigned i = 1; i < cache.IdleTicks; ++i) tick();
	CHECK(image.mBits && palette.mColorTable && native.mNativeAlphaData);
	CHECK(cache.Touch(&hot));
	tick();
	CHECK(!image.mBits && !image.mRLAlphaData && !image.mRLAdditiveData && !image.mNativeAlphaData);
	CHECK(palette.mColorTable && native.mNativeAlphaData);
	tick();
	tick();
	CHECK(!palette.mColorTable && !palette.mColorIndices && !native.mNativeAlphaData && hot.mBits == pinned);
	CHECK(storage->GetStats(stats) && stats.mFrameBytes == 9 * count + 1024 && stats.mBlockCount == 3);
	CHECK(cache.Touch(&hot, true) && cache.Touch(&image) && cache.Touch(&palette) && cache.Touch(&native));
	CHECK(image.mBits[0] == 0x00112233 && image.mBits[count - 1] == 0xFF00ABCD && image.mBits[count] == 0x4BEEFADE);
	CHECK(palette.mColorTable[palette.mColorIndices[count - 1]] == 0x80445566);
	CHECK(native.mNativeAlphaData[1] == 0x44332211);
	CHECK(storage->GetStats(stats) && !stats.mFrameBytes && !stats.mBlockCount);
	image.mBits[0] = 42;
	palette.mIsVolatile = true;
	idle();
	CHECK(!image.mBits && !native.mNativeAlphaData && palette.mColorTable && hot.mBits == pinned);
	cache.Remove(&native); // destruction while cold
	// An atomic reload must retain its working pixels and return them to the cache on completion.
	CHECK(cache.HoldForReload(&image, true) && image.mBits && image.mBits[0] == 42);
	auto reloading = image.mBits;
	image.mBits[0] = 57;
	idle();
	CHECK(image.mBits == reloading && storage->GetStats(stats) && !stats.mFrameBytes);
	CHECK(cache.HoldForReload(&image, false));
	idle();
	CHECK(!image.mBits && storage->GetStats(stats) && stats.mBlockCount == 1);
	CHECK(cache.Touch(&image, true) && image.mBits[0] == 57);
	auto pixels = image.mBits;
	cache.Track(&image);
	idle();
	CHECK(pixels == image.mBits && storage->GetStats(stats) && !stats.mFrameBytes);
	cache.Remove(&image);
	cache.Track(&image); // same address, different lifetime
	idle();
	CHECK(!image.mBits);
	image.mBits = new unsigned long[count + 1]{ 77 };
	CHECK(cache.Touch(&image) && image.mBits[0] == 77); // replacement wins
	cache.Remove(&image);
	cache.Remove(&hot);
	cache.Remove(&palette);
	CHECK(storage->GetStats(stats) && !stats.mFrameBytes && !stats.mBlockCount);
	std::puts("PASS image pixels: idle, hot, reload, pinned, ARGB, palette, native, replacement, destruction");
	return 0;
}

// 以 3 张图为预算，在同一个游戏更新周期加载远多于预算的帧。
static int SequenceTests(IMemory64* storage)
{
	constexpr unsigned count = 64 * 32, bytes = (count + 1) * 4;
	TestImage frames[12];
	ImageCache<TestImage> cache(3 * bytes);
	Memory64Stats stats{};
	int owner = 0;
	for (unsigned i = 0; i < 12; ++i)
	{
		frames[i].mBits = new unsigned long[count + 1]{ i + 1 };
		cache.Track(frames + i, &owner);
		CHECK(frames[i].mBits && frames[i].mBits[0] == i + 1);
		if (i >= 3) CHECK(!frames[i - 3].mBits);
	}
	CHECK(storage->GetStats(stats) && stats.mBlockCount == 9);
	for (unsigned pass = 0; pass < 2; ++pass)
	{
		for (unsigned i = 0; i < 12; ++i)
		{
			auto& frame = frames[i];
			if (i >= 2) CHECK(frame.mBits); // 上一次 Update 已经预取
			CHECK(cache.Draw(&frame) && cache.Draw(&frame) && cache.Touch(&frame));
			CHECK(frame.mBits && frame.mBits[0] == i + 1 + pass);
			++frame.mBits[0];
			cache.Update();
			CHECK(storage->GetStats(stats) && stats.mBlockCount == 9);
		}
	}
	for (auto& image : frames) cache.Remove(&image);
	CHECK(storage->GetStats(stats) && !stats.mFrameBytes && !stats.mBlockCount);

	TestImage a, b, c, d, e;
	auto load = [&](TestImage& image, const void* group) {
		image.mBits = new unsigned long[count + 1]{ 100 };
		cache.Track(&image, group);
	};
	load(a, &owner);
	load(b, &owner);
	load(c, &owner);
	CHECK(cache.Touch(&a));
	load(d, &d);
	CHECK(a.mBits && !b.mBits && c.mBits && d.mBits); // 同一帧内的 LRU
	CHECK(cache.Touch(&b, true));
	auto pinned = b.mBits;
	CHECK(pinned && *pinned == 100);
	load(e, &d);
	CHECK(cache.Draw(&a) && cache.Draw(&c));
	cache.Update();
	CHECK(!d.mBits && b.mBits == pinned); // 不跨 Mod 预取
	CHECK(cache.Draw(&d) && cache.Draw(&e));
	cache.Remove(&a);
	cache.Remove(&b);
	cache.Remove(&c);
	cache.Remove(&d);
	cache.Remove(&e);
	CHECK(storage->GetStats(stats) && !stats.mBlockCount);
	std::puts("PASS image streaming: same-tick budget, LRU, two loops, read-ahead, pinning, owners");
	return 0;
}

static int ImageLifetimeTests(IMemory64* storage)
{
	constexpr unsigned count = 64 * 32, bytes = (count + 1) * 4;
	TestImage a, b, c, d;
	int owner = 0;
	auto load = [&](TestImage& image) { image.mBits = new unsigned long[count + 1]{ 123 }; };
	Memory64Stats stats{};
	{
		ImageCache<TestImage> cache(2 * bytes);
		for (auto p : { &a, &b, &c, &d }) { load(*p); cache.Track(p, &owner); }
		CHECK(cache.Draw(&a) && cache.Draw(&b) && !c.mBits);
		cache.Remove(&c); // 待预取对象被销毁，原地址复用
		load(c);
		c.mBits[0] = 456;
		cache.Track(&c, &owner);
		cache.Update();
		CHECK(c.mBits && c.mBits[0] == 456);
		for (auto p : { &a, &b, &c, &d }) cache.Remove(p);
	}
	CHECK(storage->GetStats(stats) && !stats.mBlockCount);
	{
		ImageCache<TestImage> cache(bytes);
		for (auto p : { &a, &b, &c, &d }) if (!p->mBits) load(*p);
		a.mD3DData = &a;
		cache.Track(&a);
		std::thread loader([&] { cache.Track(&b); });
		loader.join();
		CHECK(a.mBits && b.mBits); // 加载线程不能释放另一个线程的图片
		cache.Update();
		CHECK(!a.mBits && b.mBits && a.mD3DData);
		cache.Update([](TestImage*) { return false; }); // 渲染器忙，下一次再试
		CHECK(a.mD3DData && cache.Touch(&a));
		auto release = [](TestImage* image) { image->mD3DData = nullptr; return true; };
		cache.Update(release);
		CHECK(a.mD3DData && a.mBits && !b.mBits); // 已恢复，取消纹理回收
		cache.Track(&c);
		CHECK(!a.mBits && a.mD3DData);
		cache.Update(release);
		CHECK(!a.mD3DData);
		c.mIsVolatile = true;
		cache.Track(&d);
		CHECK(c.mBits && d.mBits);
		for (auto p : { &a, &b, &c, &d }) cache.Remove(p);
	}
	CHECK(storage->GetStats(stats) && !stats.mBlockCount);
	std::puts("PASS image lifetime: stale prediction, load thread, delayed texture release, volatile image");
	return 0;
}

// Opt-in test. Keep both Mods' blocks resident until every byte has been checked.
static int FullTransfer(IMemory64* a, IMemory64* b)
{
	constexpr unsigned windows = 528;
	constexpr uint64_t bytes = uint64_t(windows) * WindowSize;
	MEMORYSTATUSEX status{};
	status.dwLength = sizeof(status);
	CHECK(GlobalMemoryStatusEx(&status));
	CHECK(status.ullAvailPhys > (12ULL << 30) && status.ullAvailPageFile > (12ULL << 30));
	auto first = a->Allocate(bytes);
	auto second = b->Allocate(bytes);
	CHECK(first && second);
	std::vector<uint32_t> source(WindowSize / 4), dest(WindowSize / 4);
	for (unsigned pass = 0; pass < 2; ++pass)
	{
		for (unsigned i = 0; i < windows * 2; ++i)
		{
			if (i % 64 == 0)
			{
				CHECK(GlobalMemoryStatusEx(&status));
				CHECK(status.ullAvailPhys > (5ULL << 30) && status.ullAvailPageFile > (5ULL << 30));
			}
			auto storage = i % 2 == 0 ? a : b;
			auto id = i % 2 == 0 ? first : second;
			auto offset = uint64_t(i / 2) * WindowSize;
			std::memset(source.data(), i & 255, WindowSize);
			for (size_t j = 0; j < source.size(); j += 1024) source[j] = i * 1024 + j / 1024;
			if (pass == 0) CHECK(storage->Write(id, offset, source.data(), WindowSize));
			else CHECK(storage->Read(id, offset, dest.data(), WindowSize) && source == dest);
		}
		Memory64Stats stats{};
		CHECK(a->GetStats(stats) && stats.mModBytes == 2 * bytes && stats.mBlockCount == 2);
		std::printf("PASS: %s %llu bytes, two concurrent blocks, worker PID %u\n",
			pass ? "verified" : "wrote", stats.mModBytes, stats.mProcessId);
	}
	CHECK(a->Release(first) && b->Release(second));
	return 0;
}

int wmain(int argc, wchar_t** argv)
{
	CHECK(argc == 2 || (argc == 3 && std::wcscmp(argv[2], L"--full") == 0));
	CHECK(!Create(Kind::Mod, 4096));
	CHECK(!Start(L""));
	CHECK(Start(argv[1], [](const char* message, DWORD detail) { std::printf("%s %lu\n", message, detail); }));
	auto host = gHost.load();
	CHECK(host && host->Running() && !host->GetAccess(nullptr));
	int owners[2]{};
	auto a = host->GetAccess(&owners[0]);
	auto b = host->GetAccess(&owners[1]);
	CHECK(a && b && a != b && a == host->GetAccess(&owners[0]));
	Memory64Stats stats{};
	CHECK(a->GetStats(stats) && stats.mProcessId != 0 && !stats.mBlockCount);
	CHECK(ImageTests(a) == 0);
	CHECK(SequenceTests(a) == 0);
	CHECK(ImageLifetimeTests(a) == 0);
	HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, stats.mProcessId);
	BOOL wow64 = TRUE;
	CHECK(process && IsWow64Process(process, &wow64) && !wow64);

	constexpr uint64_t boundary = 1ULL << 32, size = boundary + (1ULL << 30) + 17;
	CHECK(!a->Allocate(0) && !a->Allocate(UINT64_MAX));
	auto id = a->Allocate(size);
	CHECK(id && a->GetSize(id) == size && !b->GetSize(id) && !b->Release(id));
	CHECK(a->GetStats(stats) && stats.mModBytes == size && stats.mBlockCount == 1);
	unsigned char byte = 123;
	CHECK(!b->Read(id, 0, &byte, 1) && !b->Write(id, 0, &byte, 1));
	CHECK(!a->Read(id, UINT64_MAX, &byte, 1) && !a->Write(id, size, &byte, 1));
	CHECK(!a->Read(id, size - 1, &byte, 2) && !a->Write(id, 0, nullptr, 1));
	CHECK(a->Read(id, size, nullptr, 0) && !a->Write(id, size + 1, nullptr, 0));
	CHECK(a->Write(id, 0, &byte, 1));
	CHECK(a->Read(id, size - 1, &byte, 1) && !byte);
	byte = 42;
	CHECK(a->Write(id, size - 1, &byte, 1));
	std::vector<unsigned char> data(WindowSize * 2 + 17), result(data.size());
	for (size_t i = 0; i < data.size(); ++i) data[i] = static_cast<unsigned char>(i ^ (i >> 11));
	CHECK(a->Write(id, boundary - 7, data.data(), UINT32(data.size())));
	CHECK(a->Read(id, boundary - 7, result.data(), UINT32(result.size())) && result == data);
	CHECK(a->Read(id, size - 1, &byte, 1) && byte == 42);
	CHECK(a->Read(id, 0, &byte, 1) && byte == 123);
	std::atomic<bool> ok = true;
	std::array<std::thread, 4> workers;
	for (unsigned i = 0; i < workers.size(); i++)
		workers[i] = std::thread([=, &ok] {
			for (unsigned j = 0; j < 64; j++)
			{
				unsigned value = i * 64 + j + 1, out = 0;
				auto offset = boundary + 64 * 1024 * 1024 + value * sizeof(value);
				if (!a->Write(id, offset, &value, sizeof(value)) ||
					!a->Read(id, offset, &out, sizeof(out)) || value != out) ok = false;
			}
		});
	for (auto& worker : workers) worker.join();
	CHECK(ok && a->Release(id) && !a->Release(id) && !a->Read(id, 0, &byte, 1));
	CHECK(a->GetStats(stats) && !stats.mModBytes && !stats.mBlockCount);

	// Simulate exhausted x86 address space by temporarily withholding the local
	// section handle. The x64 copy path must work across several relay windows.
	{
		auto block = Create(Kind::Mod, size);
		CHECK(block);
		auto local = std::exchange(block->mSection, nullptr);
		std::fill(result.begin(), result.end(), uint8_t{});
		CHECK(block->Transfer(boundary - 123, data.data(), UINT32(data.size()), true));
		CHECK(block->Transfer(boundary - 123, result.data(), UINT32(result.size()), false) && result == data);
		CHECK(!host->Relay(block->mId, size, &byte, 1, false));
		CHECK(!host->Relay(block->mId, 0, &byte, RelaySize + 1, false));
		block->mSection = local;
		std::fill(result.begin(), result.end(), uint8_t{});
		CHECK(block->Transfer(boundary - 123, result.data(), UINT32(result.size()), false) && result == data);
	}
	// Independent Mods can collectively exceed the 32-bit address range.
	{
		constexpr uint64_t chunk = 128ULL << 20;
		std::array<Memory64ID, 48> ids{};
		for (unsigned i = 0; i < ids.size(); ++i)
		{
			auto mod = (i & 1) ? a : b;
			ids[i] = mod->Allocate(chunk);
			CHECK(ids[i] && mod->Write(ids[i], chunk - sizeof(i), &i, sizeof(i)));
		}
		CHECK(a->GetStats(stats) && stats.mModBytes == chunk * ids.size() && stats.mBlockCount == ids.size());
		for (unsigned i = 0; i < ids.size(); ++i)
		{
			unsigned value = 0;
			auto mod = (i & 1) ? a : b;
			CHECK(mod->Read(ids[i], chunk - sizeof(value), &value, sizeof(value)) && value == i);
			CHECK(mod->Release(ids[i]));
		}
	}

	if (argc == 3) CHECK(FullTransfer(a, b) == 0);

	// Terrain definitions share one immutable block. Each match owns its edits,
	// including stable references a Mod retains while scrolling to a distant cell.
	MapTiles<int> first;
	first.Reset(65536);
	for (int i = 0; i < 65536; ++i) first.Edit(i) = i;
	first.Store();
	CHECK(a->GetStats(stats) && stats.mMapBytes == 65536 * sizeof(int) && stats.mBlockCount == 1);
	auto second = first;
	auto pinned = &second.Edit(41);
	*pinned = -10;
	for (int i = 65535; i >= 0; i -= 799) CHECK(second.Read(i) == i);
	second.Edit(65535) = -1;
	CHECK(&second.Edit(41) == pinned && first.Read(41) == 41 && second.Read(41) == -10);
	auto third = second;
	second.Edit(41) = -20;
	CHECK(third.Read(41) == -10 && third.Read(65535) == -1 && first.Read(65535) == 65535);
	second = first;
	CHECK(second.Read(41) == 41 && second.Read(65535) == 65535);
	second.Reset(54);
	CHECK(second.Read(41) == 0 && a->GetStats(stats) && stats.mBlockCount == 1);
	first.Reset(0);
	third.Reset(0);
	CHECK(a->GetStats(stats) && !stats.mMapBytes && !stats.mBlockCount);

	HANDLE archive = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 123456, nullptr);
	auto bytes = static_cast<unsigned char*>(MapViewOfFile(archive, FILE_MAP_WRITE, 0, 0, 0));
	CHECK(bytes);
	bytes[90001] = 250;
	auto file = Create(Kind::Archive, 123456, archive);
	UnmapViewOfFile(bytes);
	CloseHandle(archive);
	CHECK(file && file->Transfer(90001, &byte, 1, false) && byte == 250);
	CHECK(!file->Transfer(0, &byte, 1, true));
	CHECK(!host->Relay(file->mId, 0, &byte, 1, true));
	CHECK(host->Relay(file->mId, 90001, &byte, 1, false) && byte == 250);
	CHECK(a->GetStats(stats) && stats.mArchiveBytes == 123456 && stats.mBlockCount == 1);

	// Existing handles are independent of the server lifetime, even for sparse regions.
	auto survivor = Create(Kind::Mod, size);
	CHECK(survivor && survivor->Transfer(boundary + 1, &byte, 1, true));
	TestImage image;
	image.mBits = new unsigned long[64 * 32 + 1]{ 51 };
	ImageCache<TestImage> cache;
	cache.Track(&image);
	for (unsigned i = 0; i < cache.IdleTicks; ++i) cache.Update();
	CHECK(!image.mBits);
	Stop();
	CHECK(!gHost.load() && WaitForSingleObject(process, 2500) == WAIT_OBJECT_0);
	CHECK(cache.Touch(&image) && image.mBits[0] == 51);
	cache.Remove(&image);
	CloseHandle(process);
	CHECK(survivor->Transfer(boundary + 1, &byte, 1, false) && byte == 250);
	CHECK(survivor->Transfer(boundary + 999999, &byte, 1, true));
	CHECK(file->Transfer(90001, &byte, 1, false) && byte == 250);
	CHECK(Start(argv[1]));
	file.reset();
	survivor.reset();
	CHECK(gHost.load()->Stats(stats) && !stats.mBlockCount);
	Stop();
	std::puts("PASS Memory64: x86/x64, 5 GiB + 17, 4 GiB crossing, 6 GiB multi-Mod, relay, tiles, concurrency, isolation, archive, shutdown");
	return 0;
}
