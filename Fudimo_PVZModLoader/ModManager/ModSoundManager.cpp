#include "ModSoundManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/SexyAppFramework/DSoundManager.h"
#include <algorithm>
#include <atomic>
#include <climits>
#include <cstring>
#include <map>
#include <mutex>
#include <new>

namespace ModSoundManager
{
	using namespace HookAsm;
	using Sexy::DSoundManager;
	using Sexy::DSoundInstance;
	constexpr int SLOTS_PER_PAGE = _countof(DSoundManager::mSourceSounds);
	static_assert(SLOTS_PER_PAGE == 256 && sizeof(DSoundManager) == 0x30A0 && sizeof(DSoundInstance) == 0x38);
	static_assert(offsetof(DSoundManager, mSourceSounds) == 4 && offsetof(DSoundManager, mPlayingSounds) == 0x3008);
	static_assert(offsetof(DSoundManager, mDirectSound) == 0x3094 && offsetof(DSoundManager, mHaveFMod) == 0x3098);

	// 0～255 仍在原对象中。额外的页只存音效源，沿用 1051 解码和缓存函数读写的字段偏移。
	// 不构造第二个 DSoundManager，不持有设备，也不复制原对象中的字符串或播放通道。
	struct SoundPage
	{
		unsigned char mReserved[offsetof(DSoundManager, mSourceSounds)];
		decltype(DSoundManager::mSourceSounds) mSourceSounds = {};
		decltype(DSoundManager::mSourceFileNames) mSourceFileNames;
		unsigned char mUnusedPrimary[sizeof(DSoundManager::mPrimaryBuffer)];
		decltype(DSoundManager::mSourceDataSizes) mSourceDataSizes = {};
		decltype(DSoundManager::mBaseVolumes) mBaseVolumes;
		decltype(DSoundManager::mBasePans) mBasePans = {};
		unsigned char mUnusedChannels[offsetof(DSoundManager, mDirectSound) - offsetof(DSoundManager, mPlayingSounds)];
		void* mDirectSound;
		bool mHaveFMod;

		explicit SoundPage(const DSoundManager& theManager) :
			mDirectSound(theManager.mDirectSound), mHaveFMod(theManager.mHaveFMod)
		{
			std::fill_n(mBaseVolumes, SLOTS_PER_PAGE, 1.0);
		}

		SoundPage(const SoundPage&) = delete;
		SoundPage& operator=(const SoundPage&) = delete;

		~SoundPage()
		{
			// 单独 ReleaseSound 的位置已被原版清零。这里只释放仍然持有的源缓冲。
			for (auto aSource : mSourceSounds)
				if (aSource) static_cast<IUnknown*>(aSource)->Release();
		}
	};

	static_assert(offsetof(SoundPage, mSourceSounds) == 0x4 && offsetof(SoundPage, mSourceFileNames) == 0x404);
	static_assert(offsetof(SoundPage, mSourceDataSizes) == 0x2008 && offsetof(SoundPage, mBaseVolumes) == 0x2408);
	static_assert(offsetof(SoundPage, mBasePans) == 0x2C08 && offsetof(SoundPage, mDirectSound) == 0x3094);
	static_assert(offsetof(SoundPage, mHaveFMod) == 0x3098);

	// 按管理器分开保存。显式指定较大的编号时只为该页分配存储，已分配的页地址保持不变。
	using Pages = std::map<int, SoundPage>;
	static std::map<Sexy::SoundManager*, Pages> gPages;
	static std::mutex gPageLock;
	static OnReleased gReleased = nullptr;
	static bool gReady = false;
	// Only enumerate a manager that has actually used the 1051 DirectSound loader.
	static std::atomic<DSoundManager*> gObserved{ nullptr };

	static SoundPage* FindPage(Sexy::SoundManager* theManager, int theId)
	{
		if (theId < SLOTS_PER_PAGE || theId == INT_MAX) return nullptr;
		std::lock_guard aLock(gPageLock);
		auto aManager = gPages.find(theManager);
		if (aManager == gPages.end()) return nullptr;
		auto aPage = aManager->second.find(theId / SLOTS_PER_PAGE);
		return aPage != aManager->second.end() ? &aPage->second : nullptr;
	}

	void* GetSourcePage(DSoundManager* theManager, int theId)
	{
		if (!theManager || theId < 0) return nullptr;
		if (theId < SLOTS_PER_PAGE) return theManager;
		return FindPage(theManager, theId);
	}

	static SoundPage* LoadPage(DSoundManager* theManager, int theId)
	{
		if (!gReady || theId < SLOTS_PER_PAGE || theId == INT_MAX) return nullptr;
		try
		{
			std::lock_guard aLock(gPageLock);
			return &gPages[theManager].try_emplace(theId / SLOTS_PER_PAGE, *theManager).first->second;
		}
		catch (const std::bad_alloc&)
		{
			return nullptr;
		}
	}

	bool IsValid(Sexy::SoundManager* theManager, int theId)
	{
		if (!theManager || theId < 0) return false;
		if (theId < SLOTS_PER_PAGE) return true;
		auto aPage = FindPage(theManager, theId);
		return aPage && aPage->mSourceSounds[theId % SLOTS_PER_PAGE];
	}

	// GetFreeSoundId 从低位开始找，LoadSound(name) 则从页尾向前找。
	template<class T>
	static int FreeSlot(const T& thePage, bool theReverse)
	{
		for (int i = 0; i < SLOTS_PER_PAGE; ++i)
		{
			int anIndex = theReverse ? SLOTS_PER_PAGE - 1 - i : i;
			if (!thePage.mSourceSounds[anIndex]) return anIndex;
		}
		return -1;
	}

	static int FreeId(DSoundManager* theManager, bool theReverse)
	{
		int anIndex = FreeSlot(*theManager, theReverse);
		if (anIndex >= 0 || !gReady) return anIndex;

		int aNumber = 1;
		std::lock_guard aLock(gPageLock);
		auto anOwner = gPages.find(theManager);
		if (anOwner != gPages.end())
		{
			for (auto& [aPageNumber, aPage] : anOwner->second)
			{
				if (aPageNumber != aNumber) break;
				anIndex = FreeSlot(aPage, theReverse);
				if (anIndex >= 0) return aNumber * SLOTS_PER_PAGE + anIndex;
				++aNumber;
			}
		}
		if (aNumber > INT_MAX / SLOTS_PER_PAGE) return -1;
		return aNumber * SLOTS_PER_PAGE + (theReverse ? SLOTS_PER_PAGE - 1 : 0);
	}

	template<class T>
	static int FindFile(const T& thePage, const char* theName)
	{
		// 原版 LoadSound 在解码前就写文件名，加载失败或 ReleaseSounds 后不能命中残留名字。
		for (int i = 0; i < SLOTS_PER_PAGE; ++i)
			if (thePage.mSourceSounds[i] && !strcmp(thePage.mSourceFileNames[i].c_str(), theName))
				return i;
		return -1;
	}

	static int LoadByName(DSoundManager* theManager, const std_string_PVZ& theFile)
	{
		auto aName = theFile.c_str();
		if (!*aName) return -1;
		int anId = FindFile(*theManager, aName);
		if (anId >= 0) return anId;

		{
			std::lock_guard aLock(gPageLock);
			auto anOwner = gPages.find(theManager);
			if (anOwner != gPages.end())
			{
				for (auto& [aPageNumber, aPage] : anOwner->second)
				{
					int anIndex = FindFile(aPage, aName);
					if (anIndex >= 0) return aPageNumber * SLOTS_PER_PAGE + anIndex;
				}
			}
		}
		anId = FreeId(theManager, true);
		return anId >= 0 && theManager->LoadSound(anId, theFile) ? anId : -1;
	}

	std::vector<SoundSource> Sources(Sexy::SoundManager* theManager)
	{
		std::vector<SoundSource> result;
		if (!theManager || gObserved.load() != theManager) return result;
		auto collect = [&](const auto& page, int base) {
			for (int i = 0; i < SLOTS_PER_PAGE; ++i)
			{
				if (!page.mSourceSounds[i]) continue;
				auto name = page.mSourceFileNames[i].c_str();
				if (name && *name) result.push_back({ base + i, name });
			}
		};
		std::lock_guard lock(gPageLock);
		collect(*static_cast<DSoundManager*>(theManager), 0);
		auto it = gPages.find(theManager);
		if (it != gPages.end())
			for (const auto& [number, page] : it->second) collect(page, number * SLOTS_PER_PAGE);
		return result;
	}

	bool SwapBuffers(Sexy::SoundManager* theManager, int theId, int theStagedId)
	{
		if (!theManager || gObserved.load() != theManager || theId < 0 || theStagedId < 0 || theId == theStagedId)
			return false;
		std::lock_guard lock(gPageLock);
		struct Slot { void** buffer; unsigned long* size; };
		auto slot = [&](int id) -> Slot {
			auto at = [i = id % SLOTS_PER_PAGE](auto& page) -> Slot {
				return { &page.mSourceSounds[i], &page.mSourceDataSizes[i] };
			};
			if (id < SLOTS_PER_PAGE) return at(*static_cast<DSoundManager*>(theManager));
			auto owner = gPages.find(theManager);
			if (owner == gPages.end()) return {};
			auto page = owner->second.find(id / SLOTS_PER_PAGE);
			if (page == owner->second.end()) return {};
			return at(page->second);
		};
		auto a = slot(theId), b = slot(theStagedId);
		if (!a.buffer || !b.buffer || !*a.buffer || !*b.buffer) return false;
		std::swap(*a.buffer, *b.buffer);
		std::swap(*a.size, *b.size);
		return true;
	}

	static int Count(DSoundManager* theManager)
	{
		auto aCount = [](const auto& thePage) {
			int n = 0;
			for (auto aSource : thePage.mSourceSounds)
				if (aSource) ++n;
			return n;
		};
		int aResult = aCount(*theManager);
		std::lock_guard aLock(gPageLock);
		auto anOwner = gPages.find(theManager);
		if (anOwner != gPages.end())
			for (auto& aPage : anOwner->second)
				aResult += aCount(aPage.second);
		return aResult;
	}

	static DSoundInstance* GetInstance(DSoundManager* theManager, int theId)
	{
		auto aPage = FindPage(theManager, theId);
		int anIndex = theId % SLOTS_PER_PAGE;
		if (!aPage || !aPage->mSourceSounds[anIndex]) return nullptr;

		// 实例在原版 32 个通道中播放，继续使用原版的音量、停止和空闲通道回收。
		int aChannel = theManager->FindFreeChannel();
		if (aChannel < 0) return nullptr;
		auto aSource = static_cast<IDirectSoundBuffer*>(aPage->mSourceSounds[anIndex]);
		auto anInstance = new (std::nothrow) DSoundInstance(theManager, aSource);
		if (!anInstance || !anInstance->mSoundBuffer)
		{
			delete anInstance;
			return nullptr;
		}
		theManager->mPlayingSounds[aChannel] = anInstance;
		anInstance->SetBasePan(aPage->mBasePans[anIndex]);
		anInstance->SetBaseVolume(aPage->mBaseVolumes[anIndex]);
		return anInstance;
	}

	static void ReleaseAll(DSoundManager* theManager)
	{
		auto current = theManager;
		gObserved.compare_exchange_strong(current, nullptr);
		if (gReleased) gReleased(theManager, -1);
		// 解锁后再释放 DirectSound 缓冲及文件名。
		decltype(gPages)::node_type aReleased;
		{
			std::lock_guard aLock(gPageLock);
			aReleased = gPages.extract(theManager);
		}
	}

	static void __stdcall ReleaseSound(Register& r)
	{
		auto aManager = (DSoundManager*)r.ecx;
		auto& anId = ((int*)r.esp)[1];
		if ((unsigned)anId < SLOTS_PER_PAGE)
		{
			if (gReleased && aManager->mSourceSounds[anId]) gReleased(aManager, anId);
			return;
		}
		if (auto aPage = FindPage(aManager, anId))
		{
			if (gReleased && aPage->mSourceSounds[anId % SLOTS_PER_PAGE]) gReleased(aManager, anId);
			// 原版 ReleaseSound 只访问 mSourceSounds 和 mSourceFileNames。
			r.ecx = (int)aPage;
			anId %= SLOTS_PER_PAGE;
		}
		else
			r.eip = Asm_Ret(4);
	}

	static void __stdcall SetBase(Register& r)
	{
		auto& anId = ((int*)r.esp)[1];
		// 与原版一样，允许在解码前先设置该编号的基础音量和声道平衡。
		if (auto aPage = LoadPage((DSoundManager*)r.ecx, anId))
		{
			r.ecx = (int)aPage;
			anId %= SLOTS_PER_PAGE;
		}
	}

	static void __stdcall LoadNumbered(Register& r)
	{
		auto aManager = (DSoundManager*)r.ecx;
		gObserved.store(aManager);
		auto& anId = ((int*)r.ebp)[2];
		if ((unsigned)anId < SLOTS_PER_PAGE) return;
		auto aPage = LoadPage(aManager, anId);
		if (!aPage) return; // 原版的无符号边界检查返回 false。

		// 0x5C6750～0x5C676B 先检查编号，再在真正的管理器上虚调用 ReleaseSound。
		// 之后复用原版加载函数。它会多次从 [ebp+8] 重读编号，全部改用页内下标。
		aManager->ReleaseSound(anId);
		anId %= SLOTS_PER_PAGE;
		r.esi = anId;
		r.edi = ((int*)r.ebp)[3];
		r.ebx = (int)aPage;
		r.eip = 0x5C676C;
	}

	// 解码器可能创建了 DirectSound 缓冲，随后 Lock 或 Unlock 失败。
	// 此时原版会留下非空的源指针，导致下一次查找误命中，同时永久占用该编号。
	static void __stdcall FinishLoad(Register& r)
	{
		if (r.eax & 0xFF) return;
		unsigned int anIndex = ((unsigned int*)r.ebp)[2];
		if (anIndex >= SLOTS_PER_PAGE) return;
		// 此处 EBX 可能是原管理器或额外的源页，二者的源数组偏移相同。
		auto aSources = (void**)(r.ebx + offsetof(SoundPage, mSourceSounds));
		if (aSources[anIndex])
		{
			static_cast<IUnknown*>(aSources[anIndex])->Release();
			aSources[anIndex] = nullptr;
		}
	}

	// 直接调用 LoadWAVSound 等函数不会经过 LoadSound。统一转换这些入口的管理器和编号，
	// 也拦住会让原版无条件索引数组的无效编号。普通解码过程中传入的已经是页内下标。
	static void Route(Register& r, int& theManager, int& theId, int16_t theStackSize, bool theDecode)
	{
		if ((unsigned)theId < SLOTS_PER_PAGE) return;
		auto aManager = (DSoundManager*)theManager;
		auto aPage = theDecode ? LoadPage(aManager, theId) : FindPage(aManager, theId);
		if (!aPage || (!theDecode && !aPage->mSourceSounds[theId % SLOTS_PER_PAGE]))
		{
			r.eax = 0;
			r.eip = Asm_Ret(theStackSize);
			return;
		}
		if (theDecode && aPage->mSourceSounds[theId % SLOTS_PER_PAGE])
			aManager->ReleaseSound(theId);
		theManager = (int)aPage;
		theId %= SLOTS_PER_PAGE;
	}

	static void __stdcall DecodeFile(Register& r)
	{
		auto aStack = (int*)r.esp;
		Route(r, aStack[1], aStack[2], 12, true);
	}

	static void __stdcall DecodeStream(Register& r)
	{
		Route(r, r.ecx, ((int*)r.esp)[1], 4, true);
	}

	bool Init(OnReleased theCallback)
	{
		if (gReady) return false;
		// 先安装读取和回收路径，全部成功后才允许分配扩展编号。
		if (HookBegin((LPVOID)0x5C77B0, [](Register& r) { ReleaseAll((DSoundManager*)r.ecx); }) != ErrorOk ||
			HookBegin((LPVOID)0x5C6C20, ReleaseSound) != ErrorOk ||
			HookBegin((LPVOID)0x5C7650, [](Register& r) {
				// 原版这里是 ja 而非 jae，恰好为 256 时也会越界。
				int anId = ((int*)r.esp)[1];
				if ((unsigned)anId < SLOTS_PER_PAGE) return;
				r.eax = (int)GetInstance((DSoundManager*)r.ecx, anId);
				r.eip = Asm_Ret(4);
			}) != ErrorOk)
			return false;

		if (HookBegin((LPVOID)0x5C6CD0, SetBase) != ErrorOk || // SetBaseVolume
			HookBegin((LPVOID)0x5C6CF0, SetBase) != ErrorOk)   // SetBasePan
			return false;

		if (HookBegin((LPVOID)0x5C5A30, DecodeFile) != ErrorOk ||   // WAV
			HookBegin((LPVOID)0x5C5E80, DecodeStream) != ErrorOk || // FMod
			HookBegin((LPVOID)0x5C6110, DecodeStream) != ErrorOk || // OGG
			HookBegin((LPVOID)0x5C62D0, DecodeFile) != ErrorOk ||   // AU
			HookBegin((LPVOID)0x5C73B0, DecodeFile) != ErrorOk ||   // ReadFromSexyCache
			HookBegin((LPVOID)0x5C6D60, [](Register& r) {
				auto aStack = (int*)r.esp;
				Route(r, aStack[1], aStack[2], 8, false); // WriteWAV
			}) != ErrorOk ||
			HookBegin((LPVOID)0x5C70C0, [](Register& r) {
				Route(r, ((int*)r.esp)[1], r.ecx, 8, false); // WriteToSexyCache
			}) != ErrorOk)
			return false;

		// 入口处已经由 DirectResourceHooks 处理了各 Mod 的目录和缓存键。
		if (HookBegin((LPVOID)0x5C6B5F, FinishLoad) != ErrorOk ||
			HookBegin((LPVOID)0x5C6750, LoadNumbered) != ErrorOk ||
			HookBegin((LPVOID)0x5C6B9C, [](Register& r) {
				r.eax = LoadByName((DSoundManager*)r.ebp, *(std_string_PVZ*)r.ebx);
				r.eip = 0x5C6BFB;
			}) != ErrorOk ||
			HookBegin((LPVOID)0x5C6C90, [](Register& r) {
				r.eax = Count((DSoundManager*)r.ecx);
				r.eip = Asm_Ret();
			}) != ErrorOk ||
			HookBegin((LPVOID)0x5C6C70, [](Register& r) {
				r.eax = FreeId((DSoundManager*)r.ecx, false);
				r.eip = Asm_Ret();
			}) != ErrorOk)
			return false;

		gReleased = theCallback;
		gReady = true;
		return true;
	}
}
