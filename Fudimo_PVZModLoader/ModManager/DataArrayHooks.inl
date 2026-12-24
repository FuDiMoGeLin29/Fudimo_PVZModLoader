// 1051 把大部分 DataArrayInitialize / Dispose 内联在各对象持有者中。
// 只替换对象块的 new[] / delete[]，原版仍负责对象构造、析构、ID 和空闲链。
namespace DataArrayHooks
{
	static_assert(sizeof(DataArray<Plant>) == 0x1C);
	static_assert(offsetof(SaveGameContext, mFailed) == 0x20 && offsetof(SaveGameContext, mReading) == 0x21);

	// 1051 的各个实例共用这段头部，部分不同类型还共用同一个 SyncDataArray。
	struct Pool
	{
		void* mBlock;
		unsigned int mMaxUsedCount, mMaxSize, mFreeListHead, mSize;

		bool Reserve(unsigned int count)
		{
			return DataArrayStorage::Reserve(mBlock, mMaxSize, count);
		}

		bool PrepareRead()
		{
			if (mSize > mMaxUsedCount || mFreeListHead > mMaxUsedCount ||
				(mSize == mMaxUsedCount) != (mFreeListHead == mMaxUsedCount) ||
				!Reserve(mMaxUsedCount)) return false;
			return true;
		}
	};
	static_assert(sizeof(Pool) == offsetof(DataArray<Zombie>, mNextKey));

	template<class T, size_t Stride>
	void __stdcall NewBlock(Register& r)
	{
		static_assert(sizeof(typename DataArray<T>::DataArrayItem) == Stride);
		auto bytes = *reinterpret_cast<unsigned int*>(r.esp);
		r.eax = reinterpret_cast<int>(DataArrayStorage::Allocate(Stride, bytes / Stride));
	}

	void __stdcall DeleteBlock(Register& r)
	{
		DataArrayStorage::Release(*reinterpret_cast<void**>(r.esp));
	}

	template<int32_t Register::*Reg>
	void __stdcall BeforeAlloc(Register& r)
	{
		auto& pool = *reinterpret_cast<Pool*>(r.*Reg);
		if (pool.mFreeListHead <= pool.mMaxUsedCount && pool.mSize < DATA_ARRAY_SLOT_LIMIT &&
			pool.Reserve(pool.mFreeListHead + 1)) return;

		// 这些原版入口的调用者会立即写入返回对象，不能返回空指针或覆盖仍在使用的槽位。
		RaiseException(ERROR_NOT_ENOUGH_MEMORY, EXCEPTION_NONCONTINUABLE, 0, nullptr);
	}

	void __stdcall BeforeSync(Register& r)
	{
		auto& save = *reinterpret_cast<SaveGameContext*>(r.edi);
		auto& pool = *reinterpret_cast<Pool*>(r.ebp);
		if (save.mReading && (save.mFailed || !pool.PrepareRead()))
		{
			// SyncBytes 失败后仍会清零目标缓冲区，必须同时把本次长度置零。
			save.mFailed = true;
			pool.mFreeListHead = pool.mMaxUsedCount = pool.mSize = 0;
		}
	}

	// 一组相关 Hook 全部安装成功后才启用。失败时按逆序恢复，避免分配与释放路径不配对。
	class Installer
	{
		std::vector<void*> mHooks;
		bool mSuccess = true;
	public:
		void Add(int address, HookCallBack callback, OriginalCodeLocation location = OriginalCodeLocation_Behind)
		{
			if (!mSuccess) return;
			auto target = reinterpret_cast<void*>(address);
			if (HookBegin(target, callback, location) == ErrorOk)
				mHooks.push_back(target);
			else
				mSuccess = false;
		}

		void ReplaceCall(int address, int target, HookCallBack callback)
		{
			int displacement;
			memcpy(&displacement, (void*)(address + 1), sizeof(displacement));
			if (*(BYTE*)address != 0xE8 || address + 5 + displacement != target)
				mSuccess = false;
			Add(address, callback, OriginalCodeLocation_Without);
		}

		bool Finish()
		{
			if (!mSuccess)
				for (auto i = mHooks.rbegin(); i != mHooks.rend(); ++i) HookStop(*i);
			return mSuccess;
		}
	};

	void InstallRenderQueue(Installer& hooks);

	bool Init()
	{
		Installer hooks;
		InstallRenderQueue(hooks);
		for (int address : {
			0x40514D, 0x40517A, 0x405642, // AttachmentHolder
			0x408752, 0x408783, 0x4087B2, 0x4087E1, 0x408812, 0x408843, // Board
			0x4088D9, 0x40890A, 0x40893A, 0x40896A, 0x40899B, 0x4089CB,
			0x41DD82, 0x41DE61, 0x41DF42, 0x41E022, 0x41E101, 0x41E1A1,
			0x4454D4, 0x445510, 0x445558, 0x4455B1, // EffectSystem
			0x47352D, 0x47355A, 0x474662, // ReanimationHolder
			0x48A67B, 0x48A6ED, // StoreScreen
			0x51888D, 0x5188B6, 0x5188DD, 0x5189B2, 0x5189DB, 0x518A06 }) // TodParticleHolder
			hooks.ReplaceCall(address, 0x61C19F, DeleteBlock);

		hooks.ReplaceCall(0x407CB4, 0x60AE9B, NewBlock<Zombie, 0x15C>);
		hooks.ReplaceCall(0x407CE6, 0x60AE9B, NewBlock<Plant, 0x14C>);
		hooks.ReplaceCall(0x407D13, 0x60AE9B, NewBlock<Projectile, 0x94>);
		hooks.ReplaceCall(0x407D40, 0x60AE9B, NewBlock<Coin, 0xD8>);
		hooks.ReplaceCall(0x407D6D, 0x60AE9B, NewBlock<LawnMower, 0x48>);
		hooks.ReplaceCall(0x407D9E, 0x60AE9B, NewBlock<GridItem, 0xEC>);
		hooks.ReplaceCall(0x489F6C, 0x60AE9B, NewBlock<Coin, 0xD8>);
		hooks.ReplaceCall(0x44541E, 0x60AE9B, NewBlock<Trail, 0xEC>);
		hooks.ReplaceCall(0x445443, 0x60AE9B, NewBlock<Reanimation, 0xA0>);
		hooks.ReplaceCall(0x445463, 0x60AE9B, NewBlock<Attachment, 0x30C>);
		hooks.ReplaceCall(0x518908, 0x60AE9B, NewBlock<TodParticleSystem, 0x2C>);
		hooks.ReplaceCall(0x51892B, 0x60AE9B, NewBlock<TodParticleEmitter, 0xB0>);
		hooks.ReplaceCall(0x518949, 0x60AE9B, NewBlock<TodParticle, 0xA0>);

		for (int address : { 0x405660, 0x41DDA0, 0x41DE80, 0x41E120, 0x41E1C0, 0x474680, 0x518CB0 })
			hooks.Add(address, BeforeAlloc<&Register::esi>);
		for (int address : { 0x41DF60, 0x41E040, 0x518C20 })
			hooks.Add(address, BeforeAlloc<&Register::edi>);
		hooks.Add(0x518B90, BeforeAlloc<&Register::edx>);

		// 这些原版调用点会在 DataArrayAlloc 之前检查剩余容量。
		// AddZombieInRow 在只剩一个空位时就拒绝生成。Mod 直接分配或读档也会到达这个边界。
		hooks.Add(0x40DDCC, [](Register& r) {
			auto& zombies = ((Board*)r.esi)->mZombies;
			zombies.Reserve(zombies.mSize + 2);
		});
		hooks.Add(0x518A70, [](Register& r) {
			auto& systems = ((TodParticleHolder*)r.esi)->mParticleSystems;
			systems.Reserve(systems.mSize + 1);
		});
		hooks.Add(0x518A8F, [](Register& r) {
			auto& emitters = ((TodParticleHolder*)r.esi)->mEmitters;
			auto count = *(unsigned int*)(r.ebx + 4);
			if (count <= DATA_ARRAY_SLOT_LIMIT) emitters.Reserve(emitters.mSize + count);
		});
		hooks.Add(0x516E99, [](Register& r) {
			auto& emitters = ((TodParticleHolder*)r.eax)->mEmitters;
			emitters.Reserve(emitters.mSize + 1);
		});
		hooks.Add(0x516174, [](Register& r) {
			auto& particles = ((TodParticleHolder*)r.ecx)->mParticles;
			particles.Reserve(particles.mSize + 1);
		});

		for (int address : { 0x482266, 0x482356, 0x482446, 0x482536, 0x482626,
			0x482726, 0x482816, 0x482906, 0x4829F6, 0x482AE6 })
			hooks.Add(address, BeforeSync);
		return hooks.Finish();
	}
}
