#pragma once
#include "Memory64.h"
#include <iterator>
#include <list>
#include <mutex>
#include <unordered_map>

namespace Memory64
{
	// 只转移游戏拥有的 CPU 像素。保留图片对象、图集引用和脏标记，纹理由渲染器统一回收。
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
			bool mReloading = false;
			Queue::iterator mPosition;
			Queue::iterator mOrder;
			Queue* mList = nullptr; // 固定地址的图片不参与调度
			const void* mOwner = nullptr;
			DWORD mThread = 0;
			uint64_t mBytes = 0;

			void MoveTo(Queue& list)
			{
				list.splice(list.end(), *mList, mPosition);
				mList = &list;
			}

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
		Queue mQueue, mStored, mRelease, mOrder;
		const uint64_t mBudget;
		uint64_t mResident = 0;
		unsigned mTick = 0;
		bool mLoading = true;
		bool (*mCanStore)(Image*) = nullptr;
		Image* mLastDraw = nullptr;
		Image* mPrefetch = nullptr;

		// 只计仍可调度的 CPU 数组。派生缓存可能在上次绘制之后才生成。
		static uint64_t Bytes(const Image& image)
		{
			if (image.mWidth <= 0 || image.mHeight <= 0 ||
				image.mWidth > (INT_MAX / 4 - 1) / image.mHeight) return 0;
			const uint64_t count = uint64_t(image.mWidth) * image.mHeight;
			return (image.mBits ? 4 * (count + 1) : 0) +
				(image.mColorTable ? 1024 : 0) + (image.mColorIndices ? count : 0) +
				(image.mNativeAlphaData ? 4 * (image.mColorTable ? 256 : count) : 0) +
				(image.mRLAlphaData ? count : 0) + (image.mRLAdditiveData ? count : 0);
		}

		void Account(Entry& entry, uint64_t bytes)
		{
			mResident = mResident - entry.mBytes + bytes;
			entry.mBytes = bytes;
		}

		void Used(Image* image, Entry& entry)
		{
			Account(entry, Bytes(*image));
			entry.mLastUse = mTick;
			entry.MoveTo(mQueue);
		}

		bool Store(Image* image, Entry& entry)
		{
			if (entry.mReloading || entry.mThread != GetCurrentThreadId() || (mCanStore && !mCanStore(image))) return false;
			entry.Store(*image);
			if (!entry.mData) return false;
			Account(entry, 0);
			// 已经提交给渲染器的纹理只能在主线程帧间释放。恢复、析构时随条目撤销。
			entry.MoveTo(image->mD3DData ? mRelease : mStored);
			return true;
		}

		// 连续 GetImage 可能整批发生在第一次 Update 之前。即使在同一帧也按实际使用顺序淘汰。
		bool MakeRoom(uint64_t incoming, Image* keep)
		{
			for (auto i = mQueue.begin(); mResident + incoming > mBudget && i != mQueue.end(); )
			{
				auto image = *i++;
				if (image == keep) continue;
				auto& entry = mImages.at(image);
				if (entry.mThread != GetCurrentThreadId()) continue;
				Account(entry, Bytes(*image));
				if (mResident + incoming > mBudget && entry.mBytes) Store(image, entry);
			}
			return mResident + incoming <= mBudget;
		}

		bool Restore(Image* image, Entry& entry, bool speculative)
		{
			if (entry.mData)
			{
				const uint64_t bytes = entry.mData->mSize + (entry.mFormat == Format::ARGB ? 4 : 0);
				if (speculative && (bytes > 16 * 1024 * 1024 || bytes > mBudget / 2)) return false;
				if (!MakeRoom(bytes, mLastDraw) && speculative) return false;
				if (!entry.Restore(*image)) return false;
			}
			Used(image, entry);
			return true;
		}

		void ObserveDraw(Image* image, const Entry& entry)
		{
			if (mLastDraw == image) return;
			mPrefetch = nullptr;
			// 连续画到同一 Mod 按加载顺序排列的两张图后，只预测下一张。
			if (entry.mOwner && mLastDraw && entry.mOrder != mOrder.begin() &&
				*std::prev(entry.mOrder) == mLastDraw && mImages.at(mLastDraw).mOwner == entry.mOwner)
			{
				auto next = std::next(entry.mOrder);
				if (next != mOrder.end() && mImages.at(*next).mOwner == entry.mOwner)
					mPrefetch = *next;
			}
			mLastDraw = image;
		}

		void Forget(Image* image, Entry& entry)
		{
			if (mLastDraw == image) mLastDraw = mPrefetch = nullptr;
			if (mPrefetch == image) mPrefetch = nullptr;
			Account(entry, 0);
			entry.mList->erase(entry.mPosition);
			entry.mList = nullptr;
			mOrder.erase(entry.mOrder);
		}

		bool Use(Image* image, bool expose, bool draw)
		{
			if (!image) return true;
			std::lock_guard lock(mMutex);
			auto it = mImages.find(image);
			if (it == mImages.end() || !it->second.mList) return true;
			auto& entry = it->second;
			// 原版加载线程退出前不能从另一个线程回收它的图片。
			// 之后仍跨线程使用的图也保留在本地，避免释放绘制中使用的指针。
			if (entry.mThread != GetCurrentThreadId()) entry.mThread = 0;
			if (!Restore(image, entry, false)) return false;
			if (expose) Forget(image, entry);
			else if (draw) ObserveDraw(image, entry);
			return true;
		}

	public:
		static constexpr unsigned IdleTicks = 300;
		static constexpr uint64_t DefaultBudget = 2048ULL * 1024 * 1024;

		static uint64_t ProcessBudget()
		{
			// 未启用大内存时，游戏和贴图共用 2 GiB 地址空间，贴图预算减半。
			SYSTEM_INFO info{};
			GetSystemInfo(&info);
			return reinterpret_cast<uintptr_t>(info.lpMaximumApplicationAddress) > INT_MAX
				? DefaultBudget : DefaultBudget / 2;
		}

		explicit ImageCache(uint64_t budget = ProcessBudget()) : mBudget(budget) {}

		// 安装绘制钩子前指定原版资源、锁定表面等检查。
		void SetStoreCheck(bool (*check)(Image*)) { mCanStore = check; }

		void Track(Image* image, const void* owner = nullptr)
		{
			if (!image) return;
			std::lock_guard lock(mMutex);
			try
			{
				auto [it, added] = mImages.try_emplace(image);
				if (!added) return;
				auto& entry = it->second;
				try
				{
					entry.mPosition = mQueue.insert(mQueue.end(), image);
					entry.mList = &mQueue;
					entry.mOrder = mOrder.insert(mOrder.end(), image);
				}
				catch (const std::bad_alloc&)
				{
					if (entry.mList) mQueue.erase(entry.mPosition);
					mImages.erase(it);
					return;
				}
				entry.mOwner = owner;
				entry.mThread = GetCurrentThreadId();
				Used(image, entry);
				MakeRoom(0, image);
			}
			catch (const std::bad_alloc&) {}
		}

		// 暴露给 Mod 的像素地址可能被长期保存，直至该图片析构都不再自动换出。
		// Do not evict a prepared destination while the next changed frame is decoded.
		bool HoldForReload(Image* image, bool hold)
		{
			std::lock_guard lock(mMutex);
			auto it = mImages.find(image);
			if (it == mImages.end() || !it->second.mList) return true;
			auto& entry = it->second;
			if (hold && !Restore(image, entry, false)) return false;
			entry.mReloading = hold;
			return true;
		}

		bool Touch(Image* image, bool expose = false) { return Use(image, expose, false); }
		bool Draw(Image* image) { return Use(image, false, true); }

		void Remove(Image* image)
		{
			std::lock_guard lock(mMutex);
			auto it = mImages.find(image);
			if (it == mImages.end()) return;
			if (it->second.mList) Forget(image, it->second);
			mImages.erase(it);
		}

		void Update(bool (*releaseTexture)(Image*) = nullptr)
		{
			std::lock_guard lock(mMutex);
			++mTick;
			// 调用方确认原版加载线程已结束，之后由主线程管理加载阶段的图片。
			if (mLoading)
			{
				mLoading = false;
				for (auto& [image, entry] : mImages) entry.mThread = GetCurrentThreadId();
			}
			// 只检查本轮开始时已排队的纹理，后台线程的条目不能挡住后面的主线程图片。
			const size_t queued = mRelease.size();
			for (size_t n = 0; releaseTexture && n < queued && n < 8; ++n)
			{
				auto image = mRelease.front();
				auto& entry = mImages.at(image);
				if (entry.mThread != GetCurrentThreadId())
				{
					entry.MoveTo(mRelease);
					continue;
				}
				if (!releaseTexture(image)) break;
				entry.MoveTo(mStored);
			}

			if (auto image = std::exchange(mPrefetch, nullptr))
			{
				auto& entry = mImages.at(image);
				if (entry.mData && entry.mThread == GetCurrentThreadId()) Restore(image, entry, true);
			}
			MakeRoom(0, mLastDraw);
			// 预算之内仍逐张换出长期闲置的资源。
			if (mQueue.empty()) return;
			auto image = mQueue.front();
			auto& entry = mImages.at(image);
			if (mTick - entry.mLastUse < IdleTicks) return;
			if (!Store(image, entry))
			{
				entry.mLastUse = mTick;
				entry.MoveTo(mQueue);
			}
		}
	};
}
