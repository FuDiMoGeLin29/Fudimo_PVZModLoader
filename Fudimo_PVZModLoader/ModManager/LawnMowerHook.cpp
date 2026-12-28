#include "LawnMowerHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/ILawnMowerEvent.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "ExtraClassSyncFuncs.h"
#include "ObjectAnimation.h"
#include "BoardEvents.h"

static INewLawnMower* GetNewLawnMower(LawnMower* theLawnMower)
{
	int aType = theLawnMower->mMowerType;
	return aType >= NUM_MOWER_TYPES ? gModManager->getNewLawnMower(aType - NUM_MOWER_TYPES) : nullptr;
}

static void ApplyMowerDefinition(LawnMower* theMower, const LawnMowerDefinition& theDef)
{
	theMower->mPosX = theDef.mInitialX;
	theMower->mPosY = theMower->mBoard->GetPosYBasedOnRow(theMower->mPosX + 40, theMower->mRow) + 23;
	theMower->mAltitude = theDef.mAltitude;
	theMower->mVisible = theDef.mVisible;
	auto aApp = theMower->mApp;
	auto aAnim = aApp->ReanimationTryToGet(theMower->mReanimID);
	if (theDef.mReanimationType != REANIM_NONE && (!aAnim || aAnim->mReanimationType != theDef.mReanimationType))
	{
		// 先确认新动画创建成功，再释放按地形创建的原版动画。
		auto aNew = ObjectAnimation::Create(aApp, theDef.mReanimationType, 0, 18, theMower->mRenderOrder);
		if (aNew)
		{
			theMower->mReanimID = aApp->ReanimationGetID(aNew);
			if (aAnim) aAnim->ReanimationDie();
			aAnim = aNew;
		}
	}
	if (aAnim)
	{
		ObjectAnimation::Play(aAnim, theDef.mIdleTrack, 0);
		if (theDef.mScale > 0) aAnim->OverrideScale(theDef.mScale, theDef.mScale);
	}
}

// 原版初始化会按地形指定小推车类型，完成后再写入注册类型。
void LawnMower::LawnMowerInitialize(int theRow, LawnMowerType theType)
{
	LawnMowerInitialize(theRow);
	// 显式指定的原版小推车也要使用相应的动画，不能保留由地形选出的另一种外观。
	if (theType >= 0 && theType < NUM_MOWER_TYPES && mMowerType != theType)
		ApplyMowerDefinition(this, GetLawnMowerDefinition(theType));
	mMowerType = theType;
	LawnMowerHook::Initialize(this);
}

void LawnMowerHook::Initialize(LawnMower* aLawnMower)
{
	if (aLawnMower->mBoard != nullptr)
	{
		gModManager->getLawnMowerExtraClass().Clear(aLawnMower->mBoard->mLawnMowers, aLawnMower);
	}
	INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
	if (aNewLawnMower != nullptr)
	{
		if (aNewLawnMower->GetVTableVersion() >= 3)
			ApplyMowerDefinition(aLawnMower, GetLawnMowerDefinition(aLawnMower->mMowerType));
		aNewLawnMower->Initialize(aLawnMower, gModManager->getIExtraClass());
	}
	for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
	{
		int aType = aEvent->getLawnMowerType();
		if (aType < 0 || aType == aLawnMower->mMowerType)
		{
			aEvent->Initialize(aLawnMower, gModManager->getIExtraClass());
		}
	}
}

void LawnMowerHook::InitHooks()
{
	//初始小推车和备用小推车。0x40BD18 是多条跳转的目标，不能跨过它。
	auto aInitialize = [](Register& reg) {
		auto aMower = (LawnMower*)reg.esi;
		BoardEvents::ChooseLawnMower(aMower, NUM_MOWER_TYPES + (int)gModManager->getINewLawnMowers().size());
		Initialize(aMower);
		};
	HookBegin((LPVOID)0x40BD0F, aInitialize, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x458D85, aInitialize);
	HookBegin((LPVOID)0x4586E0, [](Register& reg) {
		LawnMower* aLawnMower = *(LawnMower**)(reg.esp + 4);
		if (aLawnMower == nullptr)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->Update(aLawnMower, gModManager->getIExtraClass());
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->Update(aLawnMower, gModManager->getIExtraClass());
			}
		}
		});
	// 1051 在遍历僵尸前已构造攻击矩形。只改矩形，保留原版的僵尸筛选和碾压判定。
	HookBegin((LPVOID)0x458819, [](Register& reg) {
		auto aMower = (LawnMower*)reg.ebp;
		auto aNew = GetNewLawnMower(aMower);
		if (!aNew || aNew->GetVTableVersion() < 3) return;
		const auto& aDef = GetLawnMowerDefinition(aMower->mMowerType);
		if (!aDef.mAutoTrigger && aMower->mMowerState == MOWER_READY)
		{
			reg.eip = 0x458A6E;
			return;
		}
		auto& aRect = *(Sexy::Rect*)(reg.esp + 0x10);
		aRect.mX += aDef.mAttackRect.mX;
		aRect.mY += aDef.mAttackRect.mY;
		aRect.mWidth = aDef.mAttackRect.mWidth;
		aRect.mHeight = aDef.mAttackRect.mHeight;
		});
	// 写入原版减速曲线的输入速度，后续地形和出界处理仍由原版完成。
	HookBegin((LPVOID)0x4588E2, [](Register& reg) {
		auto aNew = GetNewLawnMower((LawnMower*)reg.ebp);
		if (aNew && aNew->GetVTableVersion() >= 3)
			*(float*)(reg.esp + 0x34) = GetLawnMowerDefinition(((LawnMower*)reg.ebp)->mMowerType).mSpeed;
		});
	// 原版待机帧缓存只有 NUM_MOWER_TYPES 项。新增类型始终绘制实例动画。
	HookBegin((LPVOID)0x458C81, [](Register& reg) {
		if (((LawnMower*)reg.ebx)->mMowerType >= NUM_MOWER_TYPES) reg.eip = 0x458CBE;
		});
	HookBegin((LPVOID)0x458A95, [](Register& reg) {
		LawnMower* aLawnMower = (LawnMower*)reg.edx;
		Sexy::Graphics* aGraphics = (Sexy::Graphics*)reg.ecx;
		if (aLawnMower == nullptr || aGraphics == nullptr || !aLawnMower->mVisible)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower == nullptr && gModManager->getILawnMowerEvents().empty())
		{
			return;
		}
		aGraphics->PushState();
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->Draw(aLawnMower, gModManager->getIExtraClass(), aGraphics);
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->Draw(aLawnMower, gModManager->getIExtraClass(), aGraphics);
			}
		}
		aGraphics->PopState();
		});
	HookBegin((LPVOID)0x458DA0, [](Register& reg) {
		LawnMower* aLawnMower = (LawnMower*)reg.esi;
		if (aLawnMower == nullptr || aLawnMower->mMowerState == MOWER_TRIGGERED)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->StartMower(aLawnMower, gModManager->getIExtraClass());
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->StartMower(aLawnMower, gModManager->getIExtraClass());
			}
		}
		});
	// StartMower 已设置原版播放速度，且已登记本行的触发波数。
	HookBegin((LPVOID)0x458E97, [](Register& reg) {
		auto aMower = (LawnMower*)reg.esi;
		auto aNew = GetNewLawnMower(aMower);
		if (!aNew || aNew->GetVTableVersion() < 3) return;
		const auto& aDef = GetLawnMowerDefinition(aMower->mMowerType);
		if (auto aAnim = aMower->mApp->ReanimationTryToGet(aMower->mReanimID))
			ObjectAnimation::Play(aAnim, aDef.mStartTrack, aDef.mAnimRate);
		});
	HookBegin((LPVOID)0x458D10, [](Register& reg) {
		LawnMower* aLawnMower = (LawnMower*)reg.eax;
		if (aLawnMower == nullptr)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->Die(aLawnMower, gModManager->getIExtraClass());
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->Die(aLawnMower, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x481A3E, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSaveGame = (SaveGameContext*)reg.ebx;
		SyncBoardObjectTypes(aSaveGame, aBoard, aBoard->mLawnMowers, &LawnMower::mMowerType,
			&ModInformation::mNewLawnMowerStartType, &ModInformation::mNewLawnMowerCount, NUM_MOWER_TYPES);
		SyncObjectExtraClassData<LawnMower>(aSaveGame, &aBoard->mLawnMowers,
			gModManager->getLawnMowerExtraClass(), gModManager->getLawnMowerSaves(), ObjectSaveFormat::OBJ1);
		});
}
