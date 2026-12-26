#include "../PVZ/PVZ.h"
#include "NewEmitterManager.h"
#include "HookInstaller.h"
#include <cmath>

namespace NewEmitterManager
{
	using R = HookAsm::Register;
	static_assert(offsetof(TodParticle, mParticleFieldInterp) == 0x7C && sizeof(TodParticle) == 0x9C);
	static_assert(offsetof(TodParticleEmitter, mSystemFieldInterp) == 0x8C && sizeof(TodParticleEmitter) == 0xAC);
	static constexpr int FIRST_EMITTER = EMITTER_CIRCLE_EVEN_SPACING + 1;
	static NewTypeTable<INewEmitter, ModType::Emitter, FIRST_EMITTER> gEmitters;
	static NewTypeTable<INewParticleField, ModType::ParticleField, PARTICLE_FIELD_COUNT> gFields;
	static NewTypeTable<INewCurve, ModType::Curve, CURVE_EASE_SIN_WAVE + 1> gCurves;
	static std::vector<EmitterType> gBases;

	EmitterType Register(INewEmitter* emitter, ModInformation* mod)
	{
		if (!mod || !emitter || emitter->GetVTableVersion() != 1) return (EmitterType)-1;
		ModResourceFiles::Scope scope(*mod);
		auto base = emitter->GetBaseType();
		if ((unsigned)base >= FIRST_EMITTER) return (EmitterType)-1;
		int type = gEmitters.Register(mod, emitter);
		if (type >= 0) gBases.push_back(base);
		return (EmitterType)type;
	}

	ParticleFieldType Register(INewParticleField* field, ModInformation* mod)
	{
		return (ParticleFieldType)gFields.Register(mod, field);
	}

	TodCurves Register(INewCurve* curve, ModInformation* mod)
	{
		return (TodCurves)gCurves.Register(mod, curve);
	}

	static EmitterType Base(int type)
	{
		return gEmitters.Find(type) ? gBases[type - FIRST_EMITTER] : (EmitterType)type;
	}

	static auto Find(TodParticleEmitter* emitter)
	{
		return emitter && emitter->mEmitterDef && !emitter->mDead ? gEmitters.Find(emitter->mEmitterDef->mEmitterType) : nullptr;
	}

	void OnLoaded(TodParticleEmitter* emitter)
	{
		if (auto entry = Find(emitter))
		{
			ModResourceFiles::Scope scope(*entry->mMod);
			entry->mObject->OnLoaded(emitter);
		}
	}

	static bool UpdateField(TodParticleEmitter* emitter, TodParticle* particle, ParticleField* field, int index, float time)
	{
		if (!emitter || !field || (unsigned)index >= MAX_PARTICLE_FIELDS) return true;
		auto entry = gFields.Find(field->mFieldType);
		if (!entry) return false;
		const float* interp = particle ? particle->mParticleFieldInterp[index] : emitter->mSystemFieldInterp[index];
		float x = FloatTrackEvaluate(field->mX, time, interp[0]);
		float y = FloatTrackEvaluate(field->mY, time, interp[1]);
		ModResourceFiles::Scope scope(*entry->mMod);
		if (particle) entry->mObject->UpdateParticle(emitter, particle, index, time, x, y);
		else entry->mObject->UpdateSystem(emitter, index, time, x, y);
		return true;
	}

	// 仅将曲线比例交还原版的线性分支。浮点返回值及起止值计算仍由 TodCurveEvaluate 处理。
	static void __stdcall EvaluateCurve(R& r)
	{
		if (auto entry = gCurves.Find(r.eax))
		{
			auto& time = *(float*)(r.esp + 4);
			ModResourceFiles::Scope scope(*entry->mMod);
			float t = entry->mObject->Evaluate(time);
			if (std::isfinite(t)) time = t;
			r.eax = CURVE_LINEAR;
		}
	}

	bool Init()
	{
		DataArrayHooks::Installer hooks;
		if (!gEmitters.Empty())
		{
			hooks.Add(0x5160AD, [](R& r) {
				auto emitter = (TodParticleEmitter*)r.esi;
				if (auto entry = Find(emitter))
				{
					ModResourceFiles::Scope scope(*entry->mMod);
					entry->mObject->Initialize(emitter);
				}
			});
			hooks.Add(0x517550, [](R& r) {
				auto emitter = (TodParticleEmitter*)r.eax;
				if (auto entry = Find(emitter))
				{
					ModResourceFiles::Scope scope(*entry->mMod);
					entry->mObject->Update(emitter);
				}
			});
			// SpawnParticle 分别按类型计算发射角度和位置。只替换本次分支的读数，保持定义不变。
			hooks.Add(0x5162D5, [](R& r) { r.eax = Base(r.eax); }, OriginalCodeLocation_Front);
			hooks.Add(0x5163F2, [](R& r) {
				r.eax = Base(r.eax);
				r.eflags = (r.eflags & ~0x40) | (r.eax ? 0 : 0x40);
			}, OriginalCodeLocation_Front);
			hooks.Add(0x5167CE, [](R& r) {
				auto emitter = (TodParticleEmitter*)r.edi;
				if (auto entry = Find(emitter))
				{
					ModResourceFiles::Scope scope(*entry->mMod);
					entry->mObject->ParticleSpawned(emitter, (TodParticle*)r.esi, *(int*)(r.ebp + 8), *(int*)(r.ebp + 12));
				}
			});
		}
		if (!gFields.Empty())
		{
			hooks.Add(0x516820, [](R& r) {
				if (!r.esi || UpdateField(*(TodParticleEmitter**)(r.esp + 4), (TodParticle*)r.esi, (ParticleField*)r.ecx, r.eax, *(float*)(r.esp + 8)))
					r.eip = Asm_Ret(8);
			});
			hooks.Add(0x516D70, [](R& r) {
				if (UpdateField((TodParticleEmitter*)r.edi, nullptr, (ParticleField*)r.esi, r.eax, *(float*)(r.esp + 4)))
					r.eip = Asm_Ret(4);
			});
		}
		if (!gCurves.Empty()) hooks.Add(0x5119B0, EvaluateCurve);
		return hooks.Finish();
	}
}
