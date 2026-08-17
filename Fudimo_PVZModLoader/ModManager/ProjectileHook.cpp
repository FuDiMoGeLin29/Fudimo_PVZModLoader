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

//void SyncProjectileExtraClassData(SaveGameContext* theSaveGameContext, DataArray<Projectile>* theProjectiles)
//{
//	//bool theReadingHasWarning = false;
//	if (!theSaveGameContext->mReading)
//	{
//		//ExtraClass
//		int aModCount = gModManager->getMods().size();
//		theSaveGameContext->SyncInt(aModCount);
//		for (size_t j = 0; j < theProjectiles->mMaxUsedCount; j++)
//		{
//			for (int i = 0; i < aModCount; i++)
//			{
//				ModInformation& aCurrentMod = gModManager->getMods()[i];
//
//				int aModIdSize = aCurrentMod.mModId.size();
//				theSaveGameContext->SyncInt(aModIdSize);
//
//				char* aModId = new char[aModIdSize];
//				memcpy(aModId, aCurrentMod.mModId.c_str(), aModIdSize);
//				theSaveGameContext->SyncBytes(aModId, aModIdSize);
//				delete[] aModId;
//
//				int aModExtraClassSize = gModManager->getIExtraClass()->getModProjectileExtraClassSize(aCurrentMod.mModId.c_str());
//				void* aExtraClassData = gModManager->getIExtraClass()->getProjectileExtraClassPointer(j, aCurrentMod.mModId.c_str());
//				theSaveGameContext->SyncInt(aModExtraClassSize);
//				theSaveGameContext->SyncBytes(aExtraClassData, aModExtraClassSize);
//				std::vector<IProjectileSave*>& aProjectileSaves = gModManager->getProjectileSaves(aCurrentMod.mModId.c_str());
//				int aProjectileSaveCount = aProjectileSaves.size();
//				theSaveGameContext->SyncInt(aProjectileSaveCount);
//				for (int k = 0; k < aProjectileSaveCount; k++)
//				{
//					uint8_t* aSaveData = nullptr;
//					int aSaveSize = 0;
//					aProjectileSaves[k]->SavingData(aSaveData, aSaveSize, &theProjectiles->mBlock[j].mItem, gModManager->getIExtraClass());
//					if (aSaveData && aSaveSize > 0)
//					{
//						theSaveGameContext->SyncInt(aSaveSize);
//						theSaveGameContext->SyncBytes(aSaveData, aSaveSize);
//					}
//					else
//					{
//						int aZero = 0;
//						theSaveGameContext->SyncInt(aZero);
//					}
//					aProjectileSaves[k]->SavingDataFree(aSaveData);
//				}
//			}
//		}
//	}
//	else
//	{
//		//ExtraClass
//		int aModCount;
//		theSaveGameContext->SyncInt(aModCount);
//		for (size_t j = 0; j < theProjectiles->mMaxUsedCount; j++)
//		{
//			for (int i = 0; i < aModCount; i++)
//			{
//				int aModIdSize;
//				theSaveGameContext->SyncInt(aModIdSize);
//
//				char* aModId = new char[aModIdSize + 1];
//				theSaveGameContext->SyncBytes(aModId, aModIdSize);
//				aModId[aModIdSize] = '\0';
//
//				int aModExtraClassSize;
//				theSaveGameContext->SyncInt(aModExtraClassSize);
//				uint8_t* aExtraClassData = new uint8_t[aModExtraClassSize];
//				theSaveGameContext->SyncBytes(aExtraClassData, aModExtraClassSize);
//				int aProjectileSaveCount;
//				theSaveGameContext->SyncInt(aProjectileSaveCount);
//				std::vector<std::vector<uint8_t>> aReadingDatas;
//				std::vector<int> aReadingSizes;
//				for (int k = 0; k < aProjectileSaveCount; k++)
//				{
//					int aReadingSize;
//					theSaveGameContext->SyncInt(aReadingSize);
//					std::vector<uint8_t> aReadingData;
//					if (aReadingSize > 0)
//					{
//						aReadingData.resize(aReadingSize);
//						theSaveGameContext->SyncBytes(aReadingData.data(), aReadingSize);
//					}
//					aReadingDatas.push_back(aReadingData);
//					aReadingSizes.push_back(aReadingSize);
//				}
//
//				ModInformation* aCurrentMod = gModManager->getModInformation(aModId);
//				if (aCurrentMod == nullptr)
//				{
//					if (!gHasWarning)
//					{
//						MessageBox(0, _T("存在未知Mod的数据，已丢弃该数据的加载，若想保留数据，请在原版的\"继续游戏\"窗口点\"取消\""), _T("警告！"), MB_ICONWARNING);
//						gHasWarning = true;
//					}
//				}
//				else
//				{
//					gModManager->getIExtraClass()->setModProjectileExtraClassSize(aModExtraClassSize, aModId);
//					gModManager->getIExtraClass()->setProjectileExtraClassData(j, aExtraClassData, aModExtraClassSize, aModId);
//					std::vector<IProjectileSave*>& aProjectileSaves = gModManager->getProjectileSaves(aModId);
//					for (int k = 0; k < min(aProjectileSaveCount, aProjectileSaves.size()); k++)
//					{
//						aProjectileSaves[k]->ReadingData(aReadingDatas[k].data(), aReadingSizes[k], &theProjectiles->mBlock[j].mItem, gModManager->getIExtraClass());
//					}
//				}
//				delete[] aExtraClassData;
//				delete[] aModId;
//			}
//		}
//	}
//}
//
//void SyncNewProjectileStartType(SaveGameContext* theSaveGameContext, LawnApp* theApp)
//{
//	//bool theReadingHasWarning = false;
//	if (!theSaveGameContext->mReading)
//	{
//		int aModCount = gModManager->getMods().size();
//		theSaveGameContext->SyncInt(aModCount);
//		for (size_t i = 0; i < aModCount; i++)
//		{
//			ModInformation& aCurrentMod = gModManager->getMods()[i];
//
//			int aModIdSize = aCurrentMod.mModId.size();
//			theSaveGameContext->SyncInt(aModIdSize);
//
//			char* aModId = new char[aModIdSize];
//			memcpy(aModId, aCurrentMod.mModId.c_str(), aModIdSize);
//			theSaveGameContext->SyncBytes(aModId, aModIdSize);
//			delete[] aModId;
//
//			int aNewProjectileStartType = aCurrentMod.mNewProjectileStartType;
//			theSaveGameContext->SyncInt(aNewProjectileStartType);
//		}
//	}
//	else
//	{
//		std::vector<std::string> aModIds;
//		std::vector<int> aNewProjectileStartTypes;
//		std::vector<bool> aIsHasThisMods;
//		int aModCount;
//		theSaveGameContext->SyncInt(aModCount);
//		for (size_t i = 0; i < aModCount; i++)
//		{
//			int aModIdSize;
//			theSaveGameContext->SyncInt(aModIdSize);
//
//			char* aModId = new char[aModIdSize + 1];
//			theSaveGameContext->SyncBytes(aModId, aModIdSize);
//			aModId[aModIdSize] = '\0';
//			aModIds.push_back(aModId);
//
//			int aNewProjectileStartType;
//			theSaveGameContext->SyncInt(aNewProjectileStartType);
//			aNewProjectileStartTypes.push_back(aNewProjectileStartType);
//
//			ModInformation* aCurrentMod = gModManager->getModInformation(aModId);
//			if (aCurrentMod == nullptr)
//			{
//				if (!gHasWarning)
//				{
//					MessageBox(0, _T("存在未知Mod的数据，已丢弃该数据的加载，若想保留数据，请在原版的\"继续游戏\"窗口点\"取消\""), _T("警告！"), MB_ICONWARNING);
//					gHasWarning = true;
//				}
//				aIsHasThisMods.push_back(false);
//			}
//			else
//			{
//				aIsHasThisMods.push_back(true);
//			}
//			delete[] aModId;
//		}
//		Board* aBoard = theApp->mBoard;
//		Projectile* aProjectile = nullptr;
//		while (aBoard->IterateProjectiles(aProjectile))
//		{
//			if (aProjectile->mProjectileType >= NUM_PROJECTILES)
//			{
//				for (size_t i = 0; i < aModCount; i++)
//				{
//					if (aProjectile->mProjectileType >= aNewProjectileStartTypes[i] && ((i < aModCount - 1) ? aProjectile->mProjectileType < aNewProjectileStartTypes[i + 1] : true))
//					{
//						if (!aIsHasThisMods[i])
//						{
//							aProjectile->Die();
//						}
//						else
//						{
//							ModInformation* aCurrentMod = gModManager->getModInformation(aModIds[i].c_str());
//							int aStartIdOffset = (int)aProjectile->mProjectileType - aNewProjectileStartTypes[i];
//							aProjectile->mProjectileType = (ProjectileType)(aCurrentMod->mNewProjectileStartType + aStartIdOffset);
//						}
//					}
//				}
//			}
//		}
//	}
//}

void ProjectileHook::InitHooks()
{
	HookBegin((LPVOID)0x0046CA8D, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.ebp;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Initialize(aProjectile, gModManager->getIExtraClass());
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
			{
				aIProjectileEvent[i]->Initialize(aProjectile, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x0046E59B, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			Sexy::Image* aImage = aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->GetProjectileImage(aProjectile, gModManager->getIExtraClass());
			*(Sexy::Image**)(reg.esp + 0xC) = aImage;
		}
		});
	HookBegin((LPVOID)0x0046E6D3, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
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
			if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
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
			aProjectile = (Projectile*)reg.esi;
			aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			aGraphics->PushState();
			if (aProjectile->mProjectileType >= NUM_PROJECTILES)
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
				if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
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
			if (aProjectile->mProjectileType >= NUM_PROJECTILES)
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
				if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
				{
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
			if (aProjectile->mProjectileType >= NUM_PROJECTILES)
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
				if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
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
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Update(aProjectile, gModManager->getIExtraClass());
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
			{
				aIProjectileEvent[i]->Update(aProjectile, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x0046DCC0, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->UpdateMotion(aProjectile, gModManager->getIExtraClass());
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
			{
				aIProjectileEvent[i]->UpdateMotion(aProjectile, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x0046E82A, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->Draw(aProjectile, gModManager->getIExtraClass(), aGraphics);
		}
		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
			{
				Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.ebp + 0xC);
				aIProjectileEvent[i]->Draw(aProjectile, gModManager->getIExtraClass(), aGraphics);
			}
		}
		});
	HookBegin((LPVOID)0x46E000, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.ecx;
		Zombie* aZombie = (Zombie*)reg.eax;
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OnImpact(aProjectile, gModManager->getIExtraClass(), aZombie);
		}

		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
			{
				aIProjectileEvent[i]->OnImpact(aProjectile, gModManager->getIExtraClass(), aZombie);
			}
		}
		});
	HookBegin((LPVOID)0x0046EA60, [](Register& reg) {
		Projectile* aProjectile = (Projectile*)reg.esi;
		float& aOffsetX = *(float*)(reg.esp + 0x10);
		float& aOffsetY = *(float*)(reg.esp + 0x18);
		float& aScale = *(float*)(reg.esp + 0x14);
		float& aStretch = *(float*)(reg.esp + 0x20);
		std::vector<INewProjectile*>& aINewProjectile = gModManager->getINewProjectiles();
		if (aProjectile->mProjectileType >= NUM_PROJECTILES)
		{
			aINewProjectile[aProjectile->mProjectileType - NUM_PROJECTILES]->OverrideShadowOffsetAndScaleAndStretch(aProjectile, gModManager->getIExtraClass(), aOffsetX, aOffsetY, aScale, aStretch);
		}

		std::vector<IProjectileEvent*>& aIProjectileEvent = gModManager->getIProjectileEvents();
		for (size_t i = 0; i < aIProjectileEvent.size(); i++)
		{
			if (aIProjectileEvent[i]->getProjectileType() == (int)aProjectile->mProjectileType)
			{
				aIProjectileEvent[i]->OverrideShadowOffsetAndScaleAndStretch(aProjectile, gModManager->getIExtraClass(), aOffsetX, aOffsetY, aScale, aStretch);
			}
		}
		});
	//存档Hook
	HookBegin((LPVOID)0x00482459, [](Register& reg) {
		SaveGameContext* theSaveGameContext = (SaveGameContext*)reg.edi;
		DataArray<Projectile>* theProjectiles = (DataArray<Projectile>*)reg.ebp;
		LawnApp* theApp = ReadPtr(LawnApp*, 0x6A9EC0);
		//SyncNewProjectileStartType(theSaveGameContext, theApp);
		//SyncProjectileExtraClassData(theSaveGameContext, theProjectiles);
		SyncNewObjectStartType<Projectile>(theSaveGameContext, theApp,
			[](ModInformation& theMod) {
				return theMod.mNewProjectileStartType;
			},
			[&](Projectile*& theProjectile) {
				return theApp->mBoard->IterateProjectiles(theProjectile);
			},
			[](Projectile* theProjectile) {
				return theProjectile->mProjectileType;
			},
			NUM_PROJECTILES,
			[](Projectile* theProjectile) {
				theProjectile->Die();
			},
			[](Projectile* theProjectile, int theType) {
				theProjectile->mProjectileType = (ProjectileType)theType;
			});
		SyncObjectExtraClassData<Projectile>(theSaveGameContext, theProjectiles,
			[](const char* theModId) {
				return gModManager->getIExtraClass()->getModProjectileExtraClassSize(theModId);
			},
			[](int theObjectIndex, const char* theModId) {
				return gModManager->getIExtraClass()->getProjectileExtraClassPointer(theObjectIndex, theModId);
			},
			[](const char* theModId)->std::vector<IProjectileSave*>& {
				return gModManager->getProjectileSaves(theModId);
			},
			[](size_t theSize, const char* theModId) {
				gModManager->getIExtraClass()->setModProjectileExtraClassSize(theSize, theModId);
			},
			[](int theProjectileIndex, const void* theData, size_t theSize, const char* theModId) {
				gModManager->getIExtraClass()->setProjectileExtraClassData(theProjectileIndex, theData, theSize, theModId);
			});
		});
}
