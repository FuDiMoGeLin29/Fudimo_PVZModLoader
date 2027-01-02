// 1051 的原版资源入口。只在从已登记的 Mod DLL 直接调用时切换目录上下文。
// __fastcall 保留原版 thiscall 的 ECX 和全部栈参数，空闲的 EDX 用来传递 Mod。
namespace
{
	// A vanilla animation can be requested from inside a Mod callback. Its image
	// cache and file lookups belong to the animation, not the requesting callback.
	thread_local const ModInformation* gAnimationOwner = nullptr;

	const ModInformation* AnimationOwner(int type)
	{
		if (type >= NUM_REANIMS)
			for (const auto& mod : gModManager->getMods())
				if ((unsigned)(type - mod.mNewReanimationStartType) < (unsigned)mod.mNewReanimationCount)
					return &mod;
		return nullptr;
	}

	bool LoadAnimation(const ModInformation* owner, std_string_PVZ& name, ReanimatorDefinition* target)
	{
		ModResourceFiles::Scope scope(owner);
		struct Reset
		{
			const ModInformation* mPrevious;
			~Reset() { gAnimationOwner = mPrevious; }
		} reset{ gAnimationOwner };
		gAnimationOwner = owner;
		return ReanimationLoadDefinition(name, target);
	}

	template<auto Function, bool Shared = false>
	void __stdcall EnterModResource(Register& reg)
	{
		auto caller = *(void**)reg.esp;
		const auto* mod = gModManager->getModByAddress(caller);
		if constexpr (Shared)
			if (!mod && gAnimationOwner && (uintptr_t)caller >= 0x400000 && (uintptr_t)caller < 0x700000)
				mod = gAnimationOwner;
		if (mod)
		{
			reg.edx = (int)mod;
			reg.eip = (int)Function;
		}
	}

	// 原调用已完成虚表派发。调用同一入口时，新的返回地址属于加载器，
	// 所以第二次经过入口直接执行原代码。作用域覆盖解码、递归加载和异常退出。
	template<uintptr_t Address, class Result, class... Args>
	Result __fastcall LoadForMod(void* self, const ModInformation* mod, Args... args)
	{
		ModResourceFiles::Scope scope(*mod);
		auto original = ResourceFunction<Result(__thiscall*)(void*, Args...)>(Address);
		return original(self, args...);
	}

	// GetSharedImage 和 SetSharedImage 共用文件名与 variant 建立的缓存键。
	// 修改临时路径即可，调用方传入的 const string 始终保持原值。
	template<uintptr_t Address, class... Args>
	Sexy::SharedImageRef* __fastcall SharedForMod(Sexy::SexyAppBase* app, const ModInformation* mod,
		Sexy::SharedImageRef* result, const std_string_PVZ* file, const std_string_PVZ* variant, Args... args)
	{
		ModResourceFiles::Scope scope(*mod);
		auto original = ResourceFunction<Sexy::SharedImageRef*(__thiscall*)(Sexy::SexyAppBase*, Sexy::SharedImageRef*,
			const std_string_PVZ*, const std_string_PVZ*, Args...)>(Address);
		auto name = ModResourceFiles::Qualify(*mod, file->c_str());
		std_string_PVZ path(name.c_str());
		auto image = original(app, result, &path, variant, args...);
		// 命中共享缓存时不会再次经过 GetImage 解码。
		if (image && LoadImageHook::mShareImages)
		{
			auto pixels = image->mUnsharedImage;
			if (!pixels && image->mSharedImage) pixels = image->mSharedImage->mImage;
			LoadImageHook::mPixels.Touch(pixels);
		}
		return image;
	}

	// DSoundManager 在打开文件前就按文件名查找已加载的音效和磁盘缓存。
	template<uintptr_t Address, class Result, class... Args>
	Result __fastcall SoundForMod(void* self, const ModInformation* mod, Args... args, const std_string_PVZ* file)
	{
		ModResourceFiles::Scope scope(*mod);
		auto original = ResourceFunction<Result(__thiscall*)(void*, Args..., const std_string_PVZ*)>(Address);
		auto name = ModResourceFiles::Qualify(*mod, file->c_str());
		ModResourceFiles::StripSoundExtension(name);
		std_string_PVZ path(name.c_str());
		return original(self, args..., &path);
	}

	// ReadBufferFromFile 是 ret 16，四个参数都在栈上。
	bool __fastcall ReadBufferForMod(void*, const ModInformation* mod, Sexy::SexyAppBase* app,
		const std_string_PVZ* file, Sexy::Buffer* buffer, bool dontWriteToDemo)
	{
		ModResourceFiles::Scope scope(*mod);
		auto original = ResourceFunction<bool(__stdcall*)(Sexy::SexyAppBase*, const std_string_PVZ*, Sexy::Buffer*, bool)>(0x54AC80);
		return original(app, file, buffer, dontWriteToDemo);
	}

	// ImageLib::GetImage 是 cdecl，调用方负责清理两个栈参数。
	void __stdcall LoadImageLibForMod(Register& reg)
	{
		auto args = (uintptr_t*)reg.esp;
		auto mod = gModManager->getModByAddress((void*)args[0]);
		if (!mod) return;
		ModResourceFiles::Scope scope(*mod);
		auto original = ResourceFunction<ImageLib::Image*(__cdecl*)(const std_string_PVZ*, bool)>(0x5D04D0);
		reg.eax = (int)original((const std_string_PVZ*)args[1], (args[2] & 0xFF) != 0);
		reg.eip = Asm_Ret();
	}

	// PakInterface::FOpen 保留 EBP。六个 p_fopen 包装函数都先 push esi，
	// 再压入打开模式和文件名，故调用者返回地址位于 EBP + 0x14。
	// 只识别已核对的返回点，不在栈中搜索疑似 DLL 地址。
	const ModInformation* FileCaller(const uintptr_t* frame)
	{
		uintptr_t caller = frame[1];
		switch (caller)
		{
		case 0x4439B0: // Definition
		case 0x45A150: // Music
		case 0x5439C0: // SexyAppBase
		case 0x5A1700: // XMLParser
		case 0x5C5430: // DSoundManager
		case 0x5CC130: // ImageLib
			caller = frame[5];
			break;
		}
		return gModManager->getModByAddress((void*)caller);
	}

	void InstallDirectResourceHooks()
	{
		using Path = const std_string_PVZ*;
		HookBegin((LPVOID)0x5548E0, EnterModResource<LoadForMod<0x5548E0, Sexy::DDImage*, Path, bool>>);
		HookBegin((LPVOID)0x555270, EnterModResource<SharedForMod<0x555270, Sexy::DDImage*, bool*>, true>);
		HookBegin((LPVOID)0x555520, EnterModResource<SharedForMod<0x555520, bool*>, true>);
		HookBegin((LPVOID)0x5D04D0, LoadImageLibForMod);
		HookBegin((LPVOID)0x54AC80, EnterModResource<ReadBufferForMod>);
		// ParseResourcesFile 的 ECX 为路径，资源管理器指针在栈上。
		HookBegin((LPVOID)0x5B6A20, EnterModResource<LoadForMod<0x5B6A20, bool, Sexy::ResourceManager*>>);
		HookBegin((LPVOID)0x5C6710, EnterModResource<SoundForMod<0x5C6710, bool, int>>);
		HookBegin((LPVOID)0x5C6B90, EnterModResource<SoundForMod<0x5C6B90, int>>);
		HookBegin((LPVOID)0x5C8A10, EnterModResource<LoadForMod<0x5C8A10, bool, int, Path>>);
	}
}
