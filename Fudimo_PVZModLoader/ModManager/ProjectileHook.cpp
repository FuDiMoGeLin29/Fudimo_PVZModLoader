#include "EventStages.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewProjectile.h"
#include "../ModInterface/IProjectileEvent.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "../ModInterface/IProjectileSave.h"
#include "ExtraClassSyncFuncs.h"
#include "ProjectileHook.h"
#include "ProjectileEffectPositions.inl"
#include "ModManager.h"
#include <tchar.h>
#include "../PtrAPI.h"
#include "HasWarning.h"
#pragma comment(lib, "User32.lib")

static bool MatchesProjectileEvent(IProjectileEvent* theEvent, Projectile* theProjectile)
{
	int aType = theEvent->getProjectileType();
	return aType == -1 || aType == theProjectile->mProjectileType;
}

//只分发版本 2 新增的回调，旧版 Mod 的虚表较短。
template<class Callback>
static void ForEachProjectileEvent(Projectile* theProjectile, Callback theCallback)
{
	auto* aNewProjectile = gModManager->getNewProjectile(theProjectile->mProjectileType - NUM_PROJECTILES);
	if (aNewProjectile && aNewProjectile->GetVTableVersion() >= 2)
	{
		theCallback(aNewProjectile);
	}
	for (IProjectileEvent* aEvent : gModManager->getIProjectileEvents())
	{
		if (aEvent->GetVTableVersion() >= 2 && MatchesProjectileEvent(aEvent, theProjectile))
		{
			theCallback(aEvent);
		}
	}
}

// 同一次绘制只产生一张本体。按注册顺序应用滤镜和色调，额外的光效分别保留。
// 每次调用独立收集，避免回调嵌套绘制另一颗子弹时覆盖上一颗的状态。
template<class Draw>
static bool DrawProjectileLayers(Projectile* theProjectile, Sexy::Image* theImage, int theDrawMode, Draw theDraw)
{
	auto aImage = theImage;
	auto aColor = Sexy::Color::White;
	std::vector<ColorOverrider> aEffects;
	auto Apply = [&](auto* theHandler) {
		ColorOverrider aOverride;
		aOverride.mColorOverride = aColor;
		theHandler->OverrideColor(theProjectile, gModManager->getIExtraClass(), aOverride);
		aColor = aOverride.mColorOverride;
		if (aOverride.mFilterEffect != FILTER_EFFECT_NONE)
			aImage = FilterEffectGetImage(aImage, aOverride.mFilterEffect);
		if (aOverride.mEnableExtraAdditiveDraw || aOverride.mEnableExtraOverlayDraw)
			aEffects.push_back(aOverride);
	};

	if (auto aNew = gModManager->getNewProjectile(theProjectile->mProjectileType - NUM_PROJECTILES))
		Apply(aNew);
	for (auto* aEvent : gModManager->getIProjectileEvents())
		if (MatchesProjectileEvent(aEvent, theProjectile))
			Apply(aEvent);

	// 没有改变绘制参数时，交回原版的绘制分支。
	if (aImage == theImage && aColor == Sexy::Color::White && aEffects.empty())
		return false;

	theDraw(aImage, aColor, theDrawMode);
	for (const auto& aEffect : aEffects)
	{
		if (aEffect.mEnableExtraAdditiveDraw)
			theDraw(aImage, aEffect.mExtraAdditiveColor, Sexy::Graphics::DRAWMODE_ADDITIVE);
		if (aEffect.mEnableExtraOverlayDraw)
			theDraw(FilterEffectGetImage(aImage, FILTER_EFFECT_WHITE),
				aEffect.mExtraOverlayColor, Sexy::Graphics::DRAWMODE_NORMAL);
	}
	return true;
}

void ProjectileHook::InitHooks()
{
	HookBegin((LPVOID)0x46C730, [](Register& reg) {
		auto aProjectile = *(Projectile**)(reg.esp + 4);
		if (aProjectile && aProjectile->mBoard != nullptr)
		{
			gModManager->getProjectileExtraClass().Clear(aProjectile->mBoard->mProjectiles, aProjectile);
		}
		auto aStack = (int*)reg.esp;
		if (EventStages::Dispatch((Projectile*)aStack[1], { .mStage = ProjectileEventStage::InitializeBegin,
			.mProjectileType = (ProjectileType)aStack[5], .mX = aStack[2], .mY = aStack[3], .mRenderOrder = aStack[4], .mRow = reg.eax }))
			reg.eip = Asm_Ret(20);
		});
	static auto CheckInitialize = [](Register& reg, ProjectileEventStage theStage) {
		auto aProjectile = (Projectile*)reg.ebp;
		if (EventStages::Dispatch(aProjectile, { .mStage = theStage,
			.mProjectileType = aProjectile->mProjectileType, .mX = (int)aProjectile->mPosX, .mY = (int)aProjectile->mPosY,
			.mRenderOrder = *(int*)(reg.esp + 0x20), .mRow = theStage == ProjectileEventStage::InitializeAfterPosition ? reg.esi : aProjectile->mRow }))
		{
			EventStages::gInitializationExit = aProjectile;
			// 原版尾声还要将 eax 写入 mY，保留接管者设置的位置。
			reg.eax = aProjectile->mY;
			reg.eip = 0x46CA88;
		}
	};
	HookBegin((LPVOID)0x46C78A, [](Register& reg) { CheckInitialize(reg, ProjectileEventStage::InitializeAfterPosition); });
	HookBegin((LPVOID)0x46CA6E, [](Register& reg) { CheckInitialize(reg, ProjectileEventStage::InitializeAfterType); });
	HookBegin((LPVOID)0x46E50C, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.esi, { ProjectileEventStage::UpdateAfterMotion }))
			reg.eip = 0x46E532;
		});
	HookBegin((LPVOID)0x46E540, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)((int*)reg.esp)[1], { ProjectileEventStage::DrawBegin, ((Sexy::Graphics**)reg.esp)[2] }))
			reg.eip = Asm_Ret(8);
		});
	HookBegin((LPVOID)0x46E8C0, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.esi, { ProjectileEventStage::DrawShadowBegin, ((Sexy::Graphics**)reg.esp)[1] }))
			reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x46DC70, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.esi, { ProjectileEventStage::MotionBegin }))
			reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x46CF59, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.ebp, { .mStage = ProjectileEventStage::CollisionBeforeImpact, .mTargetZombie = (Zombie*)reg.ebx }))
			reg.eip = 0x46D04E;
		});
	HookBegin((LPVOID)0x46D077, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.ebp, { .mStage = ProjectileEventStage::CollisionBeforeImpact, .mTargetZombie = (Zombie*)reg.edx }))
			reg.eip = 0x46D04E;
		});
	HookBegin((LPVOID)0x46D42F, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.edi, { .mStage = ProjectileEventStage::SplashAfterCalculation, .mTargetZombie = *(Zombie**)(reg.esp + 0x1C), .mDamage = reg.ebx }))
			reg.eip = 0x46D47D;
		});
	HookBegin((LPVOID)0x46D459, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.edi, { .mStage = ProjectileEventStage::SplashBeforeHit, .mTargetZombie = (Zombie*)reg.esi,
			.mDamage = *(int*)(reg.esp + 0x1C) == reg.esi ? reg.ebp : reg.ebx }))
			reg.eip = 0x46D47D;
		});
	HookBegin((LPVOID)0x46ED23, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.edi, { .mStage = ProjectileEventStage::ToFireballAfterSound, .mGridX = ((Projectile*)reg.edi)->mHitTorchwoodGridX }))
			reg.eip = 0x46EDEF;
		});
	HookBegin((LPVOID)0x46EE1C, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.edi, { .mStage = ProjectileEventStage::ToPeaAfterType, .mGridX = reg.ebx }))
			reg.eip = 0x46EE70;
		});
	// CMP 和 mDead 写入均已执行，未接管时保留原标志供其后的分支使用。
	HookBegin((LPVOID)0x46EB28, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.esi, { ProjectileEventStage::DieAfterMark }))
			reg.eip = 0x46EB3E;
	}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x46EB00, [](Register& reg) {
		// TodDrawImageCelScaledF(g, image, x, y, col, row, sx, sy)。由调用方清理参数。
		const auto args = (const float*)reg.esp;
		if (EventStages::Dispatch((Projectile*)reg.esi, { .mStage = ProjectileEventStage::DrawShadowBeforeImage,
			.mGraphics = (Sexy::Graphics*)reg.eax, .mShadow = { args[0], args[1], args[4], args[5] } }))
			reg.eip = 0x46EB05;
	});
	InitProjectileEffectPositions();
	HookBegin((LPVOID)0x46EB20, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.eax, { ProjectileEventStage::DieBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Projectile* aProjectile = (Projectile*)reg.eax;
		if (aProjectile->mDead) return;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			theEvent->Die(aProjectile, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x46CE80, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)((int*)reg.esp)[1], { ProjectileEventStage::CollisionBegin }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		int* aStack = (int*)reg.esp;
		Projectile* aProjectile = (Projectile*)aStack[1];
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->CheckForCollision(aProjectile, gModManager->getIExtraClass());
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x46D390, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.eax, { .mStage = ProjectileEventStage::SplashBegin, .mTargetZombie = ((Zombie**)reg.esp)[1] }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		int* aStack = (int*)reg.esp;
		Projectile* aProjectile = (Projectile*)reg.eax;
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->DoSplashDamage(aProjectile, gModManager->getIExtraClass(), (Zombie*)aStack[1]);
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x46ECB0, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.ecx, { .mStage = ProjectileEventStage::ToFireballBegin, .mGridX = reg.eax }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Projectile* aProjectile = (Projectile*)reg.ecx;
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->ConvertToFireball(aProjectile, gModManager->getIExtraClass(), reg.eax);
			});
		if (aHandled) reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x46EE00, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.eax, { .mStage = ProjectileEventStage::ToPeaBegin, .mGridX = reg.ebx }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Projectile* aProjectile = (Projectile*)reg.eax;
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->ConvertToPea(aProjectile, gModManager->getIExtraClass(), reg.ebx);
			});
		if (aHandled) reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x0046CA8D, [](Register& reg) {
		if (EventStages::ConsumeInitializationExit((Projectile*)reg.ebp)) return;
		Projectile* aProjectile = (Projectile*)reg.ebp;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Initialize(aProjectile, gModManager->getIExtraClass());
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
			{
				aIProjectileEvent[i]->Initialize(aProjectile, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x0046E59B, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			Sexy::Image* aImage = aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->GetProjectileImage(aProjectile, gModManager->getIExtraClass());
			*(Sexy::Image**)(reg.esp + 0xC) = aImage;
		}
		});
	HookBegin((LPVOID)0x0046E6D3, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			float aScale = *(float*)(reg.esp + 0x10);
			bool aMirror = *(bool*)(reg.esp + 0x20);
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideScaleAndMirror(aProjectile, gModManager->getIExtraClass(), aScale, aMirror);
			*(float*)(reg.esp + 0x10) = aScale;
			*(bool*)(reg.esp + 0x20) = aMirror;
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
			{
				float aScale = *(float*)(reg.esp + 0x10);
				bool aMirror = *(bool*)(reg.esp + 0x20);
				aIProjectileEvent[i]->OverrideScaleAndMirror(aProjectile, gModManager->getIExtraClass(), aScale, aMirror);
				*(float*)(reg.esp + 0x10) = aScale;
				*(bool*)(reg.esp + 0x20) = aMirror;
			}
		}
		});
	// 1051 Projectile::Draw 的普通贴图和矩阵贴图分别调用 DrawImageMirror 和 TodBltMatrix。
	HookBegin((LPVOID)0x0046E75F, [](Register& reg) {
		auto aProjectile = (Projectile*)reg.esi;
		auto g = *(Sexy::Graphics**)(reg.ebp + 0xC);
		auto aImage = *(Sexy::Image**)(reg.esp + 0xC);
		bool aMirror = *(bool*)(reg.esp + 0x20);
		auto& aSrc = *(Sexy::Rect*)(reg.esp + 0x24);
		bool aDrawn = DrawProjectileLayers(aProjectile, aImage, g->mDrawMode,
			[&](Sexy::Image* theImage, const Sexy::Color& theColor, int theMode) {
				g->PushState();
				g->SetDrawMode(theMode);
				g->SetColorizeImages(true);
				g->SetColor(theColor);
				g->DrawImageMirror(theImage, Sexy::Rect(0, 0, reg.edi, reg.ebx), aSrc, aMirror);
				g->PopState();
			});
		if (aDrawn)
			reg.eip = 0x46E82A;
		});

	HookBegin((LPVOID)0x0046E804, [](Register& reg) {
		auto aProjectile = *(Projectile**)(reg.ebp + 8);
		auto g = (Sexy::Graphics*)reg.esi;
		auto aImage = *(Sexy::Image**)(reg.esp + 0xC);
		auto& aSrc = *(Sexy::Rect*)(reg.esp + 0x24);
		auto& aTransform = *(Sexy::SexyTransform2D*)(reg.esp + 0x44);
		bool aDrawn = DrawProjectileLayers(aProjectile, aImage, g->mDrawMode,
			[&](Sexy::Image* theImage, const Sexy::Color& theColor, int theMode) {
				TodBltMatrix(g, theImage, aTransform, g->mClipRect, theColor, theMode, aSrc);
			});
		if (aDrawn)
		{
			reg.esi = (uint32_t)aProjectile;
			reg.eip = 0x46E826;
		}
		});
	HookBegin((LPVOID)0x0046E460, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.eax, { ProjectileEventStage::UpdateBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Projectile* aProjectile = (Projectile*)reg.eax;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Update(aProjectile, gModManager->getIExtraClass());
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
			{
				aIProjectileEvent[i]->Update(aProjectile, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x0046DCC0, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.esi, { ProjectileEventStage::MotionAfterMove }))
		{
			reg.eip = 0x46DD21;
			return;
		}
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->UpdateMotion(aProjectile, gModManager->getIExtraClass());
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
			{
				aIProjectileEvent[i]->UpdateMotion(aProjectile, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x0046E82A, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.esi, { ProjectileEventStage::DrawBeforeAttachments, *(Sexy::Graphics**)(reg.ebp + 12) }))
		{
			reg.eip = 0x46E89B;
			return;
		}
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Draw(aProjectile, gModManager->getIExtraClass(), aGraphics);
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
			{
				Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
				aIProjectileEvent[i]->Draw(aProjectile, gModManager->getIExtraClass(), aGraphics);
			}
		}
		});
	//保留 OnImpact 的原版伤害和特效。只在这次命中末尾跳过 Die，允许回调中嵌套命中。
	// DoImpact 有四个尾调用 Die 的出口。按调用栈配对，嵌套命中互不影响。
	struct Impact
	{
		int32_t mStack;
		Zombie* mZombie;
		bool mDie;
		bool mStopped;
	};
	static thread_local std::vector<Impact> aImpacts;
	HookBegin((LPVOID)0x46E000, [](Register& reg) {
		if (EventStages::Dispatch((Projectile*)reg.ecx, { .mStage = ProjectileEventStage::ImpactBegin, .mTargetZombie = (Zombie*)reg.eax }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Projectile* aProjectile = (Projectile*)reg.ecx;
		Zombie* aZombie = (Zombie*)reg.eax;
		bool aBreak = true;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			aBreak &= aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OnImpact(aProjectile, gModManager->getIExtraClass(), aZombie);
		}

		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
			{
				aBreak &= aIProjectileEvent[i]->OnImpact(aProjectile, gModManager->getIExtraClass(), aZombie);
			}
		}
		aImpacts.push_back({ reg.esp, aZombie, aBreak, false });
		});
	static auto aStopImpact = [](Register& reg, ProjectileEventStage theStage) {
		if (!EventStages::Dispatch((Projectile*)reg.edi, { .mStage = theStage, .mTargetZombie = (Zombie*)reg.esi })) return;
		if (!aImpacts.empty() && aImpacts.back().mStack == reg.esp + 0x24)
			aImpacts.back().mStopped = true;
		reg.eip = 0x46E206; // 收回临时变量后从第一个尾调用返回，不再触发 ImpactBeforeDie。
	};
	HookBegin((LPVOID)0x46E013, [](Register& reg) {
		aStopImpact(reg, ProjectileEventStage::ImpactAfterSound);
		});
	HookBegin((LPVOID)0x46E080, [](Register& reg) {
		aStopImpact(reg, ProjectileEventStage::ImpactAfterDamage);
		});
	for (DWORD aAddress : { 0x46E20F, 0x46E2C5, 0x46E429, 0x46E45A })
	{
		HookBegin((LPVOID)aAddress, [](Register& reg) {
			Impact aImpact{ reg.esp, nullptr, true, false };
			if (!aImpacts.empty() && aImpacts.back().mStack == reg.esp)
			{
				aImpact = aImpacts.back();
				aImpacts.pop_back();
			}
			bool aKeep = aImpact.mStopped || !aImpact.mDie || EventStages::Dispatch((Projectile*)reg.eax,
				{ .mStage = ProjectileEventStage::ImpactBeforeDie, .mTargetZombie = aImpact.mZombie });
			reg.eip = aKeep ? Asm_Ret(0) : 0x46EB20;
			}, OriginalCodeLocation_Without);
	}
	HookBegin((LPVOID)0x0046EA60, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		float& aOffsetX = *(float*)(reg.esp + 0x10);
		float& aOffsetY = *(float*)(reg.esp + 0x18);
		float& aScale = *(float*)(reg.esp + 0x14);
		float& aStretch = *(float*)(reg.esp + 0x20);
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
			(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideShadowOffsetAndScaleAndStretch(aProjectile, gModManager->getIExtraClass(), aOffsetX, aOffsetY, aScale, aStretch);
		}

		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
			{
				aIProjectileEvent[i]->OverrideShadowOffsetAndScaleAndStretch(aProjectile, gModManager->getIExtraClass(), aOffsetX, aOffsetY, aScale, aStretch);
			}
		}
		});
	//存档Hook
	HookBegin((LPVOID)0x00482459, [](Register& reg) {
		SaveGameContext* theSaveGameContext = (SaveGameContext*)reg.edi;
		DataArray<Projectile>* theProjectiles = (DataArray<Projectile>*)reg.ebp;
		SyncBoardObjectTypes(theSaveGameContext, nullptr, *theProjectiles, &Projectile::mProjectileType,
			&ModInformation::mNewProjectileStartType, &ModInformation::mNewProjectileCount, NUM_PROJECTILES);
		SyncObjectExtraClassData<Projectile>(theSaveGameContext, theProjectiles,
			gModManager->getProjectileExtraClass(), gModManager->getProjectileSaves(), ObjectSaveFormat::Original);
		});
}
