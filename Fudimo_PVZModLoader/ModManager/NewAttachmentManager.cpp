#include "../PVZ/PVZ.h"
#include "NewAttachmentManager.h"
#include "HookInstaller.h"

namespace NewAttachmentManager
{
	static NewTypeTable<INewAttachEffect, ModType::AttachEffect, EFFECT_OTHER + 1> gTypes;

	EffectType Register(INewAttachEffect* effect, ModInformation* mod)
	{
		return (EffectType)gTypes.Register(mod, effect);
	}

	template<class F>
	static void Dispatch(AttachEffect* effect, F callback)
	{
		if (auto e = gTypes.Find(effect->mEffectType))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			callback(e->mObject);
		}
	}

	void AfterLoad(EffectSystem* effects)
	{
		if (!effects || !effects->mAttachmentHolder || gTypes.Empty()) return;
		auto& array = effects->mAttachmentHolder->mAttachments;
		std::vector<std::pair<unsigned, int>> restored;
		Attachment* attachment = nullptr;
		while (array.IterateNext(attachment))
			if (!attachment->mDead)
				restored.emplace_back(array.DataArrayGetID(attachment), attachment->mNumEffects);
		for (auto [id, count] : restored)
		{
			attachment = array.DataArrayTryToGet(id);
			if (!attachment || attachment->mDead) continue;
			for (int i = 0; i < count && i < attachment->mNumEffects && i < MAX_EFFECTS_PER_ATTACHMENT; ++i)
			{
				auto effect = &attachment->mEffectArray[i];
				Dispatch(effect, [&](INewAttachEffect* object) { object->OnLoaded(effect); });
			}
		}
	}

	static void Remove(AttachEffect* effect, bool detached)
	{
		Dispatch(effect, [&](INewAttachEffect* object) { object->Removed(effect, detached); });
	}

	bool Init()
	{
		using R = HookAsm::Register;
		if (gTypes.Empty()) return true;
		DataArrayHooks::Installer hooks;
		// CreateEffectAttachment 收到 AttachmentID 的引用，原版只在调试构建检查 16 个槽的上限。
		hooks.Add(0x405540, [](R& r) {
			int type = *(int*)(r.esp + 4);
			if (type < 0 || type >= gTypes.Size() || IsFullOfAttachments(*(AttachmentID*)r.edi))
			{
				r.eax = 0;
				r.eip = Asm_Ret(0);
			}
		});
		hooks.Add(0x4055B9, [](R& r) {
			auto effect = (AttachEffect*)r.eax;
			Dispatch(effect, [&](INewAttachEffect* object) {
				effect->mDontPropogateColor = false;
				object->Initialize(effect);
			});
		}, OriginalCodeLocation_Front);
		// 在每个槽的 switch 上分发。删除继续走 1051 的 memmove，保留混合挂件顺序。
		hooks.Add(0x4044AA, [](R& r) {
			auto effect = (AttachEffect*)r.esi;
			Dispatch(effect, [&](INewAttachEffect* object) {
				bool keep = object->Update(effect);
				if (!keep) object->Removed(effect, false);
				r.eip = keep ? 0x4045D2 : 0x4045A2;
			});
		});
		hooks.Add(0x404643, [](R& r) {
			auto effect = (AttachEffect*)r.ebx;
			Dispatch(effect, [&](INewAttachEffect* object) {
				object->SetPosition(effect, *(Sexy::SexyVector2*)(r.esp + 0x18));
			});
		});
		hooks.Add(0x404BC6, [](R& r) {
			auto effect = (AttachEffect*)r.ebx;
			Dispatch(effect, [&](INewAttachEffect* object) {
				object->SetMatrix(effect, *(Sexy::SexyTransform2D*)(r.esp + 0x20));
			});
		});
		hooks.Add(0x4047B0, [](R& r) {
			auto effect = (AttachEffect*)r.esi;
			Dispatch(effect, [&](INewAttachEffect* object) { object->OverrideColor(effect, *(Sexy::Color*)r.ebp); });
		});
		hooks.Add(0x4048CA, [](R& r) {
			auto effect = (AttachEffect*)r.ebx;
			auto args = (int*)(r.esp + 0x20);
			Dispatch(effect, [&](INewAttachEffect* object) {
				object->PropogateColor(effect, *(Sexy::Color*)args[0], (bool)(BYTE)args[1],
					*(Sexy::Color*)args[2], (bool)(BYTE)args[3], *(Sexy::Color*)args[4]);
			});
		});
		// 在原版把缩放比例压入浮点栈之前调用 Mod。
		hooks.Add(0x404A40, [](R& r) {
			auto attachment = (Attachment*)r.ecx;
			for (int i = 0; i < attachment->mNumEffects && i < MAX_EFFECTS_PER_ATTACHMENT; ++i)
			{
				auto effect = &attachment->mEffectArray[i];
				Dispatch(effect, [&](INewAttachEffect* object) { object->OverrideScale(effect, *(float*)(r.esp + 4)); });
			}
		});
		hooks.Add(0x404D6C, [](R& r) {
			auto effect = (AttachEffect*)r.esi;
			Dispatch(effect, [&](INewAttachEffect* object) {
				auto g = (Sexy::Graphics*)r.ebx;
				g->PushState();
				object->Draw(effect, g, *(bool*)(r.esp + 0x2C));
				g->PopState();
			});
		});
		hooks.Add(0x404EC4, [](R& r) { Remove((AttachEffect*)r.esi, true); });
		hooks.Add(0x405004, [](R& r) { Remove((AttachEffect*)r.esi, false); });
		return hooks.Finish();
	}
}
