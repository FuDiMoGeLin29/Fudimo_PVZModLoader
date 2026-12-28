#include "ExtendedState.h"
#include "../ModInterface/Internal/ExtraClassTargets.inl"
#include "../ModInterface/Internal/ModTypeQueries.inl"
#include "../PVZ/PVZ.h"
#include "../ModInterface/IExtendedSave.h"
#include "../ModInterface/IBoardSave.h"
#include "../ModInterface/IPlayerSave.h"
#include "../ModInterface/Internal/ModGameObject.h"
#include "BoardSave.h"
#include "PlayerSave.h"
#include "ModTypeManager.h"
#include "ModResourceFiles.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "MiniGameManager.h"
#include "MiniGameMap.h"
#include "SeedBankPages.h"
#include "HasWarning.h"
#include "HookInstaller.h"
#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <tuple>
#include <vector>

namespace ExtendedState
{
	using Target = ExtraClassTarget;
	using Scope = ExtraClassScope;
	using Bytes = std::vector<uint8_t>;
	using Index = std::pair<unsigned, unsigned>;
	constexpr size_t MaxBlock = 4u << 20;
	constexpr size_t MaxExtra = 1u << 20;
	constexpr size_t MaxSaves = 4096;
	static Board* gBoard;
	static LawnApp* gApp;
	static thread_local PlayerInfo* gPlayer;
	static thread_local ModGameObject* gDisposing;
	DisposalScope::DisposalScope(ModGameObject* object) : previous(gDisposing) { gDisposing = object; }
	DisposalScope::~DisposalScope() { gDisposing = previous; }

	void AttachApp(LawnApp* app) { gApp = app; }
	PlayerScope::PlayerScope(PlayerInfo* p) : previous(gPlayer) { gPlayer = p; }
	PlayerScope::~PlayerScope() { gPlayer = previous; }
	static PlayerInfo* CurrentPlayer()
	{
		if (gPlayer) return gPlayer;
		auto app = gBoard && gBoard->mApp ? gBoard->mApp : gApp;
		return app ? app->mPlayerInfo : nullptr;
	}

	// Slot numbers are bounded by the owning array. The full DataArray ID,
	// including its generation, prevents a newly allocated object inheriting bytes.
	struct Instance
	{
		Index index{};
		unsigned generation = 0;
		void* ptr = nullptr;
	};
	struct Context
	{
		Board* board;
		PlayerInfo* player;
		EffectSystem* Effects() const
		{
			auto app = board && board->mApp ? board->mApp : gApp;
			return app ? app->mEffectSystem : nullptr;
		}
	};
	static bool ValidArray(unsigned used, unsigned capacity)
	{
		return used <= capacity && used <= (unsigned)DATA_ARRAY_INDEX_MASK + 1;
	}

	template<class T, class Locate>
	static bool InArray(DataArray<T>* array, const void* ptr, unsigned index, Instance& out,
		unsigned stride, size_t offset, size_t elemSize, Locate locate)
	{
		if (!array || !array->mBlock || !ValidArray(array->mMaxUsedCount, array->mMaxSize)) return false;
		unsigned slot = index / stride, part = index % stride;
		if (ptr)
		{
			auto base = (uintptr_t)array->mBlock;
			if ((uintptr_t)ptr < base) return false;
			auto pos = (uintptr_t)ptr - base;
			slot = pos / sizeof(*array->mBlock);
			auto within = pos % sizeof(*array->mBlock);
			if (within < offset || (within - offset) % elemSize) return false;
			part = (within - offset) / elemSize;
			if (part >= stride) return false;
		}
		if (slot >= array->mMaxUsedCount) return false;
		auto& item = array->mBlock[slot];
		if (!(item.mID >> DATA_ARRAY_KEY_SHIFT) || (item.mID & DATA_ARRAY_INDEX_MASK) != slot) return false;
		void* live = locate(item.mItem, part);
		if (!live || (ptr && live != ptr)) return false;
		out = { { slot * stride + part, 0 }, item.mID, live };
		return true;
	}
	template<class T>
	static bool InArray(DataArray<T>* array, const void* ptr, unsigned index, Instance& out)
	{
		return InArray(array, ptr, index, out, 1, 0, sizeof(T), [](T& item, unsigned) -> T* {
			if constexpr (std::is_same_v<T, TodParticle>)
				return &item;
			else return item.mDead ? nullptr : &item;
		});
	}
	static std::pair<unsigned, unsigned> Dimensions(Board* board)
	{
		auto map = MiniGameManager::GetBoardMap(board);
		if (!map) return { MAX_GRID_SIZE_X, MAX_GRID_SIZE_Y };
		return { (unsigned)map->GetColumns(), (unsigned)map->GetRows() };
	}
	static bool Named(Target target)
	{
		switch (target)
		{
#define FUDIMO_NAMED_STATE(Name) case Target::Name: return true;
		FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
		default: return false;
		}
	}
	// Most type IDs do not move until restart. Audio slots may be released, reused
	// and reassigned while the same player and board are still active.
	static int TypeKey(ModType kind, const char* name)
	{
		return kind == ModType::Sound ? ModTypeManager::FindSoundKey(name) : ModTypeManager::Find(kind, name);
	}
	static const char* TypeNameForKey(ModType kind, unsigned index)
	{
		if (kind == ModType::Sound)
		{
			const auto& sounds = ModTypeManager::SoundKeys();
			return index < sounds.size() ? sounds[index].name : nullptr;
		}
		return index <= INT_MAX ? ModTypeManager::GetName(kind, (int)index) : nullptr;
	}

	static bool Resolve(const ExtraClassKey& key, Context c, const void* ptr, Index requested, Instance& out, bool clearing = false)
	{
		auto b = c.board;
		auto p = c.player;
		if (key.mScope == Scope::Player && !p) return false;
		if (key.mScope == Scope::Board && !b &&
			(key.mTarget < Target::ParticleSystem || key.mTarget > Target::AttachEffect)) return false;
		auto [i, second] = requested;
		if (key.mTarget != Target::GridSquare && second) return false;
		out = { requested, 0, nullptr };
		auto singleton = [&](void* owner) {
			if (!owner || (ptr && ptr != owner) || i) return false;
			out.ptr = owner;
			return true;
		};
		switch (key.mTarget)
		{
		case Target::Board: return singleton(b);
		case Target::Player: return singleton(p);
		case Target::PottedPlant:
			if (!p || (unsigned)p->mNumPottedPlants > MAX_POTTED_PLANTS) return false;
			if (ptr)
			{
				auto dist = (uintptr_t)ptr - (uintptr_t)p->mPottedPlant;
				if (dist % sizeof(PottedPlant)) return false;
				i = dist / sizeof(PottedPlant);
			}
			if (i >= (unsigned)p->mNumPottedPlants) return false;
			out = { { i, 0 }, 0, &p->mPottedPlant[i] };
			return true;
		case Target::GridSquare:
		case Target::PlantRow:
		{
			if (ptr && ptr != b) return false;
			auto [cols, rows] = Dimensions(b);
			return key.mTarget == Target::GridSquare ? i < cols && second < rows : i < rows;
		}
		case Target::Type:
			return !ptr && TypeNameForKey(key.mKind, i);
		case Target::SeedPacket:
		{
			auto bank = b->mSeedBank;
			if (!bank || !SeedBankPages::Valid(bank)) return false;
			if (ptr)
			{
				for (i = 0; i < (unsigned)bank->mNumPackets; ++i)
					if (SeedBankPages::Packet(bank, (int)i) == ptr) break;
			}
			if (i >= (unsigned)bank->mNumPackets) return false;
			out = { { i, 0 }, 0, SeedBankPages::Packet(bank, (int)i) };
			return out.ptr != nullptr;
		}
		case Target::GameObject:
			if (gDisposing && gDisposing->mBoard == b && (ptr ? ptr == gDisposing : i == gDisposing->mID))
			{
				unsigned id = gDisposing->mID;
				out = { { id, 0 }, id, gDisposing };
				return true;
			}
			if (ptr) i = b->GameObjectGetID((const ModGameObject*)ptr);
			if (!i) return false;
			out = { { i, 0 }, i, b->GameObjectTryToGet(i) };
			return out.ptr && (!ptr || ptr == out.ptr);
		case Target::MagnetItem:
			return InArray(&b->mPlants, ptr, i, out, MAX_MAGNET_ITEMS, offsetof(Plant, mMagnetItems),
				sizeof(MagnetItem), [clearing](Plant& plant, unsigned n) -> MagnetItem* {
					auto item = &plant.mMagnetItems[n];
					return !plant.mDead && (clearing || item->mItemType != MAGNET_ITEM_NONE) ? item : nullptr;
				});
		case Target::Helm:
		case Target::Shield:
			if (!InArray(&b->mZombies, ptr, i, out)) return false;
			return key.mTarget == Target::Helm ? ((Zombie*)out.ptr)->mHelmType != HELMTYPE_NONE :
				((Zombie*)out.ptr)->mShieldType != SHIELDTYPE_NONE;
		case Target::ProjectileMotion: return InArray(&b->mProjectiles, ptr, i, out);
		case Target::CoinMotion: return InArray(&b->mCoins, ptr, i, out);
		case Target::ScaryPot:
		case Target::ZenTool:
			return InArray(&b->mGridItems, ptr, i, out) && ((GridItem*)out.ptr)->mGridItemType ==
				(key.mTarget == Target::ScaryPot ? GRIDITEM_SCARY_POT : GRIDITEM_ZEN_TOOL);
		default: break;
		}
		if (Named(key.mTarget)) return !ptr && i == 0;
		auto e = c.Effects();
		if (!e) return false;
		auto particles = e->mParticleHolder;
		switch (key.mTarget)
		{
		case Target::ParticleSystem: return particles && InArray(&particles->mParticleSystems, ptr, i, out);
		case Target::ParticleEmitter: return particles && InArray(&particles->mEmitters, ptr, i, out);
		case Target::Particle: return particles && InArray(&particles->mParticles, ptr, i, out);
		case Target::Trail: return e->mTrailHolder && InArray(&e->mTrailHolder->mTrails, ptr, i, out);
		case Target::Attachment: return e->mAttachmentHolder && InArray(&e->mAttachmentHolder->mAttachments, ptr, i, out);
		case Target::AttachEffect:
			return e->mAttachmentHolder && InArray(&e->mAttachmentHolder->mAttachments, ptr, i, out,
				MAX_EFFECTS_PER_ATTACHMENT, offsetof(Attachment, mEffectArray), sizeof(AttachEffect),
				[](Attachment& a, unsigned n) -> AttachEffect* {
					return !a.mDead && (unsigned)a.mNumEffects <= MAX_EFFECTS_PER_ATTACHMENT &&
						n < (unsigned)a.mNumEffects ? &a.mEffectArray[n] : nullptr;
				});
		default: return false;
		}
	}

	struct Slot
	{
		unsigned generation = 0;
		Bytes bytes;
	};
	struct Pending
	{
		Index index;
		unsigned generation;
		size_t offset;
	};
	struct Batch
	{
		Bytes data;
		unsigned extra = 0;
		std::vector<int> handlers;
		std::vector<Pending> records;
	};
	struct Storage
	{
		std::map<Index, Slot> slots;
		Batch pending;
		bool hadRecord = false;

		void* Get(const Instance& obj, size_t size)
		{
			if (!size) return nullptr;
			auto& slot = slots[obj.index];
			if (slot.generation != obj.generation || slot.bytes.size() != size)
			{
				slot.generation = obj.generation;
				slot.bytes.assign(size, 0);
			}
			return slot.bytes.data();
		}
	};
	struct Handler
	{
		std::string name;
		int version;
		ModInterface* save;
	};
	static const char* TargetName(Target target)
	{
		switch (target)
		{
		case Target::Board: return "Board";
		case Target::Player: return "Player";
		case Target::GridSquare: return "GridSquare";
		case Target::PlantRow: return "PlantRow";
		case Target::Type: return "Type";
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) case Target::Name: return #Name;
#define FUDIMO_NAMED_STATE(Name) case Target::Name: return #Name;
		FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
		FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_INSTANCE_STATE
		default: return nullptr;
		}
	}
	static const char* KindName(ModType kind)
	{
		switch (kind)
		{
#define FUDIMO_TYPE_QUERY(Name, Kind) case ModType::Kind: return #Kind;
			FUDIMO_FOR_EACH_MOD_TYPE(FUDIMO_TYPE_QUERY, FUDIMO_TYPE_QUERY, FUDIMO_TYPE_QUERY)
#undef FUDIMO_TYPE_QUERY
		default: return nullptr;
		}
	}
	static Phase GetPhase(Target target)
	{
		switch (target)
		{
		case Target::GameObject: return Phase::Objects;
		case Target::Board: case Target::Type:
		case Target::ParticleSystem: case Target::ParticleEmitter: case Target::Particle:
		case Target::Trail: case Target::Attachment: case Target::AttachEffect:
			return Phase::Effects;
		default: return Named(target) ? Phase::Effects : Phase::Board;
		}
	}

	// Snapshot keys, never object pointers. A Save callback can remove or create objects.
	static bool Snapshot(const ExtraClassKey& key, Context c, const Storage& state, bool enumerate,
		std::vector<Pending>& objects)
	{
		auto b = c.board;
		auto p = c.player;
		auto add = [&](unsigned index, unsigned second = 0) {
			Instance obj;
			if (Resolve(key, c, nullptr, { index, second }, obj))
				objects.push_back({ obj.index, obj.generation, 0 });
		};
		if (!enumerate)
		{
			for (const auto& [index, slot] : state.slots)
			{
				Instance obj;
				if (Resolve(key, c, nullptr, index, obj) && obj.generation == slot.generation &&
					std::any_of(slot.bytes.begin(), slot.bytes.end(), [](uint8_t n) { return n != 0; }))
					objects.push_back({ index, obj.generation, 0 });
			}
			return true;
		}
		auto e = c.Effects();
		auto ph = e ? e->mParticleHolder : nullptr;
		auto array = [&](const auto& items, unsigned stride = 1) {
			if (!ValidArray(items.mMaxUsedCount, items.mMaxSize) || (items.mMaxUsedCount && !items.mBlock)) return false;
			for (unsigned i = 0; i < items.mMaxUsedCount * stride; ++i) add(i);
			return true;
		};
		switch (key.mTarget)
		{
		case Target::Type:
			if (key.mKind == ModType::Sound)
			{
				for (unsigned i = 0; i < ModTypeManager::SoundKeys().size(); ++i) add(i);
			}
			else for (int type : ModTypeManager::GetTypes(key.mKind)) add(type);
			break;
		case Target::GridSquare:
		case Target::PlantRow:
		{
			auto [cols, rows] = Dimensions(b);
			if (key.mTarget == Target::PlantRow) cols = 1;
			if (rows && cols > MaxBlock / 12 / rows) return false;
			for (unsigned row = 0; row < rows; ++row)
				for (unsigned col = 0; col < cols; ++col)
					if (key.mTarget == Target::PlantRow) add(row); else add(col, row);
			break;
		}
		case Target::GameObject:
		{
			ModGameObject* obj = nullptr;
			while (b->IterateGameObjects(obj)) add(obj->mID);
			break;
		}
		case Target::SeedPacket:
			if (b->mSeedBank)
			{
				if (!SeedBankPages::Valid(b->mSeedBank) || (unsigned)b->mSeedBank->mNumPackets > MaxBlock / 12) return false;
				for (int i = 0; i < b->mSeedBank->mNumPackets; ++i) add(i);
			}
			break;
		case Target::PottedPlant:
			if (!p || (unsigned)p->mNumPottedPlants > MAX_POTTED_PLANTS) return false;
			for (int i = 0; i < p->mNumPottedPlants; ++i) add(i);
			break;
		case Target::ParticleSystem: return !ph || array(ph->mParticleSystems);
		case Target::ParticleEmitter: return !ph || array(ph->mEmitters);
		case Target::Particle: return !ph || array(ph->mParticles);
		case Target::Trail: return !e || !e->mTrailHolder || array(e->mTrailHolder->mTrails);
		case Target::Attachment: return !e || !e->mAttachmentHolder || array(e->mAttachmentHolder->mAttachments);
		case Target::AttachEffect:
			return !e || !e->mAttachmentHolder || array(e->mAttachmentHolder->mAttachments, MAX_EFFECTS_PER_ATTACHMENT);
		case Target::MagnetItem: return array(b->mPlants, MAX_MAGNET_ITEMS);
		case Target::Helm: case Target::Shield: return array(b->mZombies);
		case Target::ProjectileMotion: return array(b->mProjectiles);
		case Target::CoinMotion: return array(b->mCoins);
		case Target::ScaryPot: case Target::ZenTool: return array(b->mGridItems);
		default: add(0); break;
		}
		return true;
	}

	// Public registration accepts IObjectSave<T>* for the given target. Only the
	// private registry slot erases T, and the same table recovers it here.
	template<class Call>
	static void Dispatch(const ExtraClassKey& key, Context c, const Instance& obj, const Handler& h, Call call)
	{
		switch (key.mTarget)
		{
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) \
		case Target::Name: call(static_cast<IObjectSave<T>*>(h.save), static_cast<T*>(obj.ptr)); return;
		FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
#undef FUDIMO_INSTANCE_STATE
		case Target::GridSquare:
		{
			ModGridSquareState cell{ c.board, (int)obj.index.first, (int)obj.index.second };
			call(static_cast<IGridSquareSave*>(h.save), &cell);
			return;
		}
		case Target::PlantRow:
		{
			ModPlantRowState row{ c.board, (int)obj.index.first };
			call(static_cast<IPlantRowSave*>(h.save), &row);
			return;
		}
		default:
		{
			bool type = key.mTarget == Target::Type;
			auto name = type ? TypeNameForKey(key.mKind, obj.index.first) : key.mName;
			int id = type ? (int)obj.index.first : -1;
			if (type && key.mKind == ModType::Sound)
				id = *ModTypeManager::SoundKeys()[obj.index.first].liveId;
			ModTypeState descriptor{ key.mKind, id, name, c.board, c.player };
			call(static_cast<ITypeSave*>(h.save), &descriptor);
		}
		}
	}

#include "ExtendedStateSave.inl"

	using BindingId = std::tuple<Scope, Target, ModType, std::string, std::string>;
	static std::map<BindingId, std::unique_ptr<Binding>> gBindings;
	static BindingId Id(const ExtraClassKey& key, const char* mod)
	{
		return { key.mScope, key.mTarget, key.mKind, mod, key.mName ? key.mName : "" };
	}
	static Binding* Find(const ExtraClassKey& key, const char* mod)
	{
		if (!mod || gBindings.empty()) return nullptr;
		auto it = gBindings.find(Id(key, mod));
		return it == gBindings.end() ? nullptr : it->second.get();
	}
	bool Register(ModInformation* mod, const ExtraClassKey& key, size_t size, ModInterface* handler,
		int version, const char* saveName)
	{
		if (!mod || !ModTypeManager::LocalName(mod->mModId.c_str()) || mod->mModId == "pvz" ||
			!TargetName(key.mTarget) || (key.mScope != Scope::Board && key.mScope != Scope::Player)) return false;
		if (handler)
		{
			if (version < 1 || size || handler->GetVTableVersion() != 1 ||
				(saveName && !ModTypeManager::LocalName(saveName)) ||
				key.mTarget == Target::Board || key.mTarget == Target::Player) return false;
		}
		else if (!size || size > MaxExtra) return false;

		std::string tag = std::string("Fudimo.State.") + TargetName(key.mTarget);
		if (key.mTarget == Target::Type)
		{
			auto kind = KindName(key.mKind);
			if (!kind || key.mName) return false;
			tag += std::string(".") + kind;
		}
		else if (Named(key.mTarget))
		{
			if (!ModTypeManager::LocalName(key.mName)) return false;
			tag += std::string(".") + key.mName;
		}
		else
		{
			bool player = key.mTarget == Target::Player || key.mTarget == Target::PottedPlant;
			if (key.mName || key.mKind != ModType::Count || player != (key.mScope == Scope::Player)) return false;
		}
		auto id = Id(key, mod->mModId.c_str());
		auto it = gBindings.find(id);
		if (it == gBindings.end())
		{
			auto binding = std::make_unique<Binding>(mod, key);
			bool ok = key.mScope == Scope::Player ?
				PlayerSave::Register(mod, tag.c_str(), 1, binding.get(), Binding::Stage) :
				BoardSave::Register(mod, tag.c_str(), 1, binding.get(), Binding::Stage);
			if (!ok) return false;
			it = gBindings.emplace(std::move(id), std::move(binding)).first;
		}
		auto& binding = *it->second;
		if (handler)
		{
			if (binding.handlers.size() >= MaxSaves) return false;
			auto name = saveName ? std::string(saveName) : "@" + std::to_string(binding.handlers.size());
			for (auto& h : binding.handlers)
				if (h.name == name || h.save == handler) return false;
			binding.handlers.push_back({ name, version, handler });
		}
		else
		{
			if (size > MaxExtra - binding.size) return false;
			binding.size += size;
		}
		return true;
	}
	void* Pointer(const ExtraClassKey& key, const void* object, unsigned index, unsigned second, const char* modId)
	{
		auto binding = Find(key, modId);
		if (!binding || !binding->size) return nullptr;
		if (key.mTarget == Target::Type && key.mKind == ModType::Sound)
		{
			if (index > INT_MAX) return nullptr;
			int stable = TypeKey(key.mKind, ModTypeManager::GetName(key.mKind, (int)index));
			if (stable < 0) return nullptr;
			index = (unsigned)stable;
		}
		Context c = key.mScope == Scope::Board ? Context{ gBoard, nullptr } : Context{ nullptr, CurrentPlayer() };
		Instance obj;
		if (!Resolve(binding->key, c, object, { index, second }, obj)) return nullptr;
		return binding->Data(c).Get(obj, binding->size);
	}
	size_t Size(const ExtraClassKey& key, const char* modId)
	{
		auto binding = Find(key, modId);
		return binding ? binding->size : 0;
	}

	static Board* gPreviewBoard;
	void SwapAlmanacStorage()
	{
		std::swap(gBoard, gPreviewBoard);
		for (auto& [id, b] : gBindings)
		{
			std::swap(b->board, b->previewBoard);
			b->players.swap(b->previewPlayers);
		}
	}

	// Called after the last swap, with the real board active.
	void ClearAlmanacStorage()
	{
		gPreviewBoard = nullptr;
		for (auto& [id, b] : gBindings)
		{
			b->previewBoard = {};
			b->previewPlayers.clear();
		}
	}

	void Begin(Board* board)
	{
		for (auto& [id, b] : gBindings)
			if (b->key.mScope == Scope::Board) b->board = {};
		gBoard = board;
	}
	void Restore(Board* board, Phase phase)
	{
		if (!board || board != gBoard) return;
		auto match = [&](const Binding& b) {
			return b.key.mScope == Scope::Board && !b.board.pending.data.empty() &&
				(phase == Phase::All || GetPhase(b.key.mTarget) == phase);
		};
		Context c{ board, nullptr };
		for (auto& [id, b] : gBindings)
			if (match(*b)) b->Apply(c, b->board);
		for (auto& [id, b] : gBindings)
			if (match(*b)) b->Notify(c, b->board, gModManager->getIExtraClass());
	}
	void ReleaseObject(Board* board, unsigned objectId)
	{
		if (!board || board != gBoard) return;
		for (auto& [id, b] : gBindings)
			if (b->key.mTarget == Target::GameObject) b->board.slots.erase({ objectId, 0 });
	}

	// Removal compacts arrays of nested objects. Move the associated bytes using
	// the same permutation, then clear the vacant tail.
	void Shift(ExtraClassTarget target, const void* first, unsigned remaining)
	{
		if (!first || remaining > MAX_POTTED_PLANTS || gBindings.empty()) return;
		Context c{ gBoard, target == Target::PottedPlant ? CurrentPlayer() : nullptr };
		for (auto& [id, b] : gBindings)
		{
			if (b->key.mTarget != target) continue;
			Instance obj;
			if (!Resolve(b->key, c, first, {}, obj, true)) continue;
			auto& data = b->Data(c);
			// Missing entries are compacted while restoring FLD1, before these
			// records have been applied to their final host objects.
			std::erase_if(data.pending.records, [&](Pending& v) {
				if (v.generation != obj.generation) return false;
				if (v.index == obj.index) return true;
				if (v.index.first > obj.index.first && v.index.first - obj.index.first <= remaining)
					--v.index.first;
				return false;
			});
			auto& slots = data.slots;
			Index dst = obj.index;
			slots.erase(dst);
			for (unsigned n = 0; n < remaining; ++n)
			{
				Index next{ dst.first + 1, 0 };
				auto node = slots.extract(next);
				if (node && node.mapped().generation == obj.generation)
				{
					node.key() = dst;
					slots.insert(std::move(node));
				}
				dst = next;
			}
		}
	}
	void ClearSlot(ExtraClassTarget target, const void* object) { Shift(target, object, 0); }

	bool InitHooks()
	{
		auto enabled = [](Target target) {
			for (const auto& [id, binding] : gBindings)
				if (binding->key.mTarget == target) return true;
			return false;
		};
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		if (enabled(Target::AttachEffect))
		{
			// All removal branches in Attachment::Update converge here before memmove.
			hooks.Add(0x4045A2, [](R& r) {
				auto a = (Attachment*)r.ebx;
				if (a && (unsigned)a->mNumEffects <= MAX_EFFECTS_PER_ATTACHMENT && (unsigned)r.edi < (unsigned)a->mNumEffects)
					Shift(Target::AttachEffect, &a->mEffectArray[r.edi], a->mNumEffects - r.edi - 1);
			});
		}
		if (enabled(Target::PottedPlant))
		{
			// ZenGarden::SellPlant. The last plant also comes through here.
			hooks.Add(0x51DDC4, [](R& r) {
				auto p = (PlayerInfo*)r.ecx;
				auto plant = (Plant*)r.edi;
				if (!p || !plant || (unsigned)p->mNumPottedPlants > MAX_POTTED_PLANTS) return;
				int i = plant->mPottedPlantIndex;
				if ((unsigned)i >= (unsigned)p->mNumPottedPlants) return;
				PlayerScope active(p);
				Shift(Target::PottedPlant, &p->mPottedPlant[i], p->mNumPottedPlants - i - 1);
			});
		}
		if (enabled(Target::MagnetItem))
		{
			hooks.Add(0x4615F3, [](R& r) {
				if (r.edx && (unsigned)r.eax < MAX_MAGNET_ITEMS)
					ClearSlot(Target::MagnetItem, &((Plant*)r.edx)->mMagnetItems[r.eax]);
			});
			hooks.Add(0x4615FB, [](R& r) {
				if (!r.edx) return;
				auto slot = ((Plant*)r.edx)->mMagnetItems;
				if (slot->mItemType == MAGNET_ITEM_NONE) ClearSlot(Target::MagnetItem, slot);
			});
		}
		return hooks.Finish();
	}
}
