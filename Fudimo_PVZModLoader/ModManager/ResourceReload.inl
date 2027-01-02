#include "ResourceUpdate.h"
#include "ModSoundManager.h"
#include "../PVZ/TodLib/TodCommon.h"

namespace
{
	const std::string& OwnerId(const ModInformation* mod)
	{
		static const std::string vanilla = "pvz";
		return mod ? mod->mModId : vanilla;
	}

	bool ReloadError(const char* kind, const std::string& path)
	{
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING,
			"Resource reload cancelled (%s): %s. Original assets retained.", kind, path.c_str());
		return false;
	}

	struct FreeAnimation
	{
		void operator()(ReanimatorDefinition* definition) const
		{
			if (definition->mTracks) ReanimationFreeDefinition(definition);
			delete definition;
		}
	};

	class GameResourceReload final : public IResourceReloadListener
	{
		using Definition = std::unique_ptr<ReanimatorDefinition, FreeAnimation>;
		using Image = std::unique_ptr<Sexy::DDImage>;
		std::map<PixelImage*, Image> mImages;
		std::map<PixelImage*, std::unique_ptr<PixelImage>> mAtlases;
		std::vector<PixelImage*> mHeld;
		std::vector<std::pair<ReanimatorDefinition*, Definition>> mAnimations;
		Sexy::SoundManager* mManager = nullptr;
		std::vector<std::pair<int, int>> mSoundIds;

		bool Hold(PixelImage* image)
		{
			auto table = ImageTable(image);
			if (table == DDImageTable)
			{
				auto dd = static_cast<Sexy::DDImage*>(image);
				if (dd->mLockCount || dd->mSurfaceSet) return false;
			}
			else if (table != MemoryImageTable) return false;
			if (LoadImageHook::mShareImages)
			{
				mHeld.push_back(image);
				if (!gPixels.HoldForReload(image, true)) return false;
			}
			// GetBits can restore a purged surface or expand a palette. Do it before committing.
			return image->GetBits() && image->mBits && ReleaseTexture(image);
		}

		bool Images(LawnApp* app, const ResourceUpdate::Changes& files)
		{
			if (!files.HasImages()) return true;
			if (!gTrackOrigins) return ReloadError("game image tracking unavailable", "GetImage");
			std::vector<std::pair<PixelImage*, ImageOrigin>> dirty;
			{
				std::lock_guard lock(gOriginLock);
				for (auto& [image, source] : gOrigins)
					if (files.Image(OwnerId(source.mOwner), source.mName))
						dirty.emplace_back(image, source);
			}
			for (auto& [image, source] : dirty)
			{
				ModResourceFiles::Scope scope(source.mOwner);
				struct Decoding
				{
					Decoding() { gDecodingReplacement = true; }
					~Decoding() { gDecodingReplacement = false; }
				} decoding;
				auto fresh = app->GetImage(std_string_PVZ(source.mName.c_str()), source.mAlpha);
				if (!fresh || fresh == image) return ReloadError("image decode", source.mName);
				Image next(fresh);
				if (fresh->mWidth != image->mWidth || fresh->mHeight != image->mHeight ||
					fresh->mWidth <= 0 || fresh->mHeight <= 0 ||
					(uint64_t)fresh->mWidth * fresh->mHeight > SIZE_MAX / sizeof(unsigned long))
					return ReloadError("image dimensions changed, restart required", source.mName);
				if (!next->GetBits() || !next->mBits || !Hold(image)) return ReloadError("image busy", source.mName);
				mImages.emplace(image, std::move(next));
			}
			if (mImages.empty() || !gReanimatorDefArray) return true;
			for (int i = 0; i < gReanimatorDefCount; ++i)
			{
				auto atlas = gReanimatorDefArray[i].mReanimAtlas;
				if (!atlas || !atlas->mMemoryImage) continue;
				if ((unsigned)atlas->mImageCount > _countof(atlas->mImageArray)) return false;
				auto target = atlas->mMemoryImage;
				for (int j = 0; j < atlas->mImageCount; ++j)
				{
					auto& rect = atlas->mImageArray[j];
					auto source = mImages.find(static_cast<PixelImage*>(rect.mOriginalImage));
					if (source == mImages.end()) continue;
					if (source->second->mWidth != rect.mWidth || source->second->mHeight != rect.mHeight ||
						!ResourceUpdate::Fits(rect, target->mWidth, target->mHeight))
						return ReloadError("atlas layout changed", std::to_string(i));
					// Render to transparent pixels with the original atlas blending rules.
					// A raw copy differs at semi-transparent edges, even for identical PNGs.
					auto& sheet = mAtlases[target];
					if (!sheet)
					{
						if (!Hold(target)) return ReloadError("atlas busy", std::to_string(i));
						sheet.reset(ReanimAtlasMakeBlankMemoryImage(target->mWidth, target->mHeight));
						if (!sheet || !sheet->mBits) return ReloadError("atlas allocation", std::to_string(i));
						std::memcpy(sheet->mBits, target->mBits, target->mWidth * target->mHeight * sizeof(unsigned long));
					}
					ResourceUpdate::Clear(sheet->mBits, sheet->mWidth, rect);
					Sexy::Graphics graphics(sheet.get());
					graphics.DrawImage(source->second.get(), rect.mX, rect.mY);
				}
			}
			for (auto& [target, sheet] : mAtlases) FixPixelsOnAlphaEdgeForBlending(sheet.get());
			return true;
		}

		bool Animations(const ResourceUpdate::Changes& files)
		{
			if (!files.HasAnimations() || !gReanimationParamArray || !gReanimatorDefArray) return true;
			for (int i = 0; i < gReanimationParamArraySize; ++i)
			{
				auto& param = gReanimationParamArray[i];
				int type = param.mReanimationType;
				if (!param.mReanimFileName || type < 0 || type >= gReanimatorDefCount ||
					!gReanimatorDefArray[type].mTracks) continue;
				auto name = ModResourceFiles::Normalize(param.mReanimFileName);
				auto owner = ModResourceFiles::SplitOwner(name, gModManager->getMods());
				if (!owner) owner = AnimationOwner(type);
				ModResourcePacks::FoldPath(name);
				if (!files.Animation(OwnerId(owner), name)) continue;
				ModResourceFiles::Scope scope(owner);
				auto target = &gReanimatorDefArray[type];
				auto path = owner ? ModResourceFiles::Qualify(*owner, name.c_str()) : name;
				std_string_PVZ file(path.c_str());
				Definition fresh(new ReanimatorDefinition{});
				if (!LoadAnimation(owner, file, fresh.get())) return ReloadError("animation decode", path);
				if (!ResourceUpdate::Compatible(*target, *fresh))
					return ReloadError("incompatible animation tracks or frames, restart required", path);
				mAnimations.emplace_back(target, std::move(fresh));
			}
			return true;
		}

		bool Sounds(LawnApp* app, const ResourceUpdate::Changes& files)
		{
			if (!files.HasSounds()) return true;
			mManager = app->mSoundManager;
			if (!mManager || !mManager->Initialized()) return true;
			auto loaded = ModSoundManager::Sources(mManager);
			mSoundIds.reserve(loaded.size());
			for (auto& source : loaded)
			{
				auto path = ModResourceFiles::Normalize(source.mFile.c_str());
				auto owner = ModResourceFiles::SplitOwner(path, gModManager->getMods());
				ModResourcePacks::FoldPath(path);
				ModResourceFiles::StripSoundExtension(path);
				if (!files.Sound(OwnerId(owner), path)) continue;
				ModResourceFiles::Scope scope(owner);
				auto name = owner ? ModResourceFiles::Qualify(*owner, path.c_str()) : path;
				int temp = mManager->GetFreeSoundId();
				if (temp < 0 || temp == source.mId) return ReloadError("no spare sound slot", name);
				mSoundIds.emplace_back(source.mId, temp);
				if (!mManager->LoadSound(temp, std_string_PVZ(name.c_str())))
					return ReloadError("sound decode", name);
			}
			return true;
		}

		void Clear()
		{
			for (auto image : mHeld) gPixels.HoldForReload(image, false);
			mHeld.clear();
			for (auto [id, temp] : mSoundIds) mManager->ReleaseSound(temp);
			mSoundIds.clear();
			mManager = nullptr;
			mAtlases.clear();
			mImages.clear();
			mAnimations.clear();
		}

	public:
		bool Prepare(const ResourceReload& reload) override
		{
			ModResourceFiles::Scope vanilla(nullptr);
			auto app = ReadPtr(LawnApp*, 0x6A9EC0);
			if (!app || app->mShutdown || (app->mLoadingThreadStarted && !app->mLoadingThreadCompleted))
				return ReloadError("game loading or shutting down", "LawnApp");
			ResourceUpdate::Changes files(reload);
			return Animations(files) && Sounds(app, files) && Images(app, files);
		}

		void Commit() override
		{
			auto commit = [](PixelImage* image, PixelImage* next) {
				std::memcpy(image->mBits, next->mBits, image->mWidth * image->mHeight * sizeof(unsigned long));
				image->BitsChanged();
				image->CommitBits();
			};
			for (auto& [image, next] : mImages) commit(image, next.get());
			for (auto& [atlas, next] : mAtlases) commit(atlas, next.get());
			for (auto& [current, next] : mAnimations) ResourceUpdate::Apply(*current, *next);
			for (auto [id, temp] : mSoundIds) ModSoundManager::SwapBuffers(mManager, id, temp);
			Clear();
		}

		void Rollback() override { Clear(); }
	};

	GameResourceReload gGameResources;
}
