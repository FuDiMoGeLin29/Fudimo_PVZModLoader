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
	InitProjectileEffectPositions();
	HookBegin((LPVOID)0x46EB20, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.eax;
		if (aProjectile->mDead) return;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			theEvent->Die(aProjectile, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x46CE80, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Projectile* aProjectile = (Projectile*)aStack[1];
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->CheckForCollision(aProjectile, gModManager->getIExtraClass());
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x46D390, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Projectile* aProjectile = (Projectile*)reg.eax;
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->DoSplashDamage(aProjectile, gModManager->getIExtraClass(), (Zombie*)aStack[1]);
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x46ECB0, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.ecx;
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->ConvertToFireball(aProjectile, gModManager->getIExtraClass(), reg.eax);
			});
		if (aHandled) reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x46EE00, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.eax;
		bool aHandled = false;
		ForEachProjectileEvent(aProjectile, [&](auto* theEvent) {
			aHandled |= theEvent->ConvertToPea(aProjectile, gModManager->getIExtraClass(), reg.ebx);
			});
		if (aHandled) reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x0046CA8D, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.ebp;
		if (aProjectile->mBoard != nullptr)
		{
			gModManager->getProjectileExtraClass().Clear(aProjectile->mBoard->mProjectiles, aProjectile);
		}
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
	static thread_local std::vector<int32_t> aKeepProjectile;
	HookBegin((LPVOID)0x46E000, [](Register& reg) {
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
		if (!aBreak)
		{
			aKeepProjectile.push_back(reg.esp);
		}
		});
	for (DWORD aAddress : { 0x46E20F, 0x46E2C5, 0x46E429, 0x46E45A })
	{
		HookBegin((LPVOID)aAddress, [](Register& reg) {
			if (!aKeepProjectile.empty() && aKeepProjectile.back() == reg.esp)
			{
				aKeepProjectile.pop_back();
				reg.eip = Asm_Ret(0);
				return;
			}
			reg.eip = 0x46EB20;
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
