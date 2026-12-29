#pragma once
#include "ModLoaderAPI.h"
#include <type_traits>
#include <cstring>

struct ZombiePicker;

// 1051 直接使用对象内的定长数组。Mod 保留相同的大小、对齐和成员名，下标由加载器解析。
// 只在字段本身使用 []，将数组强转成指针或 memcpy 无法遍历不连续的扩展项。
namespace PVZArray
{
	enum class Member : int
	{
		GridSquareType, GridCelLook, GridCelOffset, GridCelFog, PlantRow,
		WaveRowGotLawnMowered, IceMinX, IceTimer, IceParticleID, RowPickingArray, FwooshID,
		ZombieAllowed, ChosenSeeds, ChallengeRecords, FoleyTypeData,
		SourceSounds, SourceFileNames, SourceDataSizes, BaseVolumes, BasePans,
		PlantImages, ChallengeButtons, ZombieTypeCount, AllWavesZombieTypeCount, ZombieAllowedLevels,
		SeedPackets, Purchases, HelpDisplayed, ChallengePages, LawnMowerImages, ZombieImages, ImagePixels
	};

	// theField 为成员地址，theValue 仅用于具有联动逻辑的赋值。无效下标返回 nullptr。
	extern "C" MODLOADOR_API void* ResolvePVZArray(const void* theField, Member theMember,
		int theFirst, int theSecond, const int* theValue);

	extern "C" MODLOADOR_API int GetZombieTypeCount();
	extern "C" MODLOADOR_API void InitModZombiePicker(ZombiePicker* picker, const ZombiePicker* other);
	extern "C" MODLOADOR_API void FreeModZombiePicker(ZombiePicker* picker);
	extern "C" MODLOADOR_API ZombiePicker* PrepareZombiePicker(ZombiePicker* picker);

	template<Member M>
	constexpr bool HasSetter = M == Member::GridSquareType || M == Member::PlantRow ||
		M == Member::ZombieAllowed || M == Member::ChallengeRecords;

	template<Member M, class T>
	class Value
	{
		const void* mField;
		int mFirst, mSecond;

	public:
		Value(const void* field, int first, int second) : mField(field), mFirst(first), mSecond(second) {}
		operator T() const
		{
			auto p = ResolvePVZArray(mField, M, mFirst, mSecond, nullptr);
			if (!p) return T{};
			if (M == Member::ZombieAllowed)
				return static_cast<T>(*static_cast<unsigned char*>(p) != 0);
			else
				return *static_cast<const T*>(p);
		}
		T operator=(T value)
		{
			int data = static_cast<int>(value);
			ResolvePVZArray(mField, M, mFirst, mSecond, &data);
			return value;
		}
		T operator=(const Value& value) { return *this = static_cast<T>(value); }

		T operator+=(int n) { return *this = static_cast<T>(*this) + n; }
		T operator-=(int n) { return *this = static_cast<T>(*this) - n; }
		T operator++() { return *this += 1; }
		T operator--() { return *this -= 1; }
		T operator++(int) { T old = *this; ++*this; return old; }
		T operator--(int) { T old = *this; --*this; return old; }
	};

	// 下标可能返回对象引用，也可能需要经由 SetTile 等入口写回，不能暴露悬空的临时引用。
	template<Member M, class T, bool = HasSetter<M>>
	struct Access
	{
		static T& Get(const void* field, int first, int second)
		{
			auto p = static_cast<T*>(ResolvePVZArray(field, M, first, second, nullptr));
			if (p) return *p;
			// 越界的写入不能落在相邻格或下一个成员。检查下标请用 Contains。
			using Storage = typename std::remove_const<T>::type;
			static thread_local Storage unused{};
			if (std::is_trivial<Storage>::value) std::memset(&unused, 0, sizeof(unused));
			return unused;
		}
	};

	template<Member M, class T>
	struct Access<M, T, true>
	{
		static Value<M, T> Get(const void* field, int first, int second)
		{
			return { field, first, second };
		}
	};

	template<Member M, class T>
	struct Access<M, const T, true>
	{
		static T Get(const void* field, int first, int second)
		{
			return Value<M, T>(field, first, second);
		}
	};

	template<Member M, class T, int N>
	struct ListView
	{
		T mOriginal[N];
		bool Contains(int index) const { return ResolvePVZArray(this, M, index, 0, nullptr) != nullptr; }
		decltype(auto) operator[](int index) { return Access<M, T>::Get(this, index, 0); }
		decltype(auto) operator[](int index) const { return Access<M, const T>::Get(this, index, 0); }
	};

	template<Member M, class T, int X, int Y>
	struct GridView
	{
		template<class U>
		struct Column
		{
			const void* mField;
			int mFirst;
			decltype(auto) operator[](int second) const { return Access<M, U>::Get(mField, mFirst, second); }
		};
		T mOriginal[X][Y];
		bool Contains(int x, int y) const { return ResolvePVZArray(this, M, x, y, nullptr) != nullptr; }
		Column<T> operator[](int x) { return { this, x }; }
		Column<const T> operator[](int x) const { return { this, x }; }
	};

#ifdef MODLOADOR_EXPORTS
	template<Member M, class T, int N> using List = T[N];
	template<Member M, class T, int X, int Y> using Grid = T[X][Y];
#else
	template<Member M, class T, int N> using List = ListView<M, T, N>;
	template<Member M, class T, int X, int Y> using Grid = GridView<M, T, X, Y>;
#endif
}
