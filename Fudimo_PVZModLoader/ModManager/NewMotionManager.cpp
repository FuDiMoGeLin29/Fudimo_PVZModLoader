#include "EventStages.h"
#include "../PVZ/PVZ.h"
#include "NewMotionManager.h"
#include "HookInstaller.h"

namespace NewMotionManager
{
	static NewTypeTable<INewProjectileMotion, ModType::ProjectileMotion, MOTION_HOMING + 1> gShots;
	static NewTypeTable<INewCoinMotion, ModType::CoinMotion, COIN_MOTION_FROM_BOSS + 1> gCoins;
	static std::vector<CoinMotion> gBases;

	ProjectileMotion Register(INewProjectileMotion* motion, ModInformation* mod)
	{
		return (ProjectileMotion)gShots.Register(mod, motion);
	}

	CoinMotion Register(INewCoinMotion* motion, ModInformation* mod)
	{
		if (!mod || !motion || motion->GetVTableVersion() != 1) return (CoinMotion)-1;
		ModResourceFiles::Scope scope(*mod);
		auto base = motion->GetBaseMotion();
		if (base < 0 || base > COIN_MOTION_FROM_BOSS) return (CoinMotion)-1;
		int type = gCoins.Register(mod, motion);
		if (type >= 0) gBases.push_back(base);
		return (CoinMotion)type;
	}

	static CoinMotion Base(CoinMotion type)
	{
		return gCoins.Find(type) ? gBases[type - COIN_MOTION_FROM_BOSS - 1] : type;
	}

	void Initialize(Coin* coin)
	{
		if (auto e = gCoins.Find(coin->mCoinMotion))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Initialize(coin);
		}
	}

	bool Init()
	{
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		if (!gShots.Empty())
		{
			// UpdateNormalMotion 保存好 ESI 和 EDI 后，替换原版水平移动分支。
			hooks.Add(0x46D8A0, [](R& r) {
				auto shot = (Projectile*)r.ebx;
				if (auto e = gShots.Find(shot->mMotionType))
				{
					ModResourceFiles::Scope scope(*e->mMod);
					r.eip = e->mObject->UpdateMotion(shot) && !shot->mDead ? 0x46DC1F : 0x46DC5A;
				}
			}, OriginalCodeLocation_Front);
		}
		// 只替换分支使用的编号。Coin 成员始终保留真实类型，其他事件也能读到它。
		hooks.Add(0x4306F3, [](R& r) {
			if (EventStages::CoinInitialization((Coin*)r.ebp, CoinEventStage::InitializeBeforeMotion))
			{
				r.eip = 0x43093C;
				return;
			}
			auto type = ((Coin*)r.ebp)->mCoinMotion;
			if (gCoins.Find(type))
			{
				r.eax = Base(type);
				r.eip = 0x4306FF;
			}
		}, OriginalCodeLocation_Front);
		if (gCoins.Empty()) return hooks.Finish();
		hooks.Add(0x430931, [](R& r) {
			r.eip = Base(((Coin*)r.ebp)->mCoinMotion) == COIN_MOTION_FROM_PRESENT ? 0x43093C : 0x430937;
		}, OriginalCodeLocation_Without);
		hooks.Add(0x430AC0, [](R& r) {
			auto coin = *(Coin**)(r.esp + 4);
			if (auto e = gCoins.Find(coin->mCoinMotion))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				if (e->mObject->UpdateFall(coin) || coin->mDead || coin->mIsBeingCollected) r.eip = Asm_Ret(4);
			}
		});
		hooks.Add(0x430AC8, [](R& r) {
			r.ecx = Base((CoinMotion)r.ecx);
			r.eflags = (r.eflags & ~0x40) | (r.ecx == COIN_MOTION_FROM_PRESENT ? 0x40 : 0);
		}, OriginalCodeLocation_Front);
		hooks.Add(0x430DEB, [](R& r) {
			r.eip = Base(((Coin*)r.ebp)->mCoinMotion) == COIN_MOTION_FROM_PLANT ? 0x430DF1 : 0x430E34;
		}, OriginalCodeLocation_Without);
		return hooks.Finish();
	}
}
