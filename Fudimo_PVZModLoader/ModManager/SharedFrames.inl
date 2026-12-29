#include "Memory64.h"
#include <list>
#include <map>

namespace
{
	// 只接管本加载器生成并独占的普通预览帧。原图、活动动画和原版缓存仍由游戏管理。
	class SharedFrames final : public ReanimatorCacheHook::Storage
	{
		using Slot = Sexy::MemoryImage**;
		struct Frame
		{
			unsigned mLastUse = 0;
			bool mPinned = false;
			int mWidth = 0, mHeight = 0;
			Memory64::Block mPixels;
			std::list<Slot>::iterator mPosition;
			bool mQueued = false;

			void Store(Slot slot)
			{
				auto image = *slot;
				if (!image || !image->mBits || image->mColorTable || image->mColorIndices || image->mAnimInfo ||
					image->mNumCols != 1 || image->mNumRows != 1 || image->mWidth < 1 || image->mHeight < 1 ||
					image->mWidth > INT_MAX / 4 / image->mHeight) return;
				uint32_t size = image->mWidth * image->mHeight * sizeof(*image->mBits);
				auto pixels = Memory64::Create(Memory64::Kind::Frame, size);
				if (!pixels || !pixels->Transfer(0, image->mBits, size, true)) return;
				mWidth = image->mWidth;
				mHeight = image->mHeight;
				mPixels = std::move(pixels);
				*slot = nullptr;
				delete image;
			}

			void Restore(Slot slot)
			{
				if (!mPixels) return;
				if (!*slot)
				{
					auto image = ReanimatorCache::MakeBlankMemoryImage(mWidth, mHeight);
					if (image && image->mBits && mPixels->Transfer(0, image->mBits, uint32_t(mPixels->mSize), false))
					{
						image->BitsChanged();
						*slot = image;
					}
					else delete image; // 普通绘制路径会按需重新生成。
				}
				mPixels.reset();
			}
		};

		std::map<Slot, Frame> mEntries;
		std::list<Slot> mQueue;
		unsigned mTick = 0;
		bool mEnabled = true;

	public:
		void Touch(Slot slot, bool exposed) override
		{
			try
			{
				auto& frame = mEntries[slot];
				if (frame.mPinned) return;
				frame.Restore(slot);
				// Mod 可以长期保留指针，第一次取地址后不再换出这个槽。
				if (exposed)
				{
					frame.mPinned = true;
					if (frame.mQueued) mQueue.erase(frame.mPosition);
					frame.mQueued = false;
					return;
				}
				if (!mEnabled) return;
				frame.mLastUse = mTick;
				if (frame.mQueued) mQueue.splice(mQueue.end(), mQueue, frame.mPosition);
				else
				{
					frame.mPosition = mQueue.insert(mQueue.end(), slot);
					frame.mQueued = true;
				}
			}
			catch (const std::bad_alloc&) { mEnabled = false; }
		}

		void Update() override
		{
			++mTick;
			// 在绘制以外的更新阶段，每次最多移交一帧，避免翻图鉴时整页同步搬运。
			if (!mEnabled || mQueue.empty()) return;
			auto slot = mQueue.front();
			auto& frame = mEntries.at(slot);
			if (mTick - frame.mLastUse < 300) return;
			mQueue.pop_front();
			frame.mQueued = false;
			frame.Store(slot);
		}
	};
}
