#include "SharedImagePixels.h"
#include "../PVZ/SexyAppFramework/DDImage.h"
#include "../PVZ/SexyAppFramework/DDInterface.h"

namespace
{
	using PixelImage = Sexy::MemoryImage;
	using ImageRegister = HookAsm::Register;
	thread_local bool gDecodingReplacement = false;
	auto& gPixels = LoadImageHook::mPixels;
	constexpr uintptr_t MemoryImageTable = 0x6724A4, DDImageTable = 0x67238C;
	static_assert(sizeof(PixelImage) == 0x6C && offsetof(PixelImage, mBits) == 0x38);

	uintptr_t ImageTable(const Sexy::Image* image)
	{
		uintptr_t table;
		std::memcpy(&table, image, sizeof(table));
		return table;
	}

	void TrackImage(Sexy::Image* image, const ModInformation* owner = ModResourceFiles::gOwner)
	{
		// 打图集后，轨道的 mImage 可能只是从 1 开始的图集编号。
		if (gDecodingReplacement || !LoadImageHook::mShareImages || reinterpret_cast<uintptr_t>(image) < 0x10000) return;
		auto table = ImageTable(image);
		if (table == MemoryImageTable || table == DDImageTable)
			gPixels.Track(static_cast<PixelImage*>(image), owner);
	}

	bool CanStore(PixelImage* image)
	{
		auto table = ImageTable(image);
		if (table == DDImageTable)
		{
			auto dd = static_cast<Sexy::DDImage*>(image);
			if (dd->mLockCount || dd->mSurfaceSet) return false;
			if (dd->mSurface && !image->mBits && !image->mColorTable) return false;
		}
		else if (table != MemoryImageTable) return false;

		// 纹理上传后遗留的原生调色板有时只有 256 项，不能作为整张图读取。
		if ((image->mD3DData || image->mPurgeBits) && !image->mBits && !image->mColorTable) return false;
		// 新增动画允许引用原版资源，换出前排除这些图片。
		for (int i = 0; i < Sexy::RESOURCE_ID_MAX; ++i)
			if (Sexy::GetImageById(static_cast<Sexy::ResourceId>(i)) == image) return false;
		return true;
	}

	bool ReleaseTexture(PixelImage* image)
	{
		auto app = image->mApp;
		if (!image->mD3DData || !app || !app->mDDInterface) return true;
		if (app->mPrimaryThreadId != GetCurrentThreadId()) return false;
		// 清理共享图片时游戏按 DD、像素缓存的顺序加锁。拿不到 DD 锁就留到下次更新。
		static_assert(sizeof(Sexy::CritSect) == sizeof(CRITICAL_SECTION));
		auto lock = reinterpret_cast<CRITICAL_SECTION*>(&app->mDDInterface->mCritSect);
		if (!TryEnterCriticalSection(lock)) return false;
		app->Remove3DData(image);
		LeaveCriticalSection(lock);
		return true;
	}

	void TrackAnimation(const ReanimatorDefinition* definition)
	{
		for (int i = 0; i < definition->mTrackCount; ++i)
		{
			auto& track = definition->mTracks[i];
			Sexy::Image* previous = nullptr;
			for (int j = 0; j < track.mTransformCount; ++j)
			{
				auto image = track.mTransforms[j].mImage;
				if (image && image != previous) TrackImage(image);
				previous = image;
			}
		}
	}

	// 仅在 Mod 取得真实像素地址时固定。游戏、加载器和 SDL 的内部绘制允许再次换出。
	template<int StackBytes>
	void __stdcall ReadPixels(ImageRegister& r)
	{
		auto caller = *reinterpret_cast<uintptr_t*>(r.esp);
		bool expose = (caller < 0x400000 || caller >= 0x700000) &&
			gModManager->getModByAddress(reinterpret_cast<void*>(caller));
		if (!gPixels.Touch(reinterpret_cast<PixelImage*>(r.ecx), expose))
		{
			r.eax = 0;
			r.eip = Asm_Ret(StackBytes);
		}
	}

	void __stdcall UsePixels(ImageRegister& r)
	{
		gPixels.Touch(reinterpret_cast<PixelImage*>(r.ecx));
	}

	void __stdcall UseSource(ImageRegister& r)
	{
		gPixels.Touch(*reinterpret_cast<PixelImage**>(r.esp + 4));
	}

	void __stdcall UseEBX(ImageRegister& r)
	{
		gPixels.Touch(reinterpret_cast<PixelImage*>(r.ebx));
	}

	void __stdcall UseEDI(ImageRegister& r)
	{
		gPixels.Touch(reinterpret_cast<PixelImage*>(r.edi));
	}

	// The same GetImage path is used by ResourceManager, GetSharedImage and Mods.
	// Only retain the logical name, never a reference to a temporary std_string_PVZ.
	struct ImageOrigin
	{
		const ModInformation* mOwner;
		std::string mName;
		bool mAlpha;
	};
	std::mutex gOriginLock;
	std::map<PixelImage*, ImageOrigin> gOrigins;
	std::atomic<bool> gTrackOrigins = false;

	void __stdcall RememberImage(ImageRegister& r)
	{
		if (!r.eax || gDecodingReplacement || gModManager->getMods().empty()) return;
		auto path = *reinterpret_cast<const std_string_PVZ**>(r.esp + 0x9C);
		if (!path) return;
		try
		{
			auto image = reinterpret_cast<PixelImage*>(r.eax);
			auto name = ModResourceFiles::Normalize(path->c_str());
			auto owner = ModResourceFiles::SplitOwner(name, gModManager->getMods());
			if (!owner) owner = ModResourceFiles::gOwner;
			if (owner) TrackImage(image, owner);
			if (!ModResourceFiles::IsRelative(name.c_str())) return;
			ModResourcePacks::FoldPath(name);
			bool alpha = *reinterpret_cast<const BYTE*>(r.esp + 0xA0) != 0;
			std::lock_guard lock(gOriginLock);
			gOrigins.insert_or_assign(image, ImageOrigin{ owner, std::move(name), alpha });
		}
		catch (const std::bad_alloc&) { gTrackOrigins = false; }
	}

	void InstallSharedImages()
	{
		DataArrayHooks::Installer origins;
		origins.Add(0x554AEE, RememberImage);
		// DDImage also invokes MemoryImage's destructor. Create replaces its contents.
		auto remove = [](ImageRegister& r) {
			auto image = reinterpret_cast<PixelImage*>(r.ecx);
			if (LoadImageHook::mShareImages) gPixels.Remove(image);
			std::lock_guard lock(gOriginLock);
			gOrigins.erase(image);
		};
		origins.Add(0x590430, remove);
		origins.Add(0x592EE0, remove);
		origins.Add(0x571240, remove);
		gTrackOrigins = origins.Finish();
		if (!gTrackOrigins)
		{
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Image tracking unavailable. Restart to change loaded images.");
			return;
		}
		if (!Memory64::gHost.load()) return;
		gPixels.SetStoreCheck(CanStore);
		DataArrayHooks::Installer hooks;
		// ReanimationLoadDefinition 返回时轨道仍持有原始图片，之后图集会替换其中一部分。
		hooks.Add(0x4736CF, [](ImageRegister& r) {
			if ((r.eax & 0xFF) && reinterpret_cast<ReanimationParams*>(r.edi)->mReanimationType >= NUM_REANIMS)
				TrackAnimation(reinterpret_cast<ReanimatorDefinition*>(r.esi));
		});
		hooks.Add(0x471AE1, [](ImageRegister& r) {
			auto def = reinterpret_cast<ReanimatorDefinition*>(r.esi);
			if (!gReanimatorDefArray || gReanimatorDefCount <= NUM_REANIMS ||
				def < gReanimatorDefArray + NUM_REANIMS || def >= gReanimatorDefArray + gReanimatorDefCount) return;
			if (auto atlas = def->mReanimAtlas) TrackImage(atlas->mMemoryImage);
		});

		hooks.Add(0x56C560, [](ImageRegister& r) { gPixels.Remove(reinterpret_cast<PixelImage*>(r.esi)); });

		hooks.Add(0x592F20, ReadPixels<0>); // MemoryImage::GetBits
		hooks.Add(0x5712A0, ReadPixels<0>); // DDImage::GetBits
		hooks.Add(0x5925E0, ReadPixels<4>); // GetNativeAlphaData
		hooks.Add(0x592810, ReadPixels<0>); // GetRLAlphaData
		hooks.Add(0x592A70, ReadPixels<4>); // GetRLAdditiveData
		hooks.Add(0x5924D0, UsePixels); // CommitBits
		hooks.Add(0x592E10, UsePixels); // SetBits 同尺寸时直接复制到 mBits
		hooks.Add(0x5901D0, UseEBX);    // MemoryImage 拷贝构造
		hooks.Add(0x586230, UsePixels); // DDImage::WriteToCache
		hooks.Add(0x446FD0, UseSource); // FilterEffectDoLumSat
		hooks.Add(0x447190, [](ImageRegister& r) { gPixels.Touch(reinterpret_cast<PixelImage*>(r.esi)); });
		hooks.Add(0x512C60, UseEDI);    // FixPixelsOnAlphaEdgeForBlending
		hooks.Add(0x5B6C60, UseSource); // LoadAlphaGridImage
		hooks.Add(0x5B6EA0, [](ImageRegister& r) { gPixels.Touch(*reinterpret_cast<PixelImage**>(r.esp + 8)); });

		// SDL 已有纹理时可能完全不访问 GetBits。在 Graphics 入口记录实际绘制。
		auto drawEBX = [](ImageRegister& r) { gPixels.Draw(reinterpret_cast<PixelImage*>(r.ebx)); };
		auto drawSource = [](ImageRegister& r) { gPixels.Draw(*reinterpret_cast<PixelImage**>(r.esp + 4)); };
		hooks.Add(0x587150, drawEBX);    // DrawImage
		hooks.Add(0x587270, drawSource);
		hooks.Add(0x587490, drawEBX);    // DrawImageMirror
		hooks.Add(0x587520, [](ImageRegister& r) { gPixels.Draw(reinterpret_cast<PixelImage*>(r.edi)); });
		hooks.Add(0x5875B0, drawSource);
		hooks.Add(0x587630, [](ImageRegister& r) { gPixels.Draw(reinterpret_cast<PixelImage*>(r.edx)); });
		hooks.Add(0x5876B0, drawSource); // DrawImageF
		hooks.Add(0x587710, drawSource); // DrawTrianglesTex

		// 有些软件绘制分支先读调色板，再决定是否调用 GetBits。
		for (int address : { 0x594CF0, 0x594D60, 0x595360, 0x599520, 0x5997E0, 0x599B00,
			0x57A160, 0x57A490, 0x57A610, 0x581930, 0x5858C0, 0x5859F0, 0x57A3D0, 0x583AF0 })
			hooks.Add(address, UseSource);

		LoadImageHook::mShareImages = hooks.Finish();
		if (!LoadImageHook::mShareImages)
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Memory64: image hooks unavailable, keeping CPU pixels local");
	}
}

void LoadImageHook::Update()
{
	if (mShareImages) gPixels.Update(ReleaseTexture);
}
