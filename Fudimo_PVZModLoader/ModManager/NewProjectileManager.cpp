#include "NewProjectileManager.h"
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../ModInterface/INewProjectile.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"

ProjectileDefinition* gNewProjectileDefinition = nullptr;

void NewProjectileManager::InitNewProjectile()
{
	std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
	gNewProjectileDefinition = new ProjectileDefinition[aINewProjectile.size() + NUM_PROJECTILES];
	memcpy(gNewProjectileDefinition, gProjectileDefinition, sizeof(ProjectileDefinition) * NUM_PROJECTILES);
	WriteMemoryType(0x0046D3AB, (uintptr_t)&gNewProjectileDefinition);
	WriteMemoryType(0x0046E578, (uintptr_t)&gNewProjectileDefinition);
	WriteMemoryType(0x0046CFE1, (uintptr_t)&gNewProjectileDefinition[0].mDamage);
	WriteMemoryType(0x0046D79C, (uintptr_t)&gNewProjectileDefinition[0].mDamage);
	WriteMemoryType(0x0046E076, (uintptr_t)&gNewProjectileDefinition[0].mDamage);
	for (size_t i = 0; i < aINewProjectile.size(); i++)
	{
		gNewProjectileDefinition[NUM_PROJECTILES + i] = aINewProjectile[i]->GetProjectileDef();
	}
	HookBegin((LPVOID)0x0046CA6E, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.ebp;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Initialize(aProjectile, nullptr);
		}
		});
	HookBegin((LPVOID)0x0046E59B, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			Sexy::Image* aImage = aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->GetProjectileImage(aProjectile, nullptr);
			*(Sexy::Image**)(reg.esp + 0xC) = aImage;
		}
		});
	HookBegin((LPVOID)0x0046E6D3, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			float aScale = 1.0f;
			bool aMirror = false;
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideScaleAndMirror(aProjectile, nullptr, aScale, aMirror);
			*(float*)(reg.esp + 0x10) = aScale;
			*(bool*)(reg.esp + 0x20) = aMirror;
		}
		});
	auto aOverrideColorHook = [](Register& reg) {
		Sexy::Graphics* aGraphics = nullptr;
		Projectile* aProjectile = nullptr;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		static ColorOverrider aColorOverrider;
		switch (reg.fromAddress)
		{
		case 0x0046E75F:
		{
			aProjectile = (Projectile*)reg.esi;
			aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			aGraphics->PushState();
			if (aProjectile->mProjectileType >= NUM_PROJECTILES)
			{
				aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideColor(aProjectile, nullptr, aColorOverrider);
				aGraphics->SetColorizeImages(true);
                aGraphics->SetColor(aColorOverrider.mColorOverride);
				if (aColorOverrider.mFilterEffect != FILTER_EFFECT_NONE)
				{
					Sexy::Image* aImage = *(Sexy::Image**)(reg.esp + 0xC);
					*(Sexy::Image**)(reg.esp + 0xC) = FilterEffectGetImage(aImage, aColorOverrider.mFilterEffect);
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
			if (aProjectile->mProjectileType >= NUM_PROJECTILES)
			{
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
			if (aProjectile->mProjectileType >= NUM_PROJECTILES)
			{
				aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideColor(aProjectile, nullptr, aColorOverrider);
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
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Update(aProjectile, nullptr);
		}
		});
	HookBegin((LPVOID)0x0046DCC0, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->UpdateMotion(aProjectile, nullptr);
		}
		});
	HookBegin((LPVOID)0x0046E82A, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Draw(aProjectile, nullptr, aGraphics);
		}
		});
	HookBegin((LPVOID)0x46E000, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.ecx;
		Zombie* aZombie = (Zombie*)reg.eax;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
        if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			if (aZombie != nullptr)
			{
				aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OnHitZombie(aProjectile, nullptr, aZombie);
			}
		}
		});
}
