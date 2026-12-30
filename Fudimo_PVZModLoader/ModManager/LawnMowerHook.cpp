#include "EventStages.h"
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

// 显式选型只影响这一次原版初始化。回调中可以另外创建小推车。
struct MowerRequest
{
	LawnMower* mMower;
	LawnMowerType mType;
};
static thread_local MowerRequest gMowerRequest;

void LawnMower::LawnMowerInitialize(int theRow, LawnMowerType theType)
{
	auto previous = gMowerRequest;
	gMowerRequest = { this, theType };
	LawnMowerInitialize(theRow);
	gMowerRequest = previous;
}

void LawnMowerHook::Initialize(LawnMower* aLawnMower)
{
	const auto aNativeType = aLawnMower->mMowerType;
	const int aCount = NUM_MOWER_TYPES + (int)gModManager->getINewLawnMowers().size();
	if (gMowerRequest.mMower == aLawnMower)
	{
		auto type = gMowerRequest.mType;
		if (type >= 0 && type < aCount) aLawnMower->mMowerType = type;
	}
	else BoardEvents::ChooseLawnMower(aLawnMower, aCount);
	if (aLawnMower->mMowerType != aNativeType && aLawnMower->mMowerType < NUM_MOWER_TYPES)
		ApplyMowerDefinition(aLawnMower, GetLawnMowerDefinition(aLawnMower->mMowerType));
	if (EventStages::Dispatch(aLawnMower, { .mStage = LawnMowerEventStage::InitializeAfterType,
		.mRow = aLawnMower->mRow, .mMowerType = aLawnMower->mMowerType })) return;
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
	// 初始、备用以及直接调用初始化的推车都经过同一入口和出口。
	HookBegin((LPVOID)0x458000, [](Register& reg) {
		auto mower = *(LawnMower**)(reg.esp + 4);
		auto board = BoardEvents::gBoard;
		if (board && board->mLawnMowers.DataArrayGetID(mower))
		{
			mower->mApp = board->mApp;
			mower->mBoard = board;
		}
		else board = mower->mBoard;
		if (board) gModManager->getLawnMowerExtraClass().Clear(board->mLawnMowers, mower);
		auto type = gMowerRequest.mMower == mower ? gMowerRequest.mType : (LawnMowerType)-1;
		if (EventStages::Dispatch(mower, { .mStage = LawnMowerEventStage::InitializeBegin, .mRow = reg.eax, .mMowerType = type }))
			reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x4580C5, [](Register& reg) {
		auto mower = (LawnMower*)reg.ebp;
		auto type = gMowerRequest.mMower == mower ? gMowerRequest.mType : mower->mMowerType;
		if (EventStages::Dispatch(mower, { .mStage = LawnMowerEventStage::InitializeAfterPlacement,
			.mRow = mower->mRow, .mMowerType = type }))
		{
			EventStages::gInitializationExit = mower;
			reg.eip = 0x4581CF;
		}
		});
	HookBegin((LPVOID)0x4581CF, [](Register& reg) {
		auto mower = (LawnMower*)reg.ebp;
		if (!EventStages::ConsumeInitializationExit(mower)) Initialize(mower);
		});
	HookBegin((LPVOID)0x458956, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)reg.ebp, { LawnMowerEventStage::UpdateAfterMove }))
			reg.eip = 0x458A6E;
		});
	HookBegin((LPVOID)0x458A4B, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)reg.ebp, { LawnMowerEventStage::UpdateBeforeAnimation }))
			reg.eip = 0x458A6E;
		});
	HookBegin((LPVOID)0x458A80, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)reg.edx, { LawnMowerEventStage::DrawBegin, (Sexy::Graphics*)reg.ecx }))
			reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x458BA8, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)reg.ebx, { LawnMowerEventStage::DrawAfterShadow, (Sexy::Graphics*)reg.esi }))
			reg.eip = 0x458CEF;
		});
	HookBegin((LPVOID)0x458D48, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)reg.edi, { LawnMowerEventStage::DieBeforeReplacement }))
			reg.eip = 0x458D96;
		});
	HookBegin((LPVOID)0x458E7A, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)reg.esi, { LawnMowerEventStage::StartAfterSound }))
			reg.eip = 0x458E9E;
		});
	HookBegin((LPVOID)0x4586E0, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)((int*)reg.esp)[1], { LawnMowerEventStage::UpdateBegin }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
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
		if (EventStages::Dispatch((LawnMower*)reg.ebp, { LawnMowerEventStage::UpdateBeforeCollision }))
		{
			reg.eip = 0x458A6E;
			return;
		}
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
		if (EventStages::Dispatch((LawnMower*)reg.ebp, { LawnMowerEventStage::UpdateBeforeMove }))
		{
			reg.eip = 0x458A6E;
			return;
		}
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
		if (EventStages::Dispatch((LawnMower*)reg.esi, { LawnMowerEventStage::StartBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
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
		if (EventStages::Dispatch((LawnMower*)reg.esi, { LawnMowerEventStage::StartAfterRecord }))
		{
			reg.eip = 0x458E9E;
			return;
		}
		auto aMower = (LawnMower*)reg.esi;
		auto aNew = GetNewLawnMower(aMower);
		if (!aNew || aNew->GetVTableVersion() < 3) return;
		const auto& aDef = GetLawnMowerDefinition(aMower->mMowerType);
		if (auto aAnim = aMower->mApp->ReanimationTryToGet(aMower->mReanimID))
			ObjectAnimation::Play(aAnim, aDef.mStartTrack, aDef.mAnimRate);
		});
	HookBegin((LPVOID)0x458D10, [](Register& reg) {
		if (EventStages::Dispatch((LawnMower*)reg.eax, { LawnMowerEventStage::DieBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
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
