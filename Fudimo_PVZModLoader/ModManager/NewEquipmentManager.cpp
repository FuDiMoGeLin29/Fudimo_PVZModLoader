#include "EventStages.h"
#include "../PVZ/PVZ.h"
#include "NewEquipmentManager.h"
#include "HookInstaller.h"

namespace NewEquipmentManager
{
	static NewTypeTable<INewHelm, ModType::Helm, HELMTYPE_TALLNUT + 1> gHelms;
	static NewTypeTable<INewShield, ModType::Shield, SHIELDTYPE_LADDER + 1> gShields;
	static NewTypeTable<INewMagnetItem, ModType::MagnetItem, MAGNET_ITEM_PICK_AXE + 1> gItems;

	HelmType Register(INewHelm* helm, ModInformation* mod)
	{
		int type = gHelms.Register(mod, helm);
		return type < 0 ? HELMTYPE_NONE : (HelmType)type;
	}

	ShieldType Register(INewShield* shield, ModInformation* mod)
	{
		int type = gShields.Register(mod, shield);
		return type < 0 ? SHIELDTYPE_NONE : (ShieldType)type;
	}

	MagnetItemType Register(INewMagnetItem* item, ModInformation* mod)
	{
		int type = gItems.Register(mod, item);
		return type < 0 ? MAGNET_ITEM_NONE : (MagnetItemType)type;
	}

	template<class Entry, class Type>
	static bool Equip(const Entry* entry, Zombie* z, Type type, Type& slot, int& hp, int& maximum)
	{
		if (!entry || slot != 0) return false;
		ModResourceFiles::Scope scope(*entry->mMod);
		int health = entry->mObject->GetHealth(z);
		if (health <= 0 || slot != 0) return false;
		slot = type;
		hp = maximum = health;
		entry->mObject->Initialize(z);
		return true;
	}

	template<class Entry, class Type>
	static bool Drop(const Entry* entry, Zombie* z, Type& slot, int& hp, int& maximum, unsigned int flags, MagnetItem* item = nullptr)
	{
		if (!entry) return false;
		// 回调中允许再次装备。先清空槽，避免重复触发掉落。
		slot = (Type)0;
		hp = maximum = 0;
		ModResourceFiles::Scope scope(*entry->mMod);
		entry->mObject->Dropped(z, flags, item);
		return true;
	}

	template<class Entry>
	static void Damage(const Entry* entry, Zombie* z, int& damage, unsigned int flags)
	{
		if (!entry) return;
		ModResourceFiles::Scope scope(*entry->mMod);
		entry->mObject->TakeDamage(z, damage, flags);
		if (damage < 0) damage = 0;
	}

	template<class F>
	static void ForEach(Zombie* z, F callback)
	{
		if (auto e = gHelms.Find(z->mHelmType))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			callback(e->mObject);
		}
		if (auto e = gShields.Find(z->mShieldType))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			callback(e->mObject);
		}
	}

	void Update(Zombie* z)
	{
		ForEach(z, [z](INewZombieEquipment* e) { e->Update(z); });
	}

	void Update(Plant* plant)
	{
		if (!plant || gItems.Empty()) return;
		for (auto& item : plant->mMagnetItems)
			if (auto e = gItems.Find(item.mItemType))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				e->mObject->Update(plant, &item);
			}
	}

	template<class Entry>
	static MagnetItemType Magnetic(const Entry* e, Zombie* z)
	{
		if (!e) return MAGNET_ITEM_NONE;
		ModResourceFiles::Scope scope(*e->mMod);
		auto type = e->mObject->GetMagnetItem(z);
		return type > MAGNET_ITEM_NONE && type < gItems.Size() ? type : MAGNET_ITEM_NONE;
	}

	// 同时携带多件装备时按原版的先头盔后护盾顺序吸取。
	static MagnetItemType Target(Zombie* z, bool& helm)
	{
		if (z->mHelmType == HELMTYPE_PAIL || z->mHelmType == HELMTYPE_FOOTBALL) return MAGNET_ITEM_NONE;
		auto type = Magnetic(gHelms.Find(z->mHelmType), z);
		helm = type != MAGNET_ITEM_NONE;
		return helm ? type : Magnetic(gShields.Find(z->mShieldType), z);
	}

	static void __stdcall Attract(HookAsm::Register& r)
	{
		// 原版已经播放音效、设置充能时间。参数槽被音调用作临时变量，此时 EBP 仍是植物。
		auto plant = (Plant*)r.ebp;
		auto z = (Zombie*)r.ebx;
		bool helm;
		auto type = Target(z, helm);
		if (type == MAGNET_ITEM_NONE) return;
		auto item = plant->GetFreeMagnetItem();
		if (!item) { r.eip = 0x46183C; return; }
		*item = { z->mPosX + (helm ? 50.f : 25.f), z->mPosY + (helm ? 10.f : 60.f), 25.f, 20.f, type };
		if (helm)
			Drop(gHelms.Find(z->mHelmType), z, z->mHelmType, z->mHelmHealth, z->mHelmMaxHealth, 0, item);
		else
			Drop(gShields.Find(z->mShieldType), z, z->mShieldType, z->mShieldHealth, z->mShieldMaxHealth, 0, item);
		if (auto e = gItems.Find(item->mItemType))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Initialize(plant, item, z);
		}
		r.eip = 0x46183C;
	}

	bool Init()
	{
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		// 在检查护盾结余后、进入头盔分支前共用此处，避免两个 Hook 覆盖同一条指令。
		hooks.Add(0x531856, [](R& r) {
			auto z = (Zombie*)r.esi;
			if (EventStages::Dispatch(z, { .mStage = ZombieEventStage::DamageAfterShield,
				.mDamage = r.eax, .mDamageFlags = r.ebx }))
				r.eip = 0x531877;
			// 原版 531864 重新传入初始伤害，对新增头盔改用实际穿透量。
			else if (r.eax > 0 && gHelms.Find(z->mHelmType))
				r.ebp = r.eax;
		});
		if (!gHelms.Empty())
		{
			hooks.Add(0x530FE0, [](R& r) {
				auto z = *(Zombie**)(r.esp + 4);
				Damage(gHelms.Find(z->mHelmType), z, r.eax, r.ebx);
			});
			hooks.Add(0x530E30, [](R& r) {
				auto z = (Zombie*)r.eax;
				if (Drop(gHelms.Find(z->mHelmType), z, z->mHelmType, z->mHelmHealth, z->mHelmMaxHealth, *(unsigned*)(r.esp + 4)))
					r.eip = Asm_Ret(4);
			});
		}
		if (!gShields.Empty())
		{
			hooks.Add(0x530BC0, [](R& r) {
				auto z = (Zombie*)r.eax;
				Damage(gShields.Find(z->mShieldType), z, *(int*)(r.esp + 4), *(unsigned*)(r.esp + 8));
			});
			hooks.Add(0x530A00, [](R& r) {
				auto z = *(Zombie**)(r.esp + 4);
				if (Drop(gShields.Find(z->mShieldType), z, z->mShieldType, z->mShieldHealth, z->mShieldMaxHealth, *(unsigned*)(r.esp + 8)))
					r.eip = Asm_Ret(8);
			});
		}
		hooks.Add(0x52E386, [](R& r) {
			auto z = (Zombie*)r.ebx;
			auto g = (Sexy::Graphics*)r.ebp;
			if (EventStages::Dispatch(z, { ZombieEventStage::DrawAfterBody, g }))
			{
				r.eip = 0x52E498; // 仍须清除临时裁剪
				return;
			}
			ForEach(z, [&](INewZombieEquipment* e) {
				g->PushState();
				e->Draw(z, g, *(ZombieDrawPosition*)(r.esp + 0x10));
				g->PopState();
			});
		});
		if (!gHelms.Empty() || !gShields.Empty())
		{
			hooks.Add(0x4620BD, [](R& r) {
				bool helm;
				if (Target((Zombie*)r.ebx, helm) != MAGNET_ITEM_NONE) r.eip = 0x4620F4;
			});
			hooks.Add(0x461698, Attract);
		}
		if (!gItems.Empty())
		{
			// 1051 绘制循环中 x87 有三个活跃值。走原版空槽分支退栈，在循环结束后再调用 Mod。
			hooks.Add(0x4654B0, [](R& r) {
				if (*(int*)r.ebp > MAGNET_ITEM_PICK_AXE) r.eip = 0x465657;
			});
			hooks.Add(0x46566B, [](R& r) {
				auto plant = (Plant*)r.ebx;
				auto g = *(Sexy::Graphics**)(r.esp + 0x1C);
				for (auto& item : plant->mMagnetItems)
					if (auto e = gItems.Find(item.mItemType))
					{
						ModResourceFiles::Scope scope(*e->mMod);
						g->PushState();
						e->mObject->Draw(plant, &item, g);
						g->PopState();
					}
			});
		}
		return hooks.Finish();
	}
}

bool Zombie::EquipHelm(HelmType type)
{
	return NewEquipmentManager::Equip(NewEquipmentManager::gHelms.Find(type), this, type, mHelmType, mHelmHealth, mHelmMaxHealth);
}

bool Zombie::EquipShield(ShieldType type)
{
	return NewEquipmentManager::Equip(NewEquipmentManager::gShields.Find(type), this, type, mShieldType, mShieldHealth, mShieldMaxHealth);
}
