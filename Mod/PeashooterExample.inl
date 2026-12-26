#pragma once
#include <string>
#include "PVZ/SexyAppFramework/SexyCommon.h"

// 将 Enable 设为 true 可在选卡界面增加一个测试射手。框架不根据动画类型替植物绑定头部。
namespace PeashooterExample
{
	constexpr bool Enable = false;

	static std::string Name()
	{
		return std::string(ModId()) + ":BoundPea";
	}

	class Shooter : public INewPlant
	{
	public:
		const char* GetTypeId() override { return "BoundPea"; }

		PlantDefinition GetPlantDef() override
		{
			return gPlantDefs[SEED_PEASHOOTER];
		}

		void Initialize(Plant* thePlant, IExtraClass*) override
		{
			// 原版 PlantInitialize 已经创建身体。这里只处理这个射手额外需要的头部。
			if (!thePlant || !thePlant->mApp || thePlant->mBodyReanimID == REANIMATIONID_NULL) return;
			LawnApp* anApp = thePlant->mApp;
			Reanimation* aBody = anApp->ReanimationTryToGet(thePlant->mBodyReanimID);
			if (!aBody || anApp->ReanimationTryToGet(thePlant->mHeadReanimID)) return;

			// 替换自定义动画时可能缺少图层，先检查再创建，避免留下未挂接的动画。
			const char* aTrack = aBody->TrackExists("anim_stem") ? "anim_stem" : "anim_idle";
			if (!aBody->TrackExists(aTrack) || !aBody->TrackExists("anim_head_idle")) return;
			aBody->mAnimRate = Sexy::RandRangeFloat(15.0f, 20.0f);
			Reanimation* aHead = anApp->AddReanimation(0.0f, 0.0f, thePlant->mRenderOrder + 2, aBody->mReanimationType);
			if (!aHead) return;
			aHead->mLoopType = REANIM_LOOP;
			aHead->mAnimRate = aBody->mAnimRate;
			aHead->SetFramesForLayer("anim_head_idle");
			// 原版发射、恢复待机及移除植物时均通过这个 ID 找到头部。
			thePlant->mHeadReanimID = anApp->ReanimationGetID(aHead);
			aHead->AttachToAnotherReanimation(aBody, aTrack);
		}
	};

	class Card : public IModEvent
	{
		int mType = -1;
	public:
		void AfterRegistration(IModInformation* theInfo) override
		{
			mType = theInfo->getType(ModType::Plant, Name().c_str());
		}

		void LoadingCompleted(LawnApp* theApp) override
		{
			// 卡面和场上的动画分开处理。每个缓存槽独立释放，不要直接复制原版图片指针。
			auto aCache = theApp ? theApp->mReanimatorCache : nullptr;
			if (!aCache || mType <= SEED_ZOMBIE_IMP || !aCache->mPlantImages.Contains(mType)) return;
			auto& anImage = aCache->mPlantImages[mType];
			if (!anImage) anImage = ReanimatorCache::MakeCachedPlantFrame(SEED_PEASHOOTER, VARIATION_NORMAL);
		}
	};

	bool Register(IObjectRegistry* theRegistry)
	{
		static Shooter aShooter;
		static Card aCard;
		theRegistry->RegisterPlant(&aShooter);
		return theRegistry->RegisterModEvent(&aCard) &&
			theRegistry->RegisterTag(ModType::Plant, "shared:peas", Name().c_str());
	}
}
