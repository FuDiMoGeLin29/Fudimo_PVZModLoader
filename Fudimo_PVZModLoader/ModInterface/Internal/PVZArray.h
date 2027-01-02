#pragma once
#include "ModLoaderAPI.h"
#include <type_traits>
#include <cstring>

struct ZombiePicker;

namespace PVZArray
{
	/// <summary>
	/// 标识需要经加载器解析下标的原版数组成员。
	/// </summary>
	/// <remarks>Mod 端保持原版成员名、大小和对齐。用成员本身的 [] 访问，扩展项可能不连续，不能强转指针或用 memcpy 遍历。</remarks>
	enum class Member : int
	{
		/// <summary>格子地形。</summary>
		GridSquareType,
		/// <summary>格子外观。</summary>
		GridCelLook,
		/// <summary>格子绘制偏移。</summary>
		GridCelOffset,
		/// <summary>格子浓雾状态。</summary>
		GridCelFog,
		/// <summary>行类型。</summary>
		PlantRow,
		/// <summary>各行上一次触发小推车的波次。</summary>
		WaveRowGotLawnMowered,
		/// <summary>冰道最左端坐标。</summary>
		IceMinX,
		/// <summary>冰道剩余时间。</summary>
		IceTimer,
		/// <summary>冰道粒子系统编号。</summary>
		IceParticleID,
		/// <summary>出怪行选择记录。</summary>
		RowPickingArray,
		/// <summary>行内火焰效果编号。</summary>
		FwooshID,
		/// <summary>允许出场的僵尸类型。</summary>
		ZombieAllowed,
		/// <summary>选卡记录。</summary>
		ChosenSeeds,
		/// <summary>关卡通关记录。</summary>
		ChallengeRecords,
		/// <summary>组合音效数据。</summary>
		FoleyTypeData,
		/// <summary>普通音效音源。</summary>
		SourceSounds,
		/// <summary>普通音效源文件名。</summary>
		SourceFileNames,
		/// <summary>音源数据长度。</summary>
		SourceDataSizes,
		/// <summary>音源基础音量。</summary>
		BaseVolumes,
		/// <summary>音源基础声道平衡。</summary>
		BasePans,
		/// <summary>植物图像缓存。</summary>
		PlantImages,
		/// <summary>选关按钮。</summary>
		ChallengeButtons,
		/// <summary>本波各类僵尸计数。</summary>
		ZombieTypeCount,
		/// <summary>全部波次的各类僵尸计数。</summary>
		AllWavesZombieTypeCount,
		/// <summary>各僵尸允许出现的关卡。</summary>
		ZombieAllowedLevels,
		/// <summary>卡槽栏中的卡片。</summary>
		SeedPackets,
		/// <summary>商店购买记录。</summary>
		Purchases,
		/// <summary>提示显示记录。</summary>
		HelpDisplayed,
		/// <summary>选关页面。</summary>
		ChallengePages,
		/// <summary>小推车图像缓存。</summary>
		LawnMowerImages,
		/// <summary>僵尸图像缓存。</summary>
		ZombieImages,
		/// <summary>图像像素数据。</summary>
		ImagePixels
	};

	/// <summary>
	/// 解析原版或扩展数组中一个元素的位置，必要时同步写入依赖的数据。
	/// </summary>
	/// <param name="theField">数组成员本身的地址。</param>
	/// <param name="theMember">要访问的原版成员类别。</param>
	/// <param name="theFirst">第一维下标。</param>
	/// <param name="theSecond">第二维下标，一维数组传 0。</param>
	/// <param name="theValue">联动赋值使用的整数地址，只读取时传 nullptr。</param>
	/// <returns>有效元素的地址，下标无效或当前无法访问时返回 nullptr。</returns>
	/// <remarks>通常直接通过成员的下标运算符访问。扩展部分与原数组不保证连续。</remarks>
	extern "C" MODLOADOR_API void* ResolvePVZArray(const void* theField, Member theMember,
		int theFirst, int theSecond, const int* theValue);

	/// <summary>
	/// 查询当前出怪统计表覆盖的僵尸类型总数。
	/// </summary>
	/// <returns>原版与已纳入扩展表的僵尸类型数量。</returns>
	extern "C" MODLOADOR_API int GetZombieTypeCount();
	/// <summary>
	/// 初始化 Mod 端的出怪选择器，或从已有选择器复制统计数据。
	/// </summary>
	/// <param name="picker">要初始化或赋值的目标选择器。</param>
	/// <param name="other">要复制的源选择器，传 nullptr 时登记并清空目标。</param>
	extern "C" MODLOADOR_API void InitModZombiePicker(ZombiePicker* picker, const ZombiePicker* other);
	/// <summary>
	/// 移除选择器关联的扩展计数数据。
	/// </summary>
	/// <param name="picker">由 Mod 端初始化的选择器。</param>
	extern "C" MODLOADOR_API void FreeModZombiePicker(ZombiePicker* picker);
	/// <summary>
	/// 同步当前出怪数量和点数，取得供原版使用的选择器。
	/// </summary>
	/// <param name="picker">需要交给原版处理的选择器。</param>
	/// <returns>本次调用可使用的选择器地址，可能与传入地址不同。</returns>
	extern "C" MODLOADOR_API ZombiePicker* PrepareZombiePicker(ZombiePicker* picker);

	/// <summary>判断此数组的赋值是否需要同步更新其他游戏状态。</summary>
	/// <typeparam name="M">要检查的原版成员类别。</typeparam>
	template<Member M>
	constexpr bool HasSetter = M == Member::GridSquareType || M == Member::PlantRow ||
		M == Member::ZombieAllowed || M == Member::ChallengeRecords;

	/// <summary>
	/// 为需要联动更新的数组元素提供可读写的下标结果。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">数组元素的类型。</typeparam>
	/// <remarks>读写时按成员地址和下标重新解析元素。需要保留结果时请显式转换为 T。</remarks>
	template<Member M, class T>
	class Value
	{
		/// <summary>原版数组成员的地址。</summary>
		const void* mField;
		/// <summary>要访问的第一维和第二维下标。</summary>
		int mFirst, mSecond;

	public:
		/// <summary>
		/// 记录数组成员和两维下标，供后续读取或写回。
		/// </summary>
		/// <param name="field">原版数组成员的地址。</param>
		/// <param name="first">第一维下标。</param>
		/// <param name="second">第二维下标，一维数组传 0。</param>
		Value(const void* field, int first, int second) : mField(field), mFirst(first), mSecond(second) {}
		/// <summary>
		/// 读取当前数组元素的值。
		/// </summary>
		/// <returns>下标有效时返回对应值，否则返回 T 的默认值。</returns>
		operator T() const
		{
			auto p = ResolvePVZArray(mField, M, mFirst, mSecond, nullptr);
			if (!p) return T{};
			if (M == Member::ZombieAllowed)
				return static_cast<T>(*static_cast<unsigned char*>(p) != 0);
			else
				return *static_cast<const T*>(p);
		}
		/// <summary>
		/// 通过加载器写入指定值并同步关联状态。
		/// </summary>
		/// <param name="value">要写入的值。</param>
		/// <returns>传入的值。此返回值不表示写入是否成功。</returns>
		T operator=(T value)
		{
			int data = static_cast<int>(value);
			ResolvePVZArray(mField, M, mFirst, mSecond, &data);
			return value;
		}
		/// <summary>
		/// 读取另一元素的值并写入当前元素。
		/// </summary>
		/// <param name="value">要读取的源元素。</param>
		/// <returns>从源元素读取的值。</returns>
		T operator=(const Value& value) { return *this = static_cast<T>(value); }

		/// <summary>
		/// 读取当前值并在增加指定数量后写回。
		/// </summary>
		/// <param name="n">要增加的数量。</param>
		/// <returns>计算得到的新值。</returns>
		T operator+=(int n) { return *this = static_cast<T>(*this) + n; }
		/// <summary>
		/// 读取当前值并在减少指定数量后写回。
		/// </summary>
		/// <param name="n">要减少的数量。</param>
		/// <returns>计算得到的新值。</returns>
		T operator-=(int n) { return *this = static_cast<T>(*this) - n; }
		/// <summary>
		/// 将当前元素值加一并写回。
		/// </summary>
		/// <returns>计算得到的新值。</returns>
		T operator++() { return *this += 1; }
		/// <summary>
		/// 将当前元素值减一并写回。
		/// </summary>
		/// <returns>计算得到的新值。</returns>
		T operator--() { return *this -= 1; }
		/// <summary>
		/// 将当前元素值加一并写回。
		/// </summary>
		/// <returns>写入前的值。</returns>
		T operator++(int) { T old = *this; ++*this; return old; }
		/// <summary>
		/// 将当前元素值减一并写回。
		/// </summary>
		/// <returns>写入前的值。</returns>
		T operator--(int) { T old = *this; --*this; return old; }
	};

	/// <summary>
	/// 按数组成员的写入规则选择引用或代理访问方式。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">数组元素的类型。</typeparam>
	/// <remarks>普通元素直接返回引用。需要同步地形等状态的成员由相应特化负责写回。</remarks>
	template<Member M, class T, bool = HasSetter<M>>
	struct Access
	{
		/// <summary>
		/// 取得可直接访问的数组元素引用。
		/// </summary>
		/// <param name="field">原版数组成员的地址。</param>
		/// <param name="first">第一维下标。</param>
		/// <param name="second">第二维下标，一维数组传 0。</param>
		/// <returns>有效元素的引用。下标无效时返回线程内的占位对象，写入不会修改游戏数组。</returns>
		/// <remarks>检查下标请使用 Contains。</remarks>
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

	/// <summary>
	/// 为需要联动写入的成员提供可赋值的访问结果。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">数组元素的类型。</typeparam>
	template<Member M, class T>
	struct Access<M, T, true>
	{
		/// <summary>
		/// 按成员和下标创建可读写的元素代理。
		/// </summary>
		/// <param name="field">原版数组成员的地址。</param>
		/// <param name="first">第一维下标。</param>
		/// <param name="second">第二维下标，一维数组传 0。</param>
		/// <returns>读写时由加载器解析下标的代理对象。</returns>
		static Value<M, T> Get(const void* field, int first, int second)
		{
			return { field, first, second };
		}
	};

	/// <summary>
	/// 为有联动写入规则的只读成员提供按值读取。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">数组元素的类型。</typeparam>
	template<Member M, class T>
	struct Access<M, const T, true>
	{
		/// <summary>
		/// 读取指定下标对应的元素。
		/// </summary>
		/// <param name="field">原版数组成员的地址。</param>
		/// <param name="first">第一维下标。</param>
		/// <param name="second">第二维下标，一维数组传 0。</param>
		/// <returns>读取到的值，无法解析时为 T 的默认值。</returns>
		static T Get(const void* field, int first, int second)
		{
			return Value<M, T>(field, first, second);
		}
	};

	/// <summary>
	/// 保留原版内存布局的一维数组视图。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">数组元素的类型。</typeparam>
	/// <typeparam name="N">原版内嵌数组的长度。</typeparam>
	/// <remarks>通过成员本身的 [] 访问扩展项。实际可用下标由 Contains 判断。</remarks>
	template<Member M, class T, int N>
	struct ListView
	{
		/// <summary>用于保持原版布局的内嵌存储，不能直接用它索引扩展项。</summary>
		T mOriginal[N];
		/// <summary>
		/// 检查一维下标在当前实例中是否可用。
		/// </summary>
		/// <param name="index">从 0 开始的下标。</param>
		/// <returns>可以解析此元素时返回 true。</returns>
		bool Contains(int index) const { return ResolvePVZArray(this, M, index, 0, nullptr) != nullptr; }
		/// <summary>
		/// 访问指定位置的元素。
		/// </summary>
		/// <param name="index">从 0 开始的下标，访问前可用 Contains 检查。</param>
		/// <returns>根据成员的写入规则返回引用或可读写代理。</returns>
		decltype(auto) operator[](int index) { return Access<M, T>::Get(this, index, 0); }
		/// <summary>
		/// 只读访问指定位置的元素。
		/// </summary>
		/// <param name="index">从 0 开始的下标，访问前可用 Contains 检查。</param>
		/// <returns>元素的只读引用或值。</returns>
		decltype(auto) operator[](int index) const { return Access<M, const T>::Get(this, index, 0); }
	};

	/// <summary>
	/// 保留原版内存布局的二维数组视图。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">数组元素的类型。</typeparam>
	/// <typeparam name="X">原版第一维的长度。</typeparam>
	/// <typeparam name="Y">原版第二维的长度。</typeparam>
	/// <remarks>用原成员的连续两次下标操作访问元素，扩展列和原版内嵌存储不保证连续。</remarks>
	template<Member M, class T, int X, int Y>
	struct GridView
	{
		/// <summary>
		/// 固定第一维下标后用于选择第二维的列视图。
		/// </summary>
		/// <typeparam name="U">元素类型，只读视图使用 const 限定。</typeparam>
		template<class U>
		struct Column
		{
			/// <summary>所属二维数组成员的地址。</summary>
			const void* mField;
			/// <summary>本列对应的第一维下标。</summary>
			int mFirst;
			/// <summary>
			/// 访问本列中指定位置的元素。
			/// </summary>
			/// <param name="second">从 0 开始的第二维下标。</param>
			/// <returns>按成员和只读限定返回元素引用、值或可写代理。</returns>
			decltype(auto) operator[](int second) const { return Access<M, U>::Get(mField, mFirst, second); }
		};
		/// <summary>保留原版布局的二维存储，不能直接用它遍历扩展项。</summary>
		T mOriginal[X][Y];
		/// <summary>
		/// 判断这对下标在当前实例中是否可用。
		/// </summary>
		/// <param name="x">从 0 开始的第一维下标。</param>
		/// <param name="y">从 0 开始的第二维下标。</param>
		/// <returns>可以解析此元素时返回 true。</returns>
		bool Contains(int x, int y) const { return ResolvePVZArray(this, M, x, y, nullptr) != nullptr; }
		/// <summary>
		/// 选择第一维下标对应的列。
		/// </summary>
		/// <param name="x">从 0 开始的第一维下标。</param>
		/// <returns>供第二次下标操作使用的可读写列视图。</returns>
		Column<T> operator[](int x) { return { this, x }; }
		/// <summary>
		/// 选择第一维下标对应的列。
		/// </summary>
		/// <param name="x">从 0 开始的第一维下标。</param>
		/// <returns>供第二次下标操作使用的只读列视图。</returns>
		Column<const T> operator[](int x) const { return { this, x }; }
	};

#ifdef MODLOADOR_EXPORTS
	/// <summary>
	/// 在加载器内部保留原版的一维定长数组布局。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">元素类型。</typeparam>
	/// <typeparam name="N">原版数组长度。</typeparam>
	template<Member M, class T, int N> using List = T[N];
	/// <summary>
	/// 在加载器内部保留原版的二维定长数组布局。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">元素类型。</typeparam>
	/// <typeparam name="X">原版第一维长度。</typeparam>
	/// <typeparam name="Y">原版第二维长度。</typeparam>
	template<Member M, class T, int X, int Y> using Grid = T[X][Y];
#else
	/// <summary>
	/// Mod 端的一维数组成员。使用 [] 访问元素，使用 Contains 检查下标。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">元素类型。</typeparam>
	/// <typeparam name="N">原版内嵌数组长度，不限制扩展项的下标。</typeparam>
	template<Member M, class T, int N> using List = ListView<M, T, N>;
	/// <summary>
	/// Mod 端的二维数组成员。使用连续两次 [] 访问元素，使用 Contains 检查下标。
	/// </summary>
	/// <typeparam name="M">原版数组成员类别。</typeparam>
	/// <typeparam name="T">元素类型。</typeparam>
	/// <typeparam name="X">原版内嵌数组的第一维长度。</typeparam>
	/// <typeparam name="Y">原版内嵌数组的第二维长度。</typeparam>
	template<Member M, class T, int X, int Y> using Grid = GridView<M, T, X, Y>;
#endif
}
