#include "../PVZ/PVZ.h"
#include "NewEffectManager.h"
#include "NewEmitterManager.h"
#include "HookInstaller.h"
#include "ModLoaderLogger.h"
#include "HasWarning.h"
#include "TypeSave.h"
#include <deque>

namespace NewEffectManager
{
	static_assert(NUM_PARTICLES == 106 && NUM_TRAILS == 1);
	static_assert(sizeof(TodEmitterDefinition) == 0x164 && sizeof(TrailDefinition) == 0x38);
	static_assert(sizeof(TodParticleDefinition) == 8 && offsetof(Trail, mDefinition) == 0xB4);

	static std::vector<ParticleParams> gParticleParams;
	static std::vector<TrailParams> gTrailParams;
	static std::deque<std::string> gFilenames;

	static bool ValidFile(const char* name)
	{
		return name && *name && strlen(name) < MAX_PATH;
	}

	ParticleEffect Register(INewParticle* particle, ModInformation* mod)
	{
		if (!mod || !particle || particle->GetVTableVersion() != 1) return PARTICLE_NONE;
		ModResourceFiles::Scope scope(*mod);
		auto params = particle->GetParticleParams();
		std::string path;
		if (params.mParticleFileName)
		{
			path = ModResourceFiles::ResourcePath(*mod, params.mParticleFileName);
			if (!ValidFile(path.c_str())) return PARTICLE_NONE;
		}
		else if ((unsigned)params.mParticleEffect >= NUM_PARTICLES) return PARTICLE_NONE;
		if (gParticles.Size() >= INT_MAX / sizeof(TodParticleDefinition)) return PARTICLE_NONE;
		int type = gParticles.Register(mod, particle);
		if (type < 0) return PARTICLE_NONE;
		if (gParticleParams.empty()) gParticleParams.resize(NUM_PARTICLES);
		if (!path.empty()) params.mParticleFileName = gFilenames.emplace_back(std::move(path)).c_str();
		gParticleParams.push_back(params);
		return (ParticleEffect)type;
	}

	TrailType Register(INewTrail* trail, ModInformation* mod)
	{
		if (!mod || !trail || trail->GetVTableVersion() != 1) return TRAIL_NONE;
		ModResourceFiles::Scope scope(*mod);
		auto params = trail->GetTrailParams();
		std::string path;
		if (params.mTrailFileName)
		{
			path = ModResourceFiles::ResourcePath(*mod, params.mTrailFileName);
			if (!ValidFile(path.c_str())) return TRAIL_NONE;
		}
		else if ((unsigned)params.mTrailType >= NUM_TRAILS) return TRAIL_NONE;
		if (gTrails.Size() >= INT_MAX / sizeof(TrailDefinition)) return TRAIL_NONE;
		int type = gTrails.Register(mod, trail);
		if (type < 0) return TRAIL_NONE;
		if (gTrailParams.empty()) gTrailParams.resize(NUM_TRAILS);
		if (!path.empty()) params.mTrailFileName = gFilenames.emplace_back(std::move(path)).c_str();
		gTrailParams.push_back(params);
		return (TrailType)type;
	}

	// 注册期只记录文件或模板编号，等游戏加载资源时再读取原版参数表。
	// 只扩大原版分配和构造的数量。原版加载循环仍处理原有文件，避免多算进度。
	// 新增文件在同一线程、同一张表内独立加载，退出时由原版 FreeDefinitions 逐个释放。
	static void __stdcall LoadParticles(HookAsm::Register&)
	{
		std::copy_n((const ParticleParams*)0x6A0FF0, NUM_PARTICLES, gParticleParams.begin());
		for (int i = NUM_PARTICLES; i < gParticles.Size(); ++i)
		{
			auto& params = gParticleParams[i];
			if (!params.mParticleFileName)
				params.mParticleFileName = gParticleParams[params.mParticleEffect].mParticleFileName;
			params.mParticleEffect = (ParticleEffect)i;
		}
		gParticleParamArray = gParticleParams.data();
		gParticleParamArraySize = gParticles.Size();
		for (int i = NUM_PARTICLES; i < gParticleDefCount; ++i)
		{
			auto entry = gParticles.Find(i);
			ModResourceFiles::Scope scope(*entry->mMod);
			auto& def = gParticleDefArray[i];
			auto path = gParticleParams[i].mParticleFileName;
			if (TodParticleLoadADef(&def, path))
			{
				entry->mObject->InitializeDefinition(&def);
				if (def.mEmitterDefs && def.mEmitterDefCount > 0)
				{
					for (int j = 0; j < def.mEmitterDefCount; ++j)
					{
						auto& emitter = def.mEmitterDefs[j];
						emitter.mParticleFieldCount = std::clamp(emitter.mParticleFieldCount, 0, MAX_PARTICLE_FIELDS);
						emitter.mSystemFieldCount = std::clamp(emitter.mSystemFieldCount, 0, MAX_PARTICLE_FIELDS);
					}
					continue;
				}
			}
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot load particle definition %s", path);
		}
	}

	static void __stdcall LoadTrails(HookAsm::Register&)
	{
		std::copy_n((const TrailParams*)0x6A19F4, NUM_TRAILS, gTrailParams.begin());
		for (int i = NUM_TRAILS; i < gTrails.Size(); ++i)
		{
			auto& params = gTrailParams[i];
			if (!params.mTrailFileName)
				params.mTrailFileName = gTrailParams[params.mTrailType].mTrailFileName;
			params.mTrailType = (TrailType)i;
		}
		gTrailParamArray = gTrailParams.data();
		gTrailParamArraySize = gTrails.Size();
		for (int i = NUM_TRAILS; i < gTrailDefCount; ++i)
		{
			auto entry = gTrails.Find(i);
			ModResourceFiles::Scope scope(*entry->mMod);
			auto& def = gTrailDefArray[i];
			auto path = gTrailParams[i].mTrailFileName;
			if (TrailLoadADef(&def, path))
			{
				entry->mObject->InitializeDefinition(&def);
				def.mMaxPoints = std::clamp(def.mMaxPoints, 2, 20);
				if (def.mImage) continue;
			}
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot load trail definition %s", path);
		}
	}

	template<class T>
	static int SyncDefinition(SaveGameContext* save, T*& def, T* array, int count, int first, ModType kind)
	{
		int type = -1;
		if (!save->mReading && def)
		{
			auto offset = (uintptr_t)def - (uintptr_t)array;
			if (!array || offset % sizeof(T) || offset / sizeof(T) >= (unsigned)count) save->mFailed = true;
			else type = (int)(offset / sizeof(T));
		}
		if (!TypeSave::Sync(save, kind, first, type)) save->mFailed = true;
		if (save->mReading)
		{
			if (type >= count || !array) save->mFailed = true;
			def = !save->mFailed && type >= 0 ? &array[type] : nullptr;
		}
		return type;
	}

	static void __stdcall SyncParticle(HookAsm::Register& r)
	{
		auto save = (SaveGameContext*)r.ecx;
		auto& def = *(TodParticleDefinition**)r.eax;
		int type = SyncDefinition(save, def, gParticleDefArray, gParticleDefCount, NUM_PARTICLES, ModType::Particle);
		if (save->mReading && *(int*)r.esp == 0x48188C)
		{
			auto system = (TodParticleSystem*)r.edi;
			if (!def || !def->mEmitterDefs || def->mEmitterDefCount <= 0)
			{
				// 仍需按原版格式读完每个发射器和粒子链，随后由删除队列回收。
				if (!save->mFailed) HasWarning::ConfirmCleanup();
				def = gParticleDefArray;
				system->mDead = true;
				type = PARTICLE_NONE;
			}
			system->mEffectType = (ParticleEffect)type;
		}
		r.eip = Asm_Ret(0);
	}

	static void __stdcall SyncTrail(HookAsm::Register& r)
	{
		auto save = (SaveGameContext*)r.ecx;
		auto& def = *(TrailDefinition**)r.eax;
		SyncDefinition(save, def, gTrailDefArray, gTrailDefCount, NUM_TRAILS, ModType::Trail);
		if (save->mReading && *(int*)r.esp == 0x481CA7)
		{
			auto trail = (Trail*)r.esi;
			if (!def || !def->mImage || trail->mTrailDuration < 2 || (unsigned)trail->mNumTrailPoints > 20)
			{
				if (!save->mFailed) HasWarning::ConfirmCleanup();
				def = gTrailDefArray;
				trail->mDead = true;
			}
			else if (trail->mNumTrailPoints > def->mMaxPoints)
				trail->mNumTrailPoints = std::clamp(def->mMaxPoints, 0, 20);
		}
		r.eip = Asm_Ret(0);
	}

	template<class T>
	static std::vector<unsigned> Snapshot(DataArray<T>& array)
	{
		std::vector<unsigned> ids;
		if (!array.mBlock) return ids;
		T* object = nullptr;
		while (array.IterateNext(object))
			if (!object->mDead) ids.push_back(array.DataArrayGetID(object));
		return ids;
	}

	void AfterLoad(EffectSystem* effects)
	{
		if (!effects || !effects->mParticleHolder || !effects->mTrailHolder) return;
		// 回调可能再创建同类特效。只通知从存档恢复的 ID，不把刚生成的对象当作读档对象。
		auto& systems = effects->mParticleHolder->mParticleSystems;
		auto& trails = effects->mTrailHolder->mTrails;
		auto particleIDs = Snapshot(systems);
		auto& emitters = effects->mParticleHolder->mEmitters;
		auto emitterIDs = Snapshot(emitters);
		auto trailIDs = Snapshot(trails);
		for (auto id : particleIDs)
		{
			auto system = systems.DataArrayTryToGet(id);
			if (!system || system->mDead) continue;
			if (auto entry = gParticles.Find(system->mEffectType))
			{
				ModResourceFiles::Scope scope(*entry->mMod);
				entry->mObject->OnLoaded(system);
			}
		}
		for (auto id : emitterIDs)
		{
			auto emitter = emitters.DataArrayTryToGet(id);
			if (emitter && emitter->mParticleSystem && !emitter->mParticleSystem->mDead)
				NewEmitterManager::OnLoaded(emitter);
		}
		for (auto id : trailIDs)
		{
			auto trail = trails.DataArrayTryToGet(id);
			if (!trail || trail->mDead) continue;
			if (auto entry = gTrails.Find(trail->GetTrailType()))
			{
				ModResourceFiles::Scope scope(*entry->mMod);
				entry->mObject->OnLoaded(trail);
			}
		}
	}

	static void __stdcall UpdateTrail(HookAsm::Register& r)
	{
		auto trail = (Trail*)r.eax;
		if (!trail->mDead)
			if (auto entry = gTrails.Find(trail->GetTrailType()))
			{
				ModResourceFiles::Scope scope(*entry->mMod);
				entry->mObject->Update(trail);
			}
	}

	bool Init()
	{
		DataArrayHooks::Installer hooks;
		// 即使所有提供特效的 Mod 都卸载了，仍要识别旧存档中的命名定义。
		hooks.Add(0x481560, SyncParticle);
		hooks.Add(0x4815F0, SyncTrail);
		hooks.Add(0x4817EA, [](HookAsm::Register& r) {
			auto system = (TodParticleSystem*)r.esi;
			if ((unsigned)r.ecx >= (unsigned)system->mParticleDef->mEmitterDefCount)
			{
				if (!((SaveGameContext*)r.ebx)->mFailed) HasWarning::ConfirmCleanup();
				system->mDead = true;
				r.ecx = 0;
			}
		});
		if (!gParticles.Empty())
		{
			hooks.Add(0x515D19, [](HookAsm::Register& r) { r.eax = gParticles.Size(); }, OriginalCodeLocation_Without);
			hooks.Add(0x515D51, [](HookAsm::Register& r) { r.edx = gParticles.Size() - 1; }, OriginalCodeLocation_Without);
			hooks.Add(0x515D7B, [](HookAsm::Register&) { gParticleParamArraySize = NUM_PARTICLES; });
			hooks.Add(0x515E0D, LoadParticles);
			hooks.Add(0x515F55, [](HookAsm::Register& r) {
				auto system = (TodParticleSystem*)r.ebp;
				if (auto entry = gParticles.Find(system->mEffectType))
				{
					ModResourceFiles::Scope scope(*entry->mMod);
					entry->mObject->Initialize(system);
				}
			});
			hooks.Add(0x517370, [](HookAsm::Register& r) {
				auto system = *(TodParticleSystem**)(r.esp + 4);
				if (system->mDead || system->mDontUpdate) return;
				if (auto entry = gParticles.Find(system->mEffectType))
				{
					ModResourceFiles::Scope scope(*entry->mMod);
					entry->mObject->Update(system);
					if (system->mDead) r.eip = Asm_Ret(4);
				}
			});
			hooks.Add(0x518370, [](HookAsm::Register& r) {
				auto system = (TodParticleSystem*)r.edi;
				if (auto entry = gParticles.Find(system->mEffectType))
				{
					ModResourceFiles::Scope scope(*entry->mMod);
					if (system->mDead || entry->mObject->Draw(system, (Sexy::Graphics*)r.ebx)) r.eip = Asm_Ret(0);
				}
			});
		}
		if (!gTrails.Empty())
		{
			hooks.Add(0x51B990, [](HookAsm::Register& r) { r.edi = gTrails.Size(); }, OriginalCodeLocation_Without);
			hooks.Add(0x51BA11, [](HookAsm::Register&) { gTrailParamArraySize = NUM_TRAILS; });
			hooks.Add(0x51BA90, LoadTrails);
			// 独立拖尾在 EffectSystem::Update 内联，附件走 Trail::Update。
			hooks.Add(0x445971, UpdateTrail);
			hooks.Add(0x51BC00, UpdateTrail);
			hooks.Add(0x51BDD0, [](HookAsm::Register& r) {
				auto trail = *(Trail**)(r.esp + 4);
				if (auto entry = gTrails.Find(trail->GetTrailType()))
				{
					ModResourceFiles::Scope scope(*entry->mMod);
					if (trail->mDead || entry->mObject->Draw(trail, *(Sexy::Graphics**)(r.esp + 8))) r.eip = Asm_Ret(8);
				}
			});
		}
		return hooks.Finish();
	}
}
