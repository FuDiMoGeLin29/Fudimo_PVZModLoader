#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewProjectile.h"
#include "../ModInterface/IProjectileEvent.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "../ModInterface/IProjectileSave.h"
#include "ExtraClassSyncFuncs.h"
#include "ProjectileHook.h"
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

void ProjectileHook::InitHooks()
{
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
			gModManager->getProjectileExtraClass().Clear(ExtraClassManager::GetObjectIndex(aProjectile->mBoard->mProjectiles, aProjectile));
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
	auto aOverrideColorHook = [](Register& reg) {
		Sexy::Graphics* aGraphics = nullptr;
		Projectile* aProjectile = nullptr;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		static ColorOverrider aNewProjectileColorOverrider = ColorOverrider();
		static std::vector<ColorOverrider> aColorOverriders;
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		switch (reg.fromAddress)
		{
		case 0x0046E75F:
		{
			aNewProjectileColorOverrider = ColorOverrider();
			aColorOverriders.clear();
			aProjectile = (Projectile*)reg.esi;
			aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			aGraphics->PushState();
			if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
				(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
			{
				aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideColor(aProjectile, gModManager->getIExtraClass(), aNewProjectileColorOverrider);
				aGraphics->SetColorizeImages(true);
				aGraphics->SetColor(aNewProjectileColorOverrider.mColorOverride);
				if (aNewProjectileColorOverrider.mFilterEffect != FILTER_EFFECT_NONE)
				{
					Sexy::Image* aImage = *(Sexy::Image**)(reg.esp + 0xC);
					*(Sexy::Image**)(reg.esp + 0xC) = FilterEffectGetImage(aImage, aNewProjectileColorOverrider.mFilterEffect);
				}
			}
			for (size_t i = 0; i < aIProjectileEvent.size(); i++)
			{
				if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
				{
					ColorOverrider aColorOverrider = ColorOverrider();
					aIProjectileEvent[i]->OverrideColor(aProjectile, gModManager->getIExtraClass(), aColorOverrider);
					aColorOverriders.push_back(aColorOverrider);
					aGraphics->SetColorizeImages(true);
					aGraphics->SetColor(aColorOverrider.mColorOverride);
					if (aColorOverrider.mFilterEffect != FILTER_EFFECT_NONE)
					{
						Sexy::Image* aImage = *(Sexy::Image**)(reg.esp + 0xC);
						*(Sexy::Image**)(reg.esp + 0xC) = FilterEffectGetImage(aImage, aColorOverrider.mFilterEffect);
					}
				}
			}
			break;
		}
		case 0x0046E78B:
		{
			aProjectile = (Projectile*)reg.esi;
			aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			bool isMirror = *(bool*)(reg.esp + 0x20);
			Sexy::Rect& aSrcRect = *(Sexy::Rect*)(reg.esp + 0x24);
			Sexy::Rect& aDestRect = *(Sexy::Rect*)(reg.esp + 0x34);
			Sexy::Image* aImage = *(Sexy::Image**)(reg.esp + 0xC);
			if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
				(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
			{
				if (aNewProjectileColorOverrider.mEnableExtraAdditiveDraw)
				{
					aGraphics->PushState();
					aGraphics->SetDrawMode(Sexy::Graphics::DRAWMODE_ADDITIVE);
					aGraphics->SetColorizeImages(true);
					aGraphics->SetColor(aNewProjectileColorOverrider.mExtraAdditiveColor);
					aGraphics->DrawImageMirror(aImage, aDestRect, aSrcRect, isMirror);
					aGraphics->PopState();
				}
				if (aNewProjectileColorOverrider.mEnableExtraOverlayDraw)
				{
					aGraphics->PushState();
					aGraphics->SetColorizeImages(true);
					aGraphics->SetColor(aNewProjectileColorOverrider.mExtraOverlayColor);
					aGraphics->DrawImageMirror(FilterEffectGetImage(aImage, FilterEffect::FILTER_EFFECT_WHITE), aDestRect, aSrcRect, isMirror);
					aGraphics->PopState();
				}
			}
			for (size_t i = 0; i < aIProjectileEvent.size(); i++)
			{
				if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
				{
					if (aColorOverriders.empty())
					{
						break;
					}
					ColorOverrider aColorOverrider = aColorOverriders[0];
					aColorOverriders.erase(aColorOverriders.begin());
					if (aColorOverrider.mEnableExtraAdditiveDraw)
					{
						aGraphics->PushState();
						aGraphics->SetDrawMode(Sexy::Graphics::DRAWMODE_ADDITIVE);
						aGraphics->SetColorizeImages(true);
						aGraphics->SetColor(aColorOverrider.mExtraAdditiveColor);
						aGraphics->DrawImageMirror(aImage, aDestRect, aSrcRect, isMirror);
						aGraphics->PopState();
					}
					if (aColorOverrider.mEnableExtraOverlayDraw)
					{
						aGraphics->PushState();
						aGraphics->SetColorizeImages(true);
						aGraphics->SetColor(aColorOverrider.mExtraOverlayColor);
						aGraphics->DrawImageMirror(FilterEffectGetImage(aImage, FilterEffect::FILTER_EFFECT_WHITE), aDestRect, aSrcRect, isMirror);
						aGraphics->PopState();
					}
				}
			}
			aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			aGraphics->PopState();
			break;
		}
		case 0x0046E804:
		{
			aGraphics = (Sexy::Graphics*)reg.esi;
			aProjectile = *(Projectile**)(reg.ebp + 0x8);
			Sexy::Rect& aSrcRect = *(Sexy::Rect*)(reg.esp + 0x24);
			Sexy::SexyTransform2D& aTransform = *(Sexy::SexyTransform2D*)(reg.esp + 0x44);
			Sexy::Image* aImage = *(Sexy::Image**)(reg.esp + 0xC);
			if (aProjectile->mProjectileType >= NUM_PROJECTILES &&
				(size_t)(aProjectile->mProjectileType - NUM_PROJECTILES) < aINewProjectile.size())
			{
				ColorOverrider aColorOverrider = ColorOverrider();
				aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideColor(aProjectile, gModManager->getIExtraClass(), aColorOverrider);
				if (aColorOverrider.mFilterEffect != FILTER_EFFECT_NONE)
				{
					aImage = FilterEffectGetImage(aImage, aColorOverrider.mFilterEffect);
					*(Sexy::Image**)(reg.esp + 0xC) = aImage;
				}
				TodBltMatrix(aGraphics, aImage, aTransform, aGraphics->mClipRect, aColorOverrider.mColorOverride, aGraphics->mDrawMode, aSrcRect);
				if (aColorOverrider.mEnableExtraAdditiveDraw)
				{
					TodBltMatrix(aGraphics, aImage, aTransform, aGraphics->mClipRect, aColorOverrider.mExtraAdditiveColor, Sexy::Graphics::DRAWMODE_ADDITIVE, aSrcRect);
				}
				if (aColorOverrider.mEnableExtraOverlayDraw)
				{
					TodBltMatrix(aGraphics, FilterEffectGetImage(aImage, FilterEffect::FILTER_EFFECT_WHITE), aTransform, aGraphics->mClipRect, aColorOverrider.mExtraOverlayColor, Sexy::Graphics::DRAWMODE_NORMAL, aSrcRect);
				}
				reg.esi = (uint32_t)aProjectile;
				reg.eip = 0x0046E826;
			}
			for (size_t i = 0; i < aIProjectileEvent.size(); i++)
			{
				if (MatchesProjectileEvent(aIProjectileEvent[i], aProjectile))
				{
					ColorOverrider aColorOverrider = ColorOverrider();
					aIProjectileEvent[i]->OverrideColor(aProjectile, gModManager->getIExtraClass(), aColorOverrider);
					if (aColorOverrider.mFilterEffect != FILTER_EFFECT_NONE)
					{
						aImage = FilterEffectGetImage(aImage, aColorOverrider.mFilterEffect);
						*(Sexy::Image**)(reg.esp + 0xC) = aImage;
					}
					TodBltMatrix(aGraphics, aImage, aTransform, aGraphics->mClipRect, aColorOverrider.mColorOverride, aGraphics->mDrawMode, aSrcRect);
					if (aColorOverrider.mEnableExtraAdditiveDraw)
					{
						TodBltMatrix(aGraphics, aImage, aTransform, aGraphics->mClipRect, aColorOverrider.mExtraAdditiveColor, Sexy::Graphics::DRAWMODE_ADDITIVE, aSrcRect);
					}
					if (aColorOverrider.mEnableExtraOverlayDraw)
					{
						TodBltMatrix(aGraphics, FilterEffectGetImage(aImage, FilterEffect::FILTER_EFFECT_WHITE), aTransform, aGraphics->mClipRect, aColorOverrider.mExtraOverlayColor, Sexy::Graphics::DRAWMODE_NORMAL, aSrcRect);
					}
					reg.esi = (uint32_t)aProjectile;
					reg.eip = 0x0046E826;
				}
			}
			break;
		}
		default:
			break;
		}
		};
	HookBegin((LPVOID)0x0046E75F, aOverrideColorHook);
	HookBegin((LPVOID)0x0046E78B, aOverrideColorHook);
	HookBegin((LPVOID)0x0046E804, aOverrideColorHook);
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
