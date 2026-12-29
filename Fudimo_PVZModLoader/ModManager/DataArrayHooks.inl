#include "HookInstaller.h"
#include "SeedBankPages.h"
#include <type_traits>
#include <bitset>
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
		unsigned int mNextKey = DATA_ARRAY_KEY_FIRST;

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

		void Invalidate()
		{
			mFreeListHead = mMaxUsedCount = mSize = 0;
		}

		// 1051 只用空闲槽的 mID 串链，但也把已析构的对象区域写入文件。
		// 在存档缓冲区的首个空闲槽记录下次分配的键。保留原版块长、链表和内存中的槽位。
		struct SavedKey
		{
			unsigned int magic;
			unsigned short key, inverse;
		};
		static constexpr unsigned int KEY_MAGIC = 0x314B4144; // DAK1

		// SyncBytes 刚写完的完整对象块。即使池已满，也能校验并取得这一份存档副本。
		unsigned char* SavedBlock(Sexy::Buffer& buffer, size_t stride) const
		{
			if (!mMaxUsedCount || mMaxUsedCount > mMaxSize || mMaxUsedCount > DATA_ARRAY_SLOT_LIMIT ||
				buffer.mWriteBitPos < 0 || buffer.mWriteBitPos % 8 ||
				buffer.mWriteBitPos > buffer.mDataBitSize) return nullptr;
			size_t end = buffer.mWriteBitPos / 8;
			size_t length = mMaxUsedCount * stride;
			auto bytes = const_cast<unsigned char*>(buffer.GetDataPtr());
			if (!bytes || end < length + sizeof(int)) return nullptr;
			auto block = bytes + end - length;
			unsigned int written;
			memcpy(&written, block - sizeof(written), sizeof(written));
			return written == length ? block : nullptr;
		}

		void StoreKey(unsigned char* block, size_t stride, size_t idOffset) const
		{
			if (mFreeListHead >= mMaxUsedCount || mSize >= mMaxUsedCount || !mNextKey ||
				mNextKey >= DATA_ARRAY_MAX_SIZE || idOffset < sizeof(SavedKey)) return;
			auto slot = block + stride * mFreeListHead;
			unsigned int link;
			memcpy(&link, slot + idOffset, sizeof(link));
			if (link > mMaxUsedCount || link == mFreeListHead) return;
			SavedKey data = { KEY_MAGIC, (unsigned short)mNextKey, (unsigned short)~mNextKey };
			memcpy(slot, &data, sizeof(data));
		}

		// 高 16 位为零的槽位应恰好组成一条空闲链。旧存档没有分配键，用存活对象估算。
		bool RestoreIDs(size_t stride, size_t idOffset)
		{
			if (mMaxUsedCount > mMaxSize || mMaxUsedCount > DATA_ARRAY_SLOT_LIMIT || mSize > mMaxUsedCount ||
				mFreeListHead > mMaxUsedCount || (mMaxUsedCount && !mBlock)) return false;
			if (!mMaxUsedCount) return true;
			auto idAt = [&](unsigned int i) {
				unsigned int id;
				memcpy(&id, (const char*)mBlock + stride * i + idOffset, sizeof(id));
				return id;
			};
			unsigned int active = 0, last = 0, occupiedEnd = 0;
			std::bitset<DATA_ARRAY_MAX_SIZE> keys;
			for (unsigned int i = 0; i < mMaxUsedCount; ++i)
			{
				unsigned int id = idAt(i);
				unsigned int key = id >> DATA_ARRAY_KEY_SHIFT;
				if (!key) continue;
				if ((id & DATA_ARRAY_INDEX_MASK) != i) return false;
				++active;
				occupiedEnd = i + 1;
				keys[key] = true;
				if (key > last) last = key;
			}
			if (active != mSize) return false;

			unsigned int index = mFreeListHead;
			for (unsigned int n = mSize; n < mMaxUsedCount; ++n)
			{
				if (index >= mMaxUsedCount) return false;
				index = idAt(index);
			}
			if (index != mMaxUsedCount) return false;
			if (mFreeListHead < mMaxUsedCount && idOffset >= sizeof(SavedKey))
			{
				SavedKey data;
				auto slot = (unsigned char*)mBlock + stride * mFreeListHead;
				memcpy(&data, slot, sizeof(data));
				if (data.magic == KEY_MAGIC && data.key && data.key == (unsigned short)~data.inverse)
				{
					memset(slot, 0, sizeof(data));
					mNextKey = data.key;
					return true;
				}
			}
			// 若尾部槽已释放，至少还分配过这些槽位。旧档无法得知确切的历史复用次数。
			auto next = (last ? last + 1 : mNextKey) + (mMaxUsedCount - occupiedEnd);
			if (!next || next >= DATA_ARRAY_MAX_SIZE)
			{
				next = DATA_ARRAY_KEY_FIRST;
				while (next < DATA_ARRAY_MAX_SIZE && keys[next]) ++next;
			}
			mNextKey = next == DATA_ARRAY_MAX_SIZE ? DATA_ARRAY_KEY_FIRST : next;
			return true;
		}
	};
	static_assert(sizeof(Pool) == offsetof(DataArray<Zombie>, mName));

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
			pool.Invalidate();
		}
	}

	// Coin 的 ID 在 +0xD0，+0xD4 是对齐填充。统一使用实际成员偏移。
	static_assert(offsetof(DataArray<Coin>::DataArrayItem, mID) == 0xD0);
	static_assert(offsetof(DataArray<Trail>::DataArrayItem, mID) == offsetof(DataArray<GridItem>::DataArrayItem, mID));
	static_assert(offsetof(DataArray<Reanimation>::DataArrayItem, mID) == offsetof(DataArray<TodParticle>::DataArrayItem, mID));
	template<class T>
	void __stdcall AfterSync(Register& r)
	{
		auto& save = *reinterpret_cast<SaveGameContext*>(r.edi);
		auto& pool = *reinterpret_cast<Pool*>(r.ebp);
		using Item = typename DataArray<T>::DataArrayItem;
		if (!save.mReading)
		{
			if (save.mFailed) return;
			auto block = pool.SavedBlock(save.mBuffer, sizeof(Item));
			if (!block) return;
			pool.StoreKey(block, sizeof(Item), offsetof(Item, mID));
			if constexpr (std::is_same_v<T, TodParticleSystem>)
				SeedBankPages::ExpireSavedParticles(block, pool.mMaxUsedCount);
			return;
		}
		if (save.mFailed || !pool.RestoreIDs(sizeof(Item), offsetof(Item, mID)))
		{
			save.mFailed = true;
			pool.Invalidate();
		}
	}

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
			auto type = *(ParticleEffect*)(r.esp + 16);
			if ((unsigned)type >= NUM_PARTICLES)
			{
				auto def = GetParticleDefinition(type);
				if (!def || !def->mEmitterDefs || def->mEmitterDefCount <= 0)
				{
					r.eax = 0;
					r.eip = Asm_Ret(16);
					return;
				}
			}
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
		// SyncBytes 返回后、各类型的存档回调执行前校验。原版对相同步长的类型共用实例。
		hooks.Add(0x482274, AfterSync<Zombie>, OriginalCodeLocation_Front);
		hooks.Add(0x482364, AfterSync<Plant>, OriginalCodeLocation_Front);
		hooks.Add(0x482454, AfterSync<Projectile>, OriginalCodeLocation_Front);
		hooks.Add(0x482544, AfterSync<Coin>, OriginalCodeLocation_Front);
		hooks.Add(0x482637, AfterSync<LawnMower>, OriginalCodeLocation_Front);
		hooks.Add(0x482734, AfterSync<GridItem>, OriginalCodeLocation_Front);
		hooks.Add(0x482821, AfterSync<TodParticleSystem>, OriginalCodeLocation_Front);
		hooks.Add(0x482914, AfterSync<TodParticleEmitter>, OriginalCodeLocation_Front);
		hooks.Add(0x482A04, AfterSync<TodParticle>, OriginalCodeLocation_Front);
		hooks.Add(0x482AF4, AfterSync<Attachment>, OriginalCodeLocation_Front);
		return hooks.Finish();
	}
}
