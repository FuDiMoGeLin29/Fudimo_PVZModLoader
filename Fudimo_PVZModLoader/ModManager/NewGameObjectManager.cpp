#include "ExtendedState.h"
#include "../PVZ/PVZ.h"
#include "NewGameObjectManager.h"
#include "ExtraClassSyncFuncs.h"
#include "TypeSave.h"
#include <memory>

namespace NewGameObjectManager
{
	using TypeTable = NewTypeTable<INewGameObject, ModType::GameObject, FIRST>;
	static TypeTable gTypes;
	struct SaveHandler
	{
		IObjectSave<ModGameObject>* mSave;
		int mVersion;
	};
	static std::vector<SaveHandler> gSaves;

	GameObjectType Register(INewGameObject* object, ModInformation* mod, IObjectSave<ModGameObject>* save, int version)
	{
		if (version < 1 || (save && save->GetVTableVersion() != 1)) return OBJECT_TYPE_NONE;
		int type = gTypes.Register(mod, object);
		if (type < FIRST) return OBJECT_TYPE_NONE;
		gSaves.push_back({ save, version });
		return (GameObjectType)type;
	}

	bool Enabled() { return !gTypes.Empty(); }

	// map 节点扩容时不搬移对象。ID 在同一场地内不复用，延迟回收确保更新或绘制中可以创建和删除对象。
	struct Pool
	{
		Board* mBoard;
		unsigned mLastID = 0;
		bool mUpdating = false;
		bool mSaving = false;
		std::map<unsigned, ModGameObject> mObjects;
		std::map<const ModGameObject*, unsigned> mIDs;

		explicit Pool(Board* board) : mBoard(board) {}

		ModGameObject* Add(unsigned id, GameObjectType type)
		{
			auto [it, inserted] = mObjects.try_emplace(id);
			if (!inserted) return nullptr;
			if (id > mLastID) mLastID = id;
			auto obj = &it->second;
			obj->mID = id;
			obj->mApp = mBoard->mApp;
			obj->mBoard = mBoard;
			obj->mType = type;
			mIDs.emplace(obj, id);
			return obj;
		}

		void Dispose(ModGameObject& obj)
		{
			obj.mDead = true;
			mIDs.erase(&obj);
			if (auto e = gTypes.Find(obj.mType))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				ExtendedState::DisposalScope disposing(&obj);
				e->mObject->Dispose(&obj);
			}
			ExtendedState::ReleaseObject(mBoard, obj.mID);
		}

		void Collect()
		{
			unsigned last = mLastID;
			for (auto it = mObjects.begin(); it != mObjects.end() && it->first <= last;)
			{
				if (!it->second.mDead || !mIDs.count(&it->second)) { ++it; continue; }
				Dispose(it->second);
				it = mObjects.erase(it);
			}
		}
	};

	static std::shared_ptr<Pool> gPool;
	static std::shared_ptr<Pool> Current(const Board* b)
	{
		return gPool && gPool->mBoard == b ? gPool : nullptr;
	}

	struct SavedObject
	{
		int mType = -1;
		int mVersion = 0;
		unsigned mID = 0;
		int mX, mY, mWidth, mHeight, mVisible, mRow, mRenderOrder, mState, mCounter;
		std::vector<uint8_t> mData;
	};
	static Board* gReading;
	static unsigned gLastID;
	static std::vector<SavedObject> gPending;

	void Begin(Board* board)
	{
		gPending.clear();
		gReading = nullptr;
		ResetPool(board);
	}

	void SwapAlmanacPool()
	{
		static std::shared_ptr<Pool> preview;
		gPool.swap(preview);
	}

	void ResetPool(Board* board)
	{
		auto old = std::move(gPool);
		if (old)
			for (auto& [id, obj] : old->mObjects)
				if (old->mIDs.count(&obj)) old->Dispose(obj);
		if (board && Enabled()) gPool = std::make_shared<Pool>(board);
	}

	void Update(Board* board)
	{
		auto pool = Current(board);
		if (!pool || pool->mUpdating) return;
		pool->mUpdating = true;
		unsigned last = pool->mLastID;
		for (auto& [id, obj] : pool->mObjects)
		{
			if (id > last || gPool != pool) break;
			if (obj.mDead) continue;
			if (auto e = gTypes.Find(obj.mType))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				e->mObject->Update(&obj);
			}
		}
		if (gPool == pool) pool->Collect();
		pool->mUpdating = false;
	}

	void Draw(Board* board, unsigned id, Sexy::Graphics* g)
	{
		auto pool = Current(board);
		if (!pool || !g) return;
		auto obj = board->GameObjectTryToGet(id);
		if (!obj || !obj->mVisible) return;
		if (auto e = gTypes.Find(obj->mType))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			g->PushState();
			e->mObject->Draw(obj, g);
			g->PopState();
		}
	}

	bool HitTest(Board* board, int x, int y, HitResult* hit)
	{
		auto pool = Current(board);
		if (!pool || !hit) return false;
		ModGameObject* best = nullptr;
		unsigned last = pool->mLastID;
		for (auto& [id, obj] : pool->mObjects)
		{
			if (id > last || gPool != pool) break;
			if (obj.mDead || !obj.mVisible || (best && best->mRenderOrder > obj.mRenderOrder)) continue;
			if (auto e = gTypes.Find(obj.mType))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				if (e->mObject->MouseHitTest(&obj, x, y) && !obj.mDead) best = &obj;
			}
		}
		if (!best || best->mDead || gPool != pool) return false;
		hit->mObject = best;
		hit->mObjectType = best->mType;
		return true;
	}

	bool MouseDown(Board* board, HitResult* hit, int x, int y, int clicks)
	{
		if (!hit || hit->mObjectType < FIRST) return false;
		auto pool = Current(board);
		auto obj = (ModGameObject*)hit->mObject;
		if (!pool || !pool->mIDs.count(obj) || obj->mDead || !obj->mVisible || obj->mType != hit->mObjectType) return false;
		auto e = gTypes.Find(obj->mType);
		if (!e) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		return e->mObject->MouseDown(obj, x, y, clicks);
	}
}

ModGameObject* Board::AddGameObject(GameObjectType type, int x, int y, int row)
{
	using namespace NewGameObjectManager;
	auto pool = Current(this);
	auto e = gTypes.Find(type);
	if (!pool || !e || pool->mLastID == UINT_MAX || pool->mSaving) return nullptr;
	auto obj = pool->Add(pool->mLastID + 1, type);
	if (!obj) return nullptr;
	obj->mX = x;
	obj->mY = y;
	obj->mRow = row;
	ModResourceFiles::Scope scope(*e->mMod);
	e->mObject->Initialize(obj);
	return gPool == pool && !obj->mDead ? obj : nullptr;
}

bool Board::IterateGameObjects(ModGameObject*& obj)
{
	auto pool = NewGameObjectManager::Current(this);
	if (!pool) return false;
	auto it = pool->mObjects.begin();
	if (obj)
	{
		auto prev = pool->mIDs.find(obj);
		if (prev == pool->mIDs.end()) return false;
		it = pool->mObjects.upper_bound(prev->second);
	}
	while (it != pool->mObjects.end() && it->second.mDead) ++it;
	if (it == pool->mObjects.end()) return false;
	obj = &it->second;
	return true;
}

ModGameObject* Board::GameObjectTryToGet(unsigned id)
{
	auto pool = NewGameObjectManager::Current(this);
	if (!id || !pool) return nullptr;
	auto it = pool->mObjects.find(id);
	return it != pool->mObjects.end() && !it->second.mDead ? &it->second : nullptr;
}

unsigned Board::GameObjectGetID(const ModGameObject* obj)
{
	auto pool = NewGameObjectManager::Current(this);
	if (!obj || !pool) return 0;
	auto it = pool->mIDs.find(obj);
	return it != pool->mIDs.end() && !obj->mDead ? it->second : 0;
}
namespace NewGameObjectManager
{
	// GOB1 不写对象内存、指针或运行时类型编号。读完并验证整个数据段后，等原版场地恢复再执行 Mod 回调。
	static constexpr int HEADER = 0x31424F47;
	static constexpr int DATA_BUDGET = 16 << 20;

	static bool Fields(SaveGameContext* save, SavedObject& v)
	{
		if (!TypeSave::Sync(save, ModType::GameObject, FIRST, v.mType)) return false;
		save->SyncInt(v.mVersion);
		save->SyncBytes(&v.mID, sizeof(v.mID));
		save->SyncInt(v.mX);
		save->SyncInt(v.mY);
		save->SyncInt(v.mWidth);
		save->SyncInt(v.mHeight);
		save->SyncInt(v.mVisible);
		save->SyncInt(v.mRow);
		save->SyncInt(v.mRenderOrder);
		save->SyncInt(v.mState);
		save->SyncInt(v.mCounter);
		return !save->mFailed && v.mVersion > 0 && v.mID && v.mWidth >= 0 && v.mHeight >= 0 &&
			(unsigned)v.mVisible <= 1 && (v.mType == -1 || gTypes.Find(v.mType));
	}

	static bool Write(SaveGameContext* save, Pool& pool, int count)
	{
		save->SyncInt(count);
		save->SyncBytes(&pool.mLastID, sizeof(pool.mLastID));
		int remaining = DATA_BUDGET;
		for (auto& [id, obj] : pool.mObjects)
		{
			if (obj.mDead) continue;
			auto e = gTypes.Find(obj.mType);
			if (!e || obj.mID != id || --count < 0) return false;
			auto& handler = gSaves[obj.mType - FIRST];
			SavedObject v = { obj.mType, handler.mVersion, id, obj.mX, obj.mY, obj.mWidth, obj.mHeight,
				obj.mVisible, obj.mRow, obj.mRenderOrder, obj.mState, obj.mCounter, {} };
			if (!Fields(save, v)) return false;
			ModResourceFiles::Scope scope(*e->mMod);
			int size = 0;
			uint8_t* data = nullptr;
			if (handler.mSave) handler.mSave->SavingData(data, size, &obj, gModManager->getIExtraClass());
			bool valid = size >= 0 && size <= MAX_SYNCED_OBJECT_SAVE_SIZE && size <= remaining && (!size || data);
			if (valid)
			{
				save->SyncInt(size);
				if (size) save->SyncBytes(data, size);
				remaining -= size;
			}
			if (data) handler.mSave->SavingDataFree(data);
			if (!valid || save->mFailed) return false;
		}
		return !count && !save->mFailed;
	}

	static bool Read(SaveGameContext* save, Board* board)
	{
		int count = 0, remaining = DATA_BUDGET;
		save->SyncInt(count);
		save->SyncBytes(&gLastID, sizeof(gLastID));
		const auto& buffer = save->mBuffer;
		auto bytesLeft = [&]() {
			if (buffer.mReadBitPos < 0 || buffer.mReadBitPos > buffer.mDataBitSize) return -1;
			return (buffer.mDataBitSize - buffer.mReadBitPos) / 8;
		};
		if (save->mFailed || !gLastID || count < 0 || (unsigned)count > gLastID || count > bytesLeft() / 52) return false;
		unsigned prev = 0;
		std::vector<SavedObject> pending;
		for (int i = 0; i < count; ++i)
		{
			SavedObject v = {};
			if (!Fields(save, v) || v.mID <= prev || v.mID > gLastID || HasWarning::Cancelled()) return false;
			prev = v.mID;
			int size = 0;
			save->SyncInt(size);
			if (save->mFailed || size < 0 || size > MAX_SYNCED_OBJECT_SAVE_SIZE || size > remaining || size > bytesLeft()) return false;
			remaining -= size;
			v.mData.resize(size);
			if (size) save->SyncBytes(v.mData.data(), size);
			if (save->mFailed) return false;
			if (v.mType < FIRST || gSaves[v.mType - FIRST].mVersion != v.mVersion || (size && !gSaves[v.mType - FIRST].mSave))
			{
				if (!HasWarning::ConfirmCleanup()) return false;
				continue;
			}
			pending.emplace_back(std::move(v));
		}
		gPending.swap(pending);
		gReading = board;
		return true;
	}

	bool Sync(SaveGameContext* save, Board* board)
	{
		if (save->mReading)
		{
			gPending.clear();
			gReading = nullptr;
			return SyncOptionalHeader(save, HEADER, false) ? Read(save, board) : !save->mFailed;
		}
		auto pool = Current(board);
		if (!pool) return !save->mFailed;
		if (pool->mSaving) return false;
		int count = 0;
		for (auto& [id, obj] : pool->mObjects)
			if (!obj.mDead) ++count;
		// 还有其他 Mod 可能持有已删除实例的 ID。即使全灭也要保留分配进度，避免读档后误指向新对象。
		if (!SyncOptionalHeader(save, HEADER, pool->mLastID != 0)) return !save->mFailed;
		pool->mSaving = true;
		bool ok = Write(save, *pool, count);
		pool->mSaving = false;
		return ok;
	}

	void Restore(Board* board)
	{
		std::vector<SavedObject> pending;
		auto last = gReading == board ? gLastID : 0;
		if (gReading == board) pending.swap(gPending);
		Begin(board);
		auto pool = Current(board);
		if (!pool) return;
		pool->mLastID = last;
		for (auto& v : pending)
		{
			auto obj = pool->Add(v.mID, (GameObjectType)v.mType);
			obj->mX = v.mX;
			obj->mY = v.mY;
			obj->mWidth = v.mWidth;
			obj->mHeight = v.mHeight;
			obj->mVisible = v.mVisible != 0;
			obj->mRow = v.mRow;
			obj->mRenderOrder = v.mRenderOrder;
			obj->mState = v.mState;
			obj->mCounter = v.mCounter;
		}
		ExtendedState::Restore(board, ExtendedState::Phase::Objects);
		for (auto& v : pending)
		{
			if (pool != gPool) return;
			auto save = gSaves[v.mType - FIRST].mSave;
			auto obj = board->GameObjectTryToGet(v.mID);
			if (!save || !obj) continue;
			ModResourceFiles::Scope scope(*gTypes.Find(v.mType)->mMod);
			save->ReadingData(v.mData.empty() ? nullptr : v.mData.data(), (int)v.mData.size(), obj, gModManager->getIExtraClass());
		}
		for (auto& v : pending)
		{
			if (pool != gPool) return;
			auto obj = board->GameObjectTryToGet(v.mID);
			if (!obj) continue;
			auto e = gTypes.Find(v.mType);
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->OnLoaded(obj);
		}
	}
}
