#include "ReanimationHook.h"
#include "MiniGameManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../ModInterface/INewReanimation.h"
#include "FudimoIExtraClass.h"
#include "../ModInterface/IReanimationEvent.h"
#include "../ModInterface/IReanimationSave.h"
#include "ReanimationSave.h"
#include "ModInformation.h"
#include <vector>

constexpr int VTABLE_WITH_REANIMATION_DRAW_CALLBACKS = 1;
constexpr int VTABLE_WITH_REANIMATION_EVENT_DRAW_CALLBACKS = 1;
static std::vector<ObjectTypeRange> gReanimationTypes;
static ReanimationSave::MissingTracks gMissingAnimations;
static ReanimationSave::PendingReads gPendingAnimationReads;
static bool gTypeLoadFailed = false;
static_assert(sizeof(ReanimatorDefinition) == 0x10 && offsetof(Reanimation, mDefinition) == 0xC);
static_assert(offsetof(SaveGameContext, mFailed) == 0x20);

static void LoadReanimationDefinition(int theType)
{
	uintptr_t func = 0x4735E0;
	_asm
	{
		push 1
		push theType
		call func
		add esp, 8
	}
}

static void ShowTypeLoadError(LawnApp* theApp)
{
	if (!HasWarning::Cancelled()) MessageBoxA(nullptr, "无法恢复场地存档，请检查新增类型和 Mod 版本。原存档已保留。", "Fudimo", MB_ICONWARNING);
	uintptr_t func = 0x44F8E0;
	_asm
	{
		mov ecx, theApp
		call func
	}
}

void ReanimationHook::InitHooks()
{
	auto ReanimationInitialize = [](Register& reg) {
		Reanimation* aReanim = (Reanimation*)reg.ebp;
		if (aReanim->mReanimationHolder != nullptr)
		{
			gModManager->getReanimationExtraClass().Clear(aReanim->mReanimationHolder->mReanimations, aReanim);
		}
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
		gTypeLoadFailed = false;
		gPendingAnimationReads.clear();
		if (!BoardTypeSave::SyncTypes(aSave, aBoard))
		{
			aSave->mFailed = true;
			gTypeLoadFailed = aSave->mReading;
			reg.eip = 0x481C95;
			return;
		}
		MiniGameManager::SyncGame(aSave, aBoard);
		auto& aAnimations = aBoard->mApp->mEffectSystem->mReanimationHolder->mReanimations;
		if (aSave->mFailed || !ReanimationSave::SyncTypes(aSave, aAnimations, gReanimationParamArray,
			*(ReanimatorDefinition**)0x6A9EE8, LoadReanimationDefinition, gReanimationTypes, &gMissingAnimations))
		{
			aSave->mFailed = true;
			gTypeLoadFailed = aSave->mReading;
			reg.eip = 0x481C95;
		}
		});
	//卡槽、鼠标和挑战数据均已读入，所有模式都只在这里换算一次。
	InstallSaveHook((LPVOID)0x481C44, [](Register& reg) {
		auto aSave = (SaveGameContext*)reg.ebx;
		BoardTypeSave::RestoreBackground(aSave, (Board*)reg.ebp);
		BoardTypeSave::RestoreCards(aSave, (Board*)reg.ebp);
		if (aSave->mReading && aSave->mFailed) gTypeLoadFailed = true;
		});
	//PreNewGame 在读档失败后会直接擦除文件。普通场地也可能依赖被移除的新增类型。
	InstallSaveHook((LPVOID)0x44F593, [](Register& reg) {
		LawnApp* aApp = (LawnApp*)reg.esi;
		bool aFailed = gTypeLoadFailed;
		gTypeLoadFailed = false;
		if (MiniGameManager::HandleLoadError(aApp)) reg.eip = 0x44F5DE;
		else if (aFailed)
		{
			ShowTypeLoadError(aApp);
			reg.eip = 0x44F5DE;
		}
		HasWarning::Reset();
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
		ReanimationSave::FinishRead(aSave, aAnimations, gPendingAnimationReads);
		if (aSave->mFailed) gTypeLoadFailed = true;
		});
}
