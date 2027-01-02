#pragma once
#include "ModResourceFiles.h"
#include "../PVZ/TodLib/ReanimAtlas.h"
#include "../PVZ/TodLib/Reanimator.h"
#include <cmath>
#include <set>

namespace ResourceUpdate
{
	// Index changed logical paths, not provider paths. Deleting an override is also a change.
	class Changes
	{
		using Key = ModResourcePacks::Key;
		std::set<Key> mImages, mSounds, mAnimations;
		static std::string Base(const std::string& name)
		{
			auto pos = name.find_last_of("\\.");
			return pos != std::string::npos && name[pos] == '.' ? name.substr(0, pos) : name;
		}

	public:
		explicit Changes(const ResourceReload& reload)
		{
			for (int i = 0; i < reload.mCount; ++i)
			{
				const auto& change = reload.mChanges[i];
				if (change.mKind != ResourceChangeKind::File) continue;
				std::string path = change.mName;
				if (path.ends_with(".reanim.compiled"))
				{
					path = Base(path);
					if (path.starts_with("compiled\\")) path.erase(0, 9);
				}
				if (path.ends_with(".reanim"))
					mAnimations.emplace(change.mTarget, path);
				else if (path.ends_with(".wav") || path.ends_with(".ogg") || path.ends_with(".mp3") || path.ends_with(".au"))
					mSounds.emplace(change.mTarget, Base(path));
				else if (path.ends_with(".png") || path.ends_with(".jpg") || path.ends_with(".jpeg") ||
					path.ends_with(".gif") || path.ends_with(".bmp") || path.ends_with(".tga") ||
					path.ends_with(".dds") || path.ends_with(".webp"))
				{
					auto name = Base(path);
					mImages.emplace(change.mTarget, name);
					// ImageLib also probes for separate alpha masks, e.g. _foo.png and foo_.png.
					auto start = name.rfind('\\') + 1;
					if (start < name.size() && name[start] == '_')
						mImages.emplace(change.mTarget, std::string(name).erase(start, 1));
					if (name.ends_with('_')) mImages.emplace(change.mTarget, name.substr(0, name.size() - 1));
				}
			}
		}

		bool HasImages() const { return !mImages.empty(); }
		bool HasSounds() const { return !mSounds.empty(); }
		bool HasAnimations() const { return !mAnimations.empty(); }
		bool Image(const std::string& owner, const std::string& name) const
		{
			return mImages.count({ owner, name }) || mImages.count({ owner, Base(name) });
		}
		bool Sound(const std::string& owner, const std::string& name) const
		{
			auto path = name;
			ModResourceFiles::StripSoundExtension(path);
			return mSounds.count({ owner, path }) != 0;
		}
		bool Animation(const std::string& owner, const std::string& name) const
		{
			return mAnimations.count({ owner, name }) != 0;
		}
	};

	// Existing animations and attachments hold pointers/indices into these arrays.
	// Only change frame contents when every existing track remains addressable.
	inline bool Compatible(const ReanimatorDefinition& current, const ReanimatorDefinition& next)
	{
		if (!current.mTracks || !next.mTracks || !std::isfinite(next.mFPS) || next.mFPS <= 0.0f ||
			current.mTrackCount != next.mTrackCount || current.mTrackCount <= 0 || next.mReanimAtlas) return false;
		auto atlas = current.mReanimAtlas;
		if (atlas && (unsigned)atlas->mImageCount > _countof(atlas->mImageArray)) return false;
		for (int i = 0; i < next.mTrackCount; ++i)
		{
			auto& a = current.mTracks[i];
			auto& b = next.mTracks[i];
			if (!a.mName || !b.mName || strcmp(a.mName, b.mName) || a.mTransformCount != b.mTransformCount ||
				a.mTransformCount < 0 || (a.mTransformCount && (!a.mTransforms || !b.mTransforms))) return false;
			for (int j = 0; j < b.mTransformCount; ++j)
			{
				auto& before = a.mTransforms[j];
				auto& after = b.mTransforms[j];
				if (strcmp(before.mText ? before.mText : "", after.mText ? after.mText : "") ||
					(after.mImage && (uintptr_t)after.mImage < 0x10000)) return false;
			}
		}
		return true;
	}

	inline void Apply(ReanimatorDefinition& current, const ReanimatorDefinition& next)
	{
		current.mFPS = next.mFPS;
		auto atlas = current.mReanimAtlas;
		for (int i = 0; i < next.mTrackCount; ++i)
			for (int j = 0; j < next.mTracks[i].mTransformCount; ++j)
			{
				auto& frame = current.mTracks[i].mTransforms[j];
				auto text = frame.mText;
				frame = next.mTracks[i].mTransforms[j];
				frame.mText = text; // strings belong to the original definition
				if (atlas && frame.mImage)
					for (int k = 0; k < atlas->mImageCount; ++k)
						if (frame.mImage == atlas->mImageArray[k].mOriginalImage)
						{
							frame.mImage = reinterpret_cast<Sexy::Image*>(k + 1);
							break;
						}
			}
	}

	inline bool Fits(const ReanimAtlasImage& rect, int width, int height)
	{
		return rect.mX >= 0 && rect.mY >= 0 && rect.mWidth > 0 && rect.mHeight > 0 &&
			width > 0 && height > 0 && rect.mX <= width - rect.mWidth && rect.mY <= height - rect.mHeight;
	}

	inline void Clear(unsigned long* bits, int stride, const ReanimAtlasImage& rect)
	{
		for (int row = 0; row < rect.mHeight; ++row)
			std::memset(bits + (row + rect.mY) * stride + rect.mX, 0,
				rect.mWidth * sizeof(*bits));
	}
}
