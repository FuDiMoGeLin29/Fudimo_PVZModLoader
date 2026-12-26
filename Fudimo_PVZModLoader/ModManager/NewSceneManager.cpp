#include "../PVZ/PVZ.h"
#include "NewSceneManager.h"
#include "ExtraClassSyncFuncs.h"
#include "TypeSave.h"
#include "HookInstaller.h"

namespace NewSceneManager
{
	constexpr int FIRST_POOL = POOL_EFFECT_NONE + 1;
	constexpr int FIRST_CUTSCENE = CUTSCENE_DEFAULT + 1;
	static NewTypeTable<INewPoolEffect, ModType::PoolEffect, FIRST_POOL> gPools;
	static NewTypeTable<INewCutScene, ModType::CutScene, FIRST_CUTSCENE> gScenes;
	struct State
	{
		Board* mBoard = nullptr;
		PoolEffectType mPool = POOL_EFFECT_DEFAULT;
		CutSceneType mCutScene = CUTSCENE_DEFAULT;
		GameScenes mPlaying = SCENE_LOADING;
	};
	static State gCurrent, gPending;

	PoolEffectType Register(INewPoolEffect* effect, ModInformation* mod)
	{
		return (PoolEffectType)gPools.Register(mod, effect);
	}

	CutSceneType Register(INewCutScene* scene, ModInformation* mod)
	{
		return (CutSceneType)gScenes.Register(mod, scene);
	}

	bool Enabled() { return !gPools.Empty() || !gScenes.Empty(); }

	static void EndScene(State& state)
	{
		if (state.mPlaying == SCENE_LOADING) return;
		auto scene = state.mPlaying;
		state.mPlaying = SCENE_LOADING;
		if (auto e = gScenes.Find(state.mCutScene))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->End(state.mBoard->mCutScene, scene);
		}
	}

	static void DisposePool(const State& state)
	{
		if (auto e = gPools.Find(state.mPool))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Dispose(state.mBoard, state.mBoard->mApp->mPoolEffect);
		}
	}

	void Begin(Board* board)
	{
		auto previous = gCurrent;
		gCurrent = { board };
		gPending = {};
		EndScene(previous);
		DisposePool(previous);
	}

	static bool SetPool(Board* b, PoolEffectType type, bool loading)
	{
		if (b != gCurrent.mBoard || !b || !b->mApp) return false;
		auto e = gPools.Find(type);
		if (!e && (unsigned)type >= FIRST_POOL) return false;
		if (type == gCurrent.mPool) return true;
		auto previous = gCurrent;
		gCurrent.mPool = type;
		DisposePool(previous);
		if (b != gCurrent.mBoard || type != gCurrent.mPool) return false;

		// 在已有水池的场地中途切换时，清掉 1051 已经生成的常驻闪光。
		if (type != POOL_EFFECT_DEFAULT && b->mPoolSparklyParticleID != PARTICLESYSTEMID_NULL)
		{
			b->mApp->RemoveParticle(b->mPoolSparklyParticleID);
			b->mPoolSparklyParticleID = PARTICLESYSTEMID_NULL;
		}
		if (e)
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Initialize(b, b->mApp->mPoolEffect, loading);
		}
		return true;
	}

	bool UpdatePool(Board* b)
	{
		if (b != gCurrent.mBoard || gCurrent.mPool == POOL_EFFECT_DEFAULT) return false;
		auto e = gPools.Find(gCurrent.mPool);
		if (e && !b->mIceTrapCounter && b->mApp->mGameScene != SCENE_ZOMBIES_WON &&
			b->mCutScene && !b->mCutScene->IsSurvivalRepick() && b->mApp->mPoolEffect)
		{
			auto pool = b->mApp->mPoolEffect;
			++pool->mPoolCounter;
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Update(b, pool);
		}
		return true;
	}

	bool DrawPool(Board* b, Sexy::Graphics* g)
	{
		if (b != gCurrent.mBoard || gCurrent.mPool == POOL_EFFECT_DEFAULT) return false;
		if (auto e = gPools.Find(gCurrent.mPool))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Draw(b, b->mApp->mPoolEffect, g);
		}
		return true;
	}

	// 只有真正开场、僵尸进家时才启动。布置场地时的预更新不能重复触发 Start。
	static bool Update(CutScene* cut)
	{
		auto b = gCurrent.mBoard;
		if (!b || cut != b->mCutScene || cut->mPreUpdatingBoard) return false;
		auto e = gScenes.Find(gCurrent.mCutScene);
		if (!e) return false;
		auto scene = b->mApp->mGameScene;
		if (scene != gCurrent.mPlaying)
		{
			EndScene(gCurrent);
			// End 可以离开关卡或切换过场，此时不能回到原版继续更新旧对象。
			if (gCurrent.mBoard != b || cut != b->mCutScene || b->mApp->mGameScene != scene ||
				e != gScenes.Find(gCurrent.mCutScene)) return true;
		}
		if (scene != SCENE_LEVEL_INTRO && scene != SCENE_ZOMBIES_WON) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		if (gCurrent.mPlaying != scene)
		{
			gCurrent.mPlaying = scene;
			e->mObject->Start(cut, scene);
		}
		if (gCurrent.mBoard != b || gCurrent.mPlaying != scene || cut != b->mCutScene || b->mApp->mGameScene != scene) return true;
		return e->mObject->Update(cut, scene) || gCurrent.mBoard != b || gCurrent.mPlaying != scene ||
			cut != b->mCutScene || b->mApp->mGameScene != scene;
	}

	template<typename Func>
	static bool Dispatch(CutScene* cut, Func callback)
	{
		auto b = gCurrent.mBoard;
		auto scene = gCurrent.mPlaying;
		if (!b || cut != b->mCutScene || scene == SCENE_LOADING || b->mApp->mGameScene != scene) return false;
		auto e = gScenes.Find(gCurrent.mCutScene);
		if (!e) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		return callback(e->mObject, scene) || gCurrent.mBoard != b || gCurrent.mPlaying != scene ||
			cut != b->mCutScene || b->mApp->mGameScene != scene;
	}

	void DrawCutScene(Board* b, Sexy::Graphics* g)
	{
		if (!b || b != gCurrent.mBoard || !g) return;
		Dispatch(b->mCutScene, [=](INewCutScene* object, GameScenes scene) {
			g->PushState();
			object->Draw(b->mCutScene, scene, g);
			g->PopState();
			return false;
		});
	}

	bool Init()
	{
		if (gScenes.Empty()) return true;
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		hooks.Add(0x43C200, [](R& r) {
			if (Update((CutScene*)r.eax)) r.eip = Asm_Ret(0);
		});
		hooks.Add(0x43CE00, [](R& r) {
			auto cut = *(CutScene**)(r.esp + 4);
			if (Dispatch(cut, [=](INewCutScene* object, GameScenes scene) {
				return object->MouseDown(cut, scene);
			})) r.eip = Asm_Ret(4);
		});
		hooks.Add(0x43D280, [](R& r) {
			auto cut = *(CutScene**)(r.esp + 4);
			auto key = *(Sexy::KeyCode*)(r.esp + 8);
			if (Dispatch(cut, [=](INewCutScene* object, GameScenes scene) {
				return object->KeyDown(cut, scene, key);
			})) r.eip = Asm_Ret(8);
		});
		return hooks.Finish();
	}

	bool Sync(SaveGameContext* save, Board* b)
	{
		if (save->mReading) gPending = {};
		int pool = b->GetPoolEffectType();
		int scene = b->GetCutSceneType();
		if (!SyncOptionalHeader(save, 0x31454353, pool || scene)) return !save->mFailed; // SCE1
		if (!TypeSave::Sync(save, ModType::PoolEffect, FIRST_POOL, pool) ||
			!TypeSave::Sync(save, ModType::CutScene, FIRST_CUTSCENE, scene)) return false;
		if (save->mReading)
		{
			gPending.mBoard = b;
			if (pool >= 0) gPending.mPool = (PoolEffectType)pool;
			if (scene >= 0) gPending.mCutScene = (CutSceneType)scene;
		}
		return !save->mFailed;
	}

	void Restore(Board* b)
	{
		auto pending = gPending;
		Begin(b);
		if (pending.mBoard != b) return;
		b->SetCutSceneType(pending.mCutScene);
		SetPool(b, pending.mPool, true);
	}
}

PoolEffectType Board::GetPoolEffectType() const
{
	auto& state = NewSceneManager::gCurrent;
	return state.mBoard == this ? state.mPool : POOL_EFFECT_DEFAULT;
}

bool Board::SetPoolEffectType(PoolEffectType type)
{
	return NewSceneManager::SetPool(this, type, false);
}

CutSceneType Board::GetCutSceneType() const
{
	auto& state = NewSceneManager::gCurrent;
	return state.mBoard == this ? state.mCutScene : CUTSCENE_DEFAULT;
}

bool Board::SetCutSceneType(CutSceneType type)
{
	using namespace NewSceneManager;
	if (gCurrent.mBoard != this || (unsigned)type >= (unsigned)gScenes.Size()) return false;
	if (type != gCurrent.mCutScene)
	{
		EndScene(gCurrent);
		if (gCurrent.mBoard != this) return false;
		gCurrent.mCutScene = type;
	}
	return true;
}
