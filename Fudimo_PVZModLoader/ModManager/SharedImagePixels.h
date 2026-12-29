#pragma once
#include "Memory64.h"
#include <list>
#include <mutex>
#include <unordered_map>

namespace Memory64
{
	// 只转移游戏拥有的 CPU 像素。图片对象、图集引用、渲染器纹理和脏标记原地保留。
	template<class Image>
	class ImageCache
	{
		enum class Format { ARGB, Palette, NativeAlpha };
		using Queue = std::list<Image*>;

		struct Entry
		{
			Block mData;
			Format mFormat = Format::ARGB;
			int mWidth = 0, mHeight = 0;
			unsigned mLastUse = 0;
			Queue::iterator mPosition;
			bool mPinned = false;

			void Store(Image& image)
			{
				if (image.mIsVolatile || image.mWidth <= 0 || image.mHeight <= 0 ||
					image.mWidth > (INT_MAX / 4 - 1) / image.mHeight) return;
				if ((image.mColorTable == nullptr) != (image.mColorIndices == nullptr)) return;
				if (image.mBits && image.mColorTable) return;

				const uint32_t count = image.mWidth * image.mHeight;
				constexpr uint32_t paletteBytes = 256 * sizeof(unsigned long);
				if (image.mBits) mFormat = Format::ARGB;
				else if (image.mColorTable) mFormat = Format::Palette;
				else if (image.mNativeAlphaData) mFormat = Format::NativeAlpha;
				else return;

				auto data = Create(Kind::Frame, mFormat == Format::Palette ? count + paletteBytes : count * 4);
				if (!data) return;
				if (mFormat == Format::Palette)
				{
					if (!data->Transfer(0, image.mColorTable, paletteBytes, true) ||
						!data->Transfer(paletteBytes, image.mColorIndices, count, true)) return;
				}
				else if (!data->Transfer(0, image.mBits ? image.mBits : image.mNativeAlphaData, count * 4, true))
					return;

				// 写入完整后再释放本地数组。软件绘制用的派生缓存可以由原版重新生成。
				mData = std::move(data);
				mWidth = image.mWidth;
				mHeight = image.mHeight;
				delete[] std::exchange(image.mBits, nullptr);
				delete[] std::exchange(image.mColorTable, nullptr);
				delete[] std::exchange(image.mColorIndices, nullptr);
				delete[] std::exchange(image.mNativeAlphaData, nullptr);
				delete[] std::exchange(image.mRLAlphaData, nullptr);
				delete[] std::exchange(image.mRLAdditiveData, nullptr);
			}

			bool Restore(Image& image)
			{
				if (!mData) return true;
				if (mWidth != image.mWidth || mHeight != image.mHeight || image.mBits ||
					image.mColorTable || image.mColorIndices || image.mNativeAlphaData)
				{
					// 图片已被重新创建或替换，不能把上一张图的像素写回去。
					mData.reset();
					return true;
				}

				const uint32_t count = mWidth * mHeight;
				try
				{
					if (mFormat == Format::Palette)
					{
						std::unique_ptr<unsigned long[]> colors(new unsigned long[256]);
						std::unique_ptr<unsigned char[]> indices(new unsigned char[count]);
						constexpr uint32_t bytes = 256 * sizeof(unsigned long);
						if (!colors || !indices || !mData->Transfer(0, colors.get(), bytes, false) ||
							!mData->Transfer(bytes, indices.get(), count, false)) return false;
						image.mColorTable = colors.release();
						image.mColorIndices = indices.release();
					}
					else
					{
						std::unique_ptr<unsigned long[]> bits(new unsigned long[count + 1]);
						if (!bits || !mData->Transfer(0, bits.get(), count * 4, false)) return false;
						if (mFormat == Format::ARGB)
						{
							bits[count] = 0x4BEEFADE; // 1051 MemoryImage::GetBits 末尾的越界检查值
							image.mBits = bits.release();
						}
						else image.mNativeAlphaData = bits.release();
					}
				}
				catch (const std::bad_alloc&) { return false; }
				mData.reset();
				return true;
			}
		};

		std::mutex mMutex;
		std::unordered_map<Image*, Entry> mImages;
		Queue mQueue, mStored;
		unsigned mTick = 0;

		void Used(Entry& entry)
		{
			if (entry.mLastUse == mTick) return;
			entry.mLastUse = mTick;
			mQueue.splice(mQueue.end(), mQueue, entry.mPosition);
		}

	public:
		static constexpr unsigned IdleTicks = 300;

		void Track(Image* image)
		{
			if (!image) return;
			std::lock_guard lock(mMutex);
			try
			{
				auto [it, added] = mImages.try_emplace(image);
				if (!added) return;
				try { it->second.mPosition = mQueue.insert(mQueue.end(), image); }
				catch (const std::bad_alloc&) { mImages.erase(it); return; }
				it->second.mLastUse = mTick;
			}
			catch (const std::bad_alloc&) {}
		}

		// 暴露给 Mod 的像素地址可能被长期保存，直至该图片析构都不再自动换出。
		bool Touch(Image* image, bool expose = false)
		{
			if (!image) return true;
			std::lock_guard lock(mMutex);
			auto it = mImages.find(image);
			if (it == mImages.end() || it->second.mPinned) return true;
			auto& entry = it->second;
			if (entry.mData)
			{
				if (!entry.Restore(*image)) return false;
				mQueue.splice(mQueue.end(), mStored, entry.mPosition);
			}
			if (expose)
			{
				entry.mPinned = true;
				mQueue.erase(entry.mPosition);
			}
			else Used(entry);
			return true;
		}

		void Remove(Image* image)
		{
			std::lock_guard lock(mMutex);
			auto it = mImages.find(image);
			if (it == mImages.end()) return;
			if (!it->second.mPinned)
				(it->second.mData ? mStored : mQueue).erase(it->second.mPosition);
			mImages.erase(it);
		}

		template<class Eligible>
		void Update(Eligible eligible)
		{
			std::lock_guard lock(mMutex);
			++mTick;
			// 每个游戏更新周期只处理一张到期图，避免切换场景时集中复制。
			if (mQueue.empty()) return;
			auto image = mQueue.front();
			auto& entry = mImages.at(image);
			if (mTick - entry.mLastUse < IdleTicks) return;
			Used(entry);
			if (eligible(image)) entry.Store(*image);
			if (entry.mData) mStored.splice(mStored.end(), mQueue, entry.mPosition);
		}
	};
}
