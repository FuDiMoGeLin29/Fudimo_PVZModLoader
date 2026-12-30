#include "EventStages.h"
#include "ExtendedState.h"
#include "ReanimationHook.h"
#include "../PatchFunction.h"
#include "ModLoaderLogger.h"
#include "NewEffectManager.h"
#include "SeedBankPages.h"
#include "MiniGameManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../ModInterface/INewReanimation.h"
#include "FudimoIExtraClass.h"
#include "../ModInterface/IReanimationEvent.h"
#include "../ModInterface/IReanimationSave.h"
#include "ReanimationSave.h"
#include "BoardSave.h"
#include "FieldTypeSave.h"
#include "NewAttachmentManager.h"
#include "ModInformation.h"
#include <vector>

constexpr int VTABLE_WITH_REANIMATION_DRAW_CALLBACKS = 1;
constexpr int VTABLE_WITH_REANIMATION_EVENT_DRAW_CALLBACKS = 1;
static std::vector<ObjectTypeRange> gReanimationTypes;
static ReanimationSave::MissingTracks gMissingAnimations;
static ReanimationSave::PendingReads gPendingAnimationReads;
static_assert(sizeof(ReanimatorDefinition) == 0x10 && offsetof(Reanimation, mDefinition) == 0xC);
static_assert(offsetof(SaveGameContext, mFailed) == 0x20);

static void LoadReanimationDefinition(int theType)
{
	ReanimatorEnsureDefinitionLoaded((ReanimationType)theType, true);
}

// 1051 在 mImage 中混存从 1 开始的图集编号和 Image*。启用 4GB 后，
// 地址最高位可能为 1，创建图集和解码时必须按无符号值比较。
static void FixReanimAtlasImageChecks()
{
	struct ImageCheck
	{
		DWORD mAddress;
		BYTE mOriginal;
		BYTE mUnsigned;
		BYTE mOffset;
	};
	constexpr ImageCheck aChecks[] = {
		{ 0x4707D3, 0x7C, 0x72, 0x37 },  // ReanimAtlasCreate     jl  -> jb
		{ 0x472682, 0x7E, 0x76, 0x06 },  // DrawTrack             jle -> jbe
		{ 0x472BE2, 0x7F, 0x77, 0x0E },  // GetCurrentTrackImage  jg  -> ja
		{ 0x472C9F, 0x7F, 0x77, 0x0E }   // GetTrackMatrix        jg  -> ja
	};

	for (const auto& aCheck : aChecks)
	{
		const DWORD aAddress = aCheck.mAddress;
		const BYTE aJump = ReadMemoryType<BYTE>(aAddress);
		if (aJump == aCheck.mUnsigned)
			continue;
		// 只替换原版 cmp ..., 1000 后的条件跳转，保留其他补丁已改写的代码。
		if (aJump != aCheck.mOriginal || ReadMemoryType<DWORD>(aAddress - 4) != 1000 ||
			ReadMemoryType<BYTE>(aAddress + 1) != aCheck.mOffset)
		{
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING,
				"ReanimAtlas: unexpected image check at 0x%08lX, skipped", aAddress);
			continue;
		}
		WriteMemoryType(aAddress, aCheck.mUnsigned);
		FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<const void*>(aAddress), 1);
	}
}

void ReanimationHook::InitHooks()
{
	static auto ClearExtra = [](Reanimation* animation) {
		if (animation && animation->mReanimationHolder)
			gModManager->getReanimationExtraClass().Clear(animation->mReanimationHolder->mReanimations, animation);
	};
	HookBegin((LPVOID)0x471A60, [](Register& reg) {
		ClearExtra((Reanimation*)reg.edi);
		if (EventStages::TakeAnimationInitialization((Reanimation*)reg.edi, { .mStage = ReanimationEventStage::InitializeBegin,
			.mReanimationType = (ReanimationType)reg.esi, .mX = *(float*)(reg.esp + 4), .mY = *(float*)(reg.esp + 8) }))
			reg.eip = Asm_Ret(8);
		});
	HookBegin((LPVOID)0x471B00, [](Register& reg) {
		// 1051 大量内联按类型加载的部分，直接以定义调用本重载。仅显式重载转发时已通知过。
		if (*(int*)reg.esp == 0x471A8B) return;
		auto aReanim = *(Reanimation**)(reg.esp + 4);
		ClearExtra(aReanim);
		if (EventStages::TakeAnimationInitialization(aReanim, { .mStage = ReanimationEventStage::InitializeBegin,
			.mReanimationType = aReanim->mReanimationType, .mX = *(float*)(reg.esp + 8), .mY = *(float*)(reg.esp + 12),
			.mDefinition = (ReanimatorDefinition*)reg.eax }))
			reg.eip = Asm_Ret(12);
		});
	// 定义及图集已就绪，尚未分配轨道。两种入口从这里共用同一条初始化路径。
	HookBegin((LPVOID)0x471B12, [](Register& reg) {
		auto aReanim = (Reanimation*)reg.ebp;
		if (EventStages::TakeAnimationInitialization(aReanim, { .mStage = ReanimationEventStage::InitializeAfterLoad,
			.mReanimationType = aReanim->mReanimationType, .mX = *(float*)(reg.esp + 0x18),
			.mY = *(float*)(reg.esp + 0x1C), .mDefinition = (ReanimatorDefinition*)reg.esi }))
		{
			EventStages::gInitializationExit = aReanim;
			reg.eip = 0x471BA0;
		}
		});
	// 动画计时后浮点栈还保留一个数，使用原版空轨道路径弹出。轨道内则已弹出。
	HookBegin((LPVOID)0x471D36, [](Register& reg) {
		if (EventStages::Dispatch((Reanimation*)reg.esi, { ReanimationEventStage::UpdateAfterTime }))
			reg.eip = 0x471E3B;
		});
	HookBegin((LPVOID)0x471DFD, [](Register& reg) {
		if (EventStages::Dispatch((Reanimation*)reg.esi, { .mStage = ReanimationEventStage::UpdateBeforeAttachment, .mTrackIndex = reg.ebp }))
			reg.eip = 0x471E33;
		});
	HookBegin((LPVOID)0x472E8F, [](Register& reg) {
		if (EventStages::Dispatch((Reanimation*)reg.ebx, { .mStage = ReanimationEventStage::DrawBeforeTrack, .mGraphics = *(Sexy::Graphics**)(reg.ebp + 8),
			.mRenderGroup = *(int*)(reg.ebp + 12), .mTrackIndex = *(int*)(reg.esp + 0x14) }))
			reg.eip = 0x472F0B;
		});
	HookBegin((LPVOID)0x472EB3, [](Register& reg) {
		if (EventStages::Dispatch((Reanimation*)reg.ebx, { .mStage = ReanimationEventStage::DrawBeforeAttachment, .mGraphics = *(Sexy::Graphics**)(reg.ebp + 8),
			.mRenderGroup = *(int*)(reg.ebp + 12), .mTrackIndex = *(int*)(reg.esp + 0x14) }))
			reg.eip = 0x472F18;
		});
	HookBegin((LPVOID)0x4733F0, [](Register& reg) {
		if (EventStages::TakeAnimationDeath((Reanimation*)reg.ecx))
			reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x473403, [](Register& reg) {
		if (EventStages::Dispatch((Reanimation*)reg.edi, { ReanimationEventStage::DieAfterMark }))
			reg.eip = 0x47346B;
		});
	FixReanimAtlasImageChecks();

	auto ReanimationInitialize = [](Register& reg) {
		auto aReanim = (Reanimation*)reg.ebp;
		if (EventStages::ConsumeInitializationExit(aReanim)) return;
		if (EventStages::TakeAnimationInitialization(aReanim, { .mStage = ReanimationEventStage::InitializeAfterTracks,
			.mReanimationType = aReanim->mReanimationType, .mX = *(float*)(reg.esp + 0x18),
			.mY = *(float*)(reg.esp + 0x1C), .mDefinition = aReanim->mDefinition })) return;
		auto& aINewReanims = gModManager->getINewReanimations();
		auto& aIReanimEvents = gModManager->getIReanimationEvents();
		if (aReanim->mReanimationType >= NUM_REANIMS &&
			(size_t)(aReanim->mReanimationType - NUM_REANIMS) < aINewReanims.size())
		{
			aINewReanims[aReanim->mReanimationType - NUM_REANIMS]->Initialize(aReanim, gModManager->getIExtraClass());
		}
		for (size_t i = 0; i < aIReanimEvents.size(); i++)
		{
			if (aIReanimEvents[i]->getReanimationType() == (int)aReanim->mReanimationType)
			{
				aIReanimEvents[i]->Initialize(aReanim, gModManager->getIExtraClass());
			}
		}
		};
	HookBegin((LPVOID)0x00471BA0, ReanimationInitialize);
	HookBegin((LPVOID)0x00471BAE, ReanimationInitialize);
	HookBegin((LPVOID)0x471BC0, [](Register& reg) {
		if (EventStages::Dispatch((Reanimation*)reg.ecx, { ReanimationEventStage::UpdateBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Reanimation* aReanim = (Reanimation*)reg.ecx;
		auto& aINewReanims = gModManager->getINewReanimations();
		auto& aIReanimEvents = gModManager->getIReanimationEvents();
		if (aReanim->mReanimationType >= NUM_REANIMS &&
			(size_t)(aReanim->mReanimationType - NUM_REANIMS) < aINewReanims.size())
		{
			aINewReanims[aReanim->mReanimationType - NUM_REANIMS]->Update(aReanim, gModManager->getIExtraClass());
		}
		for (size_t i = 0; i < aIReanimEvents.size(); i++)
		{
			if (aIReanimEvents[i]->getReanimationType() == (int)aReanim->mReanimationType)
			{
				aIReanimEvents[i]->Update(aReanim, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x472E40, [](Register& reg) {
		if (EventStages::Dispatch((Reanimation*)reg.ecx, { ReanimationEventStage::DrawBegin, ((Sexy::Graphics**)reg.esp)[1], ((int*)reg.esp)[2] }))
		{
			reg.eip = Asm_Ret(8);
			return;
		}
		Reanimation* aReanim = (Reanimation*)reg.ecx;
		if (aReanim == nullptr)
		{
			return;
		}
		auto& aINewReanims = gModManager->getINewReanimations();
		auto& aIReanimEvents = gModManager->getIReanimationEvents();
		if (aINewReanims.empty() && aIReanimEvents.empty())
		{
			return;
		}

		int aType = (int)aReanim->mReanimationType;
		bool aIsNewReanimation = aType >= NUM_REANIMS &&
			(size_t)(aType - NUM_REANIMS) < aINewReanims.size();
		bool aHasEvent = false;
		for (size_t i = 0; i < aIReanimEvents.size(); i++)
		{
			if (aIReanimEvents[i]->getReanimationType() == aType)
			{
				aHasEvent = true;
				break;
			}
		}
		if (!aIsNewReanimation && !aHasEvent)
		{
			return;
		}

		ColorOverrider aColorOverride;
		aColorOverride.mColorOverride = aReanim->mColorOverride;
		aColorOverride.mExtraAdditiveColor = aReanim->mExtraAdditiveColor;
		aColorOverride.mEnableExtraAdditiveDraw = aReanim->mEnableExtraAdditiveDraw;
		aColorOverride.mExtraOverlayColor = aReanim->mExtraOverlayColor;
		aColorOverride.mEnableExtraOverlayDraw = aReanim->mEnableExtraOverlayDraw;
		aColorOverride.mFilterEffect = aReanim->mFilterEffect;

		if (aIsNewReanimation)
		{
			INewReanimation* aNewReanimation = aINewReanims[aType - NUM_REANIMS];
			if (aNewReanimation->GetVTableVersion() >= VTABLE_WITH_REANIMATION_DRAW_CALLBACKS)
			{
				aNewReanimation->OverrideColor(aReanim, gModManager->getIExtraClass(), aColorOverride);
				aNewReanimation->OverrideMatrix(aReanim, gModManager->getIExtraClass(), aReanim->mOverlayMatrix);
			}
		}
		for (size_t i = 0; i < aIReanimEvents.size(); i++)
		{
			if (aIReanimEvents[i]->getReanimationType() == aType &&
				aIReanimEvents[i]->GetVTableVersion() >= VTABLE_WITH_REANIMATION_EVENT_DRAW_CALLBACKS)
			{
				aIReanimEvents[i]->OverrideColor(aReanim, gModManager->getIExtraClass(), aColorOverride);
				aIReanimEvents[i]->OverrideMatrix(aReanim, gModManager->getIExtraClass(), aReanim->mOverlayMatrix);
			}
		}

		aReanim->mColorOverride = aColorOverride.mColorOverride;
		aReanim->mExtraAdditiveColor = aColorOverride.mExtraAdditiveColor;
		aReanim->mEnableExtraAdditiveDraw = aColorOverride.mEnableExtraAdditiveDraw;
		aReanim->mExtraOverlayColor = aColorOverride.mExtraOverlayColor;
		aReanim->mEnableExtraOverlayDraw = aColorOverride.mEnableExtraOverlayDraw;
		aReanim->mFilterEffect = aColorOverride.mFilterEffect;
		});
	//存档入口必须配套，避免只改变写入格式而未安装读档换算。
	auto InstallSaveHook = [](LPVOID theAddress, HookCallBack theCallback) {
		if (HookBegin(theAddress, theCallback) != ErrorOk)
		{
			MessageBoxA(nullptr, "存读档接口初始化失败，请检查游戏版本和其他 Mod。", "Fudimo", MB_ICONERROR);
			exit(1);
		}
	};

	//在原版覆盖 Board 和动画数组之前识别存档。失败时直接返回 SyncBoard 的公共尾部。
	InstallSaveHook((LPVOID)0x4819DA, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSave = (SaveGameContext*)reg.ebx;
		gPendingAnimationReads.clear();
		if (!BoardTypeSave::SyncTypes(aSave, aBoard) || !FieldTypeSave::Sync(aSave, aBoard))
		{
			aSave->mFailed = true;
			reg.eip = 0x481C95;
			return;
		}
		MiniGameManager::SyncGame(aSave, aBoard);
		auto& aAnimations = aBoard->mApp->mEffectSystem->mReanimationHolder->mReanimations;
		if (!SeedBankPages::Sync(aSave, aBoard) || !BoardSave::Sync(aSave, aBoard) ||
			!ReanimationSave::SyncTypes(aSave, aAnimations, gReanimationParamArray,
			*(ReanimatorDefinition**)0x6A9EE8, LoadReanimationDefinition, gReanimationTypes, &gMissingAnimations))
		{
			aSave->mFailed = true;
			reg.eip = 0x481C95;
		}
		});
	//卡槽、鼠标和挑战数据均已读入，所有模式都只在这里换算一次。
	InstallSaveHook((LPVOID)0x481C44, [](Register& reg) {
		auto aSave = (SaveGameContext*)reg.ebx;
		BoardTypeSave::RestoreBackground(aSave, (Board*)reg.ebp);
		BoardTypeSave::RestoreCards(aSave, (Board*)reg.ebp);
		FieldTypeSave::Restore(aSave, (Board*)reg.ebp);
		});
	//原版 LawnSaveGame 没有检查 SyncBoard 的失败标记，不能把失败的缓冲区写回磁盘。
	InstallSaveHook((LPVOID)0x48213F, [](Register& reg) {
		auto aSave = (SaveGameContext*)(reg.esp + 0x18);
		if (aSave->mFailed)
		{
			reg.ecx = (int)aSave;
			reg.eip = 0x482155;
			OutputDebugStringA("Fudimo: failed to serialize board, save file unchanged.\n");
		}
		});
	//先换算动画类型，等原版读到定义编号时再换算一次，避免改写共享的动画定义。
	InstallSaveHook((LPVOID)0x481ABA, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSaveGame = (SaveGameContext*)reg.ebx;
		auto& aReanimations = aBoard->mApp->mEffectSystem->mReanimationHolder->mReanimations;
		if (aSaveGame->mReading) ReanimationSave::MarkRemoved(aReanimations, gMissingAnimations);
		SyncBoardObjectTypes(aSaveGame, aBoard, aReanimations, &Reanimation::mReanimationType,
			&ModInformation::mNewReanimationStartType, &ModInformation::mNewReanimationCount, NUM_REANIMS, &gReanimationTypes);
		SyncObjectExtraClassData<Reanimation>(aSaveGame, &aReanimations,
			gModManager->getReanimationExtraClass(), gModManager->getReanimationSaves(), ObjectSaveFormat::Original,
			&gPendingAnimationReads);
		});
	// 1051 SyncReanimation 调用 SyncReanimationDef 的位置。写档仍由原版负责。
	InstallSaveHook((LPVOID)0x481902, [](Register& reg) {
		auto* aSave = (SaveGameContext*)reg.ebx;
		if (!aSave->mReading) return;
		auto* aItem = (DataArray<Reanimation>::DataArrayItem*)reg.ebp;
		ReanimationSave::ReadDefinition(aSave, &aItem->mItem,
			*(ReanimatorDefinition**)0x6A9EE8, gReanimationParamArraySize, LoadReanimationDefinition, gReanimationTypes, gMissingAnimations, aItem->mID);
		reg.eip = 0x481907;
		});
	// 读档尾部：所有动画、轨道和覆盖贴图已恢复，并且原版已经检查存档结束标记。
	InstallSaveHook((LPVOID)0x481C95, [](Register& reg) {
		auto* aSave = (SaveGameContext*)reg.ebx;
		if (!aSave->mReading) return;
		auto* aBoard = (Board*)reg.ebp;
		auto& aAnimations = aBoard->mApp->mEffectSystem->mReanimationHolder->mReanimations;
		if (HasWarning::Cancelled()) aSave->mFailed = true;
		if (!aSave->mFailed) ExtendedState::Restore(aBoard, ExtendedState::Phase::Effects);
		ReanimationSave::FinishRead(aSave, aAnimations, gPendingAnimationReads);
		if (aSave->mFailed) ExtendedState::Begin(nullptr);
		if (!aSave->mFailed) NewAttachmentManager::AfterLoad(aBoard->mApp->mEffectSystem);
		if (!aSave->mFailed) NewEffectManager::AfterLoad(aBoard->mApp->mEffectSystem);
		});
}
