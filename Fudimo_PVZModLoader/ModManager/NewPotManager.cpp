#include "../PVZ/PVZ.h"
#include "NewPotManager.h"
#include "HookInstaller.h"

namespace NewPotManager
{
	static NewTypeTable<INewScaryPot, ModType::ScaryPot, SCARYPOT_SUN + 1, 2> gPots;

	ScaryPotType Register(INewScaryPot* pot, ModInformation* mod)
	{
		int type = gPots.Register(mod, pot);
		return type < 0 ? SCARYPOT_NONE : (ScaryPotType)type;
	}

	void OverrideShadow(GridItem* pot, IExtraClass* extra, float& x, float& y, float& scale, float& stretch)
	{
		const auto* entry = gPots.Find(pot->mScaryPotType);
		if (!entry || entry->mObject->GetVTableVersion() < 2) return;
		ModResourceFiles::Scope scope(*entry->mMod);
		entry->mObject->OverrideShadowOffsetAndScaleAndStretch(pot, extra, x, y, scale, stretch);
	}

	bool Init()
	{
		if (gPots.Empty()) return true;
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		hooks.Add(0x44DC2C, [](R& r) {
			auto pot = (GridItem*)r.ebp;
			if (auto e = gPots.Find(pot->mScaryPotType))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				auto g = (Sexy::Graphics*)(r.esp + 0x3C);
				g->PushState();
				e->mObject->DrawContent(pot, g, *(int*)(r.esp + 0x24), r.esi);
				g->PopState();
				r.eip = 0x44DEBF;
			}
		});
		hooks.Add(0x429B47, [](R& r) {
			auto pot = (GridItem*)r.esi;
			if (auto e = gPots.Find(pot->mScaryPotType))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				*(int*)(r.esp + 0x18) = r.ebx;
				e->mObject->Open(pot, r.edi, r.ebx);
				r.eip = 0x429BB4;
			}
		});
		return hooks.Finish();
	}
}
