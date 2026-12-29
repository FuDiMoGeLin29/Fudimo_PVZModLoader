#pragma once
#include "Memory64.h"
#include <algorithm>
#include <map>
#include <vector>

namespace Memory64
{
	// 大地图的初始地形在各关卡、背景和本局之间共享，只读。小地图沿用连续数组。
	// 取值使用短期窗口，修改或通过 Mod 的 [] 取地址时才复制该格，保证地址一直有效。
	template<class Tile>
	class MapTiles
	{
		static_assert(std::is_trivially_copyable_v<Tile>);
		static constexpr size_t PageSize = 65536 / sizeof(Tile);
		std::vector<Tile> mLocal;
		Block mTerrain;
		std::map<size_t, Tile> mChanges;
		mutable View mPage;
		mutable size_t mFirst = SIZE_MAX;

		Tile ReadOriginal(size_t index) const
		{
			if (index < mFirst || index - mFirst >= PageSize)
			{
				mPage = {};
				mFirst = SIZE_MAX;
				auto first = index - index % PageSize;
				auto offset = first * sizeof(Tile);
				auto bytes = (std::min)(size_t(mTerrain->mSize) - offset, PageSize * sizeof(Tile));
				mPage = mTerrain->Map(offset, uint32_t(bytes));
				if (!mPage)
				{
					Tile tile{};
					if (mTerrain->Transfer(index * sizeof(Tile), &tile, sizeof(Tile), false)) return tile;
					throw std::bad_alloc();
				}
				mFirst = first;
			}
			Tile tile;
			std::memcpy(&tile, mPage.Data() + (index - mFirst) * sizeof(Tile), sizeof(Tile));
			return tile;
		}

	public:
		MapTiles() = default;
		MapTiles(const MapTiles& other) :
			mLocal(other.mLocal), mTerrain(other.mTerrain), mChanges(other.mChanges) {}
		MapTiles& operator=(const MapTiles& other)
		{
			if (this != &other) *this = MapTiles(other);
			return *this;
		}
		MapTiles(MapTiles&&) noexcept = default;
		MapTiles& operator=(MapTiles&&) noexcept = default;

		void Reset(size_t count)
		{
			mPage = {};
			mFirst = SIZE_MAX;
			mTerrain.reset();
			mChanges.clear();
			mLocal.assign(count, {});
		}

		void Store()
		{
			if (mLocal.size() <= PageSize || mLocal.size() > UINT32_MAX / sizeof(Tile)) return;
			const uint32_t bytes = uint32_t(mLocal.size() * sizeof(Tile));
			auto block = Create(Kind::Map, bytes);
			if (!block || !block->Transfer(0, mLocal.data(), bytes, true)) return;
			mTerrain = std::move(block);
			std::vector<Tile>().swap(mLocal);
		}

		Tile Read(size_t index) const
		{
			if (!mTerrain) return mLocal[index];
			auto it = mChanges.find(index);
			return it == mChanges.end() ? ReadOriginal(index) : it->second;
		}

		Tile& Edit(size_t index)
		{
			if (!mTerrain) return mLocal[index];
			auto it = mChanges.find(index);
			if (it != mChanges.end()) return it->second;
			return mChanges.emplace(index, ReadOriginal(index)).first->second;
		}
	};
}
