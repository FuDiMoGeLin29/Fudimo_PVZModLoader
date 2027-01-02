#include "LoadImageHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../PtrAPI.h"
#include "ModResourceFiles.h"

namespace
{
	template<class Signature>
	Signature ResourceFunction(uintptr_t address)
	{
		return reinterpret_cast<Signature>(address);
	}
}
#include "DirectResourceHooks.inl"
#include "SharedArchives.inl"
#include "SharedImages.inl"
#include "ResourceReload.inl"

namespace
{
	// 1051 字符串前 4 字节是容器自身的状态，仅交换字符存储、长度和容量。
	void QualifyResource(std_string_PVZ& path, const ModInformation& mod)
	{
		if (!ModResourceFiles::IsRelative(path.c_str())) return;
		auto name = ModResourceFiles::Qualify(mod, path.c_str());
		std_string_PVZ local(name.c_str());
		std::swap_ranges(path.data + 4, path.data + sizeof(path.data), local.data + 4);
		std::swap(path._Mysize, local._Mysize);
		std::swap(path._Myres, local._Myres);
	}
}

void LoadImageHook::Init()
{
	InstallDirectResourceHooks();
	InstallSharedArchives();
	InstallSharedImages();
	ModResourcePacks::gRuntime = &gGameResources;

	// ParseCommonResource 已拼好默认目录与文件名，尚未复制到 BaseRes::mPath。
	HookBegin((LPVOID)0x5B4364, [](Register& reg) {
		if (auto mod = ModResourceFiles::gOwner)
			QualifyResource(*(std_string_PVZ*)reg.eax, *mod);
		});

	// 只改传给 ReanimationLoadDefinition 的临时路径，保留原动画名和存档标识。
	DataArrayHooks::Installer animations;
	animations.ReplaceCall(0x4736CA, 0x4715F0, [](Register& reg) {
		auto owner = AnimationOwner(reinterpret_cast<ReanimationParams*>(reg.edi)->mReanimationType);
		auto& file = *reinterpret_cast<std_string_PVZ*>(reg.eax);
		if (owner) QualifyResource(file, *owner);
		reg.eax = LoadAnimation(owner, file, reinterpret_cast<ReanimatorDefinition*>(reg.esi));
	});
	if (!animations.Finish())
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Animation file routing unavailable");

	// 1051 PakInterface::FOpen 用 ebx 生成包内键，原始路径另存于栈。
	// 例如 mods\A\aaa\bbb\c.png 在包内仍然叫 aaa\bbb\c.png。
	HookBegin((LPVOID)0x5D864A, [](Register& reg) {
		auto caller = ModResourcePacks::Active() ? FileCaller((const uintptr_t*)reg.ebp) : nullptr;
		reg.ebx = (int)ModResourceFiles::PakName((const char*)reg.ebx, gModManager->getMods(), caller);
		});
	// 0x5D8721 仅在 r、rb、rt 查包未命中时到达。执行两条 mov 后，
	// ebx 为原始路径，esi 为打开模式。命中包和写文件的分支均不经过这里。
	HookBegin((LPVOID)0x5D8721, [](Register& reg) {
		auto caller = FileCaller((const uintptr_t*)reg.ebp);
		reg.ebx = (int)ModResourceFiles::Resolve((const char*)reg.ebx, gModManager->getMods(), caller);
		}, OriginalCodeLocation_Front);

	HookBegin((LPVOID)0x47D963, [](Register& reg) {
		auto resources = (Sexy::ResourceManager*)reg.edi;
		auto app = ReadPtr(LawnApp*, 0x6A9EC0);
		for (auto& image : gModManager->getNewImages())
		{
			auto mod = gModManager->getModInformation(image.mModId.c_str());
			if (!mod || !image.mReturnNewImage) continue;
			ModResourceFiles::Scope scope(*mod);
			const char* name = image.mImageIdOrFilename.c_str();
			if (image.mIsUseFilename)
				*image.mReturnNewImage = (Sexy::Image*)app->GetImage(name, true);
			else
				*image.mReturnNewImage = (Sexy::Image*)resources->GetImageThrow(name);
			TrackImage(*image.mReturnNewImage);
		}
		});
}
