#include "EventStages.h"
#include "GridItemHook.h"
#include "ShadowHooks.h"
#include "NewPlantNeedManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../PVZ/SexyAppFramework/Common.h"
#include "../ModInterface/INewGridItem.h"
#include "../ModInterface/IGridItemEvent.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "ExtraClassSyncFuncs.h"
#include "ObjectAnimation.h"

static INewGridItem* GetNewGridItem(GridItem* theGridItem)
{
	int aType = theGridItem->mGridItemType;
	return aType >= (GRIDITEM_IZOMBIE_BRAIN + 1) ? gModManager->getNewGridItem(aType - (GRIDITEM_IZOMBIE_BRAIN + 1)) : nullptr;
}

GridItem* ZenGarden::UseZenTool(Plant* plant, GridItemState type)
{
	if (!NewPlantNeedManager::CanUse(this, plant, type) || plant->mDead ||
		mBoard->GetZenToolAt(plant->mPlantCol, plant->mRow)) return nullptr;
	auto tool = mBoard->mGridItems.DataArrayAlloc();
	if (!tool) return nullptr;
	if (GridItemHook::Begin(tool, GRIDITEM_ZEN_TOOL, plant->mPlantCol, plant->mRow)) return tool;
	tool->mGridItemType = GRIDITEM_ZEN_TOOL;
	tool->mGridItemState = type;
	tool->mGridX = plant->mPlantCol;
	tool->mGridY = plant->mRow;
	tool->mPosX = (float)plant->mX + 40;
	tool->mPosY = (float)plant->mY + 40;
	tool->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_ABOVE_UI, 0, 0);
	if (!GridItemHook::Initialize(tool) && !tool->mDead) NewPlantNeedManager::InitializeTool(tool, plant);
	return tool->mDead ? nullptr : tool;
}

void GridItem::GridItemInitialize(int theGridX, int theGridY, GridItemType theType)
{
	if (GridItemHook::Begin(this, theType, theGridX, theGridY)) return;
	mGridItemType = theType;
	mGridX = theGridX;
	mGridY = theGridY;
	mPosX = (float)mBoard->GridToPixelX(theGridX, theGridY);
	mPosY = (float)mBoard->GridToPixelY(theGridX, theGridY);
	mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PLANT, theGridY, 800);
	if (theType == GRIDITEM_GRAVESTONE)
	{
		mGridItemCounter = -Sexy::Rand(50);
		mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, theGridY, GRAVESTONE_LAYER_STONES);
	}
	GridItemHook::Initialize(this);
}

bool GridItemHook::Begin(GridItem* item, GridItemType type, int x, int y)
{
	if (item->mBoard)
		gModManager->getGridItemExtraClass().Clear(item->mBoard->mGridItems, item);
	return EventStages::Dispatch(item, { .mStage = GridItemEventStage::InitializeBegin,
		.mGridItemType = type, .mGridX = x, .mGridY = y });
}

bool GridItemHook::Initialize(GridItem* aGridItem)
{
	if (EventStages::Dispatch(aGridItem, { .mStage = GridItemEventStage::InitializeAfterPlacement,
		.mGridItemType = aGridItem->mGridItemType, .mGridX = aGridItem->mGridX, .mGridY = aGridItem->mGridY })) return true;
	INewGridItem* aNewGridItem = GetNewGridItem(aGridItem);
	if (aNewGridItem != nullptr)
	{
		if (aNewGridItem->GetVTableVersion() >= 3)
		{
			const auto& aDef = GetGridItemDefinition(aGridItem->mGridItemType);
			aGridItem->mGridItemState = aDef.mState;
			aGridItem->mGridItemCounter = aDef.mLifeTime;
			aGridItem->mPosX += aDef.mOffsetX;
			aGridItem->mPosY += aDef.mOffsetY;
			aGridItem->mRenderOrder = Board::MakeRenderOrder(aDef.mRenderLayer, aGridItem->mGridY, aDef.mLayerOffset);
			// 原版 GridItem 会更新、绘制并释放 mGridItemReanimID。
			auto aAnim = ObjectAnimation::Create(aGridItem->mApp, aDef.mReanimationType,
				aGridItem->mPosX, aGridItem->mPosY, aGridItem->mRenderOrder);
			if (aAnim)
			{
				ObjectAnimation::Play(aAnim, aDef.mAnimTrack, aDef.mAnimRate);
				aAnim->OverrideScale(aDef.mScale, aDef.mScale);
				aGridItem->mGridItemReanimID = aGridItem->mApp->ReanimationGetID(aAnim);
			}
		}
		aNewGridItem->Initialize(aGridItem, gModManager->getIExtraClass());
	}
	for (IGridItemEvent* aEvent : gModManager->getIGridItemEvents())
	{
		int aType = aEvent->getGridItemType();
		if (aType < 0 || aType == aGridItem->mGridItemType)
		{
			aEvent->Initialize(aGridItem, gModManager->getIExtraClass());
		}
	}
	return false;
}

void GridItemHook::InitHooks()
{
	// 原版的梯子和坑洞函数在分配后才知道对象地址。保留分配结果供调用方使用。
	static auto BeginItem = [](Register& reg, GridItemType type, int exit) {
		auto item = (GridItem*)reg.eax;
		if (Begin(item, type, *(int*)(reg.esp + 8), reg.edi))
		{
			EventStages::gInitializationExit = item;
			reg.eip = exit;
		}
	};
	auto FinishItem = [](Register& reg) {
		auto item = (GridItem*)reg.eax;
		if (!EventStages::ConsumeInitializationExit(item)) Initialize(item);
	};
	HookBegin((LPVOID)0x408F4E, [](Register& reg) { BeginItem(reg, GRIDITEM_LADDER, 0x408F70); });
	HookBegin((LPVOID)0x408F70, FinishItem);
	HookBegin((LPVOID)0x408F8E, [](Register& reg) { BeginItem(reg, GRIDITEM_CRATER, 0x408FB0); });
	HookBegin((LPVOID)0x408FB0, FinishItem);
	HookBegin((LPVOID)0x409006, [](Register& reg) {
		if (Begin((GridItem*)reg.eax, GRIDITEM_GRAVESTONE, reg.edi, reg.ebx))
		{
			// 已经分配的墓碑仍占用本次生成名额，否则原版会一直重试。
			++*(int*)(reg.esp + 0x14);
			reg.eip = 0x409039;
		}
		});
	HookBegin((LPVOID)0x409033, [](Register& reg) {
		Initialize((GridItem*)reg.esi);
		}, OriginalCodeLocation_Front);

	HookBegin((LPVOID)0x44E614, [](Register& reg) {
		if (EventStages::Dispatch((GridItem*)reg.edi, { GridItemEventStage::UpdateAfterAnimation }))
			reg.eip = 0x44E691;
		});
	HookBegin((LPVOID)0x44E63D, [](Register& reg) {
		if (EventStages::Dispatch((GridItem*)reg.edi, { GridItemEventStage::UpdateAfterParticles }))
			reg.eip = 0x44E691;
		});
	HookBegin((LPVOID)0x44D192, [](Register& reg) {
		if (EventStages::Dispatch((GridItem*)reg.edi, { GridItemEventStage::DrawAfterAnimation, (Sexy::Graphics*)reg.ebx }))
			reg.eip = 0x44D1BC;
		});
	HookBegin((LPVOID)0x44D03A, [](Register& reg) {
		if (EventStages::Dispatch((GridItem*)reg.esi, { GridItemEventStage::DieAfterAnimation }))
			reg.eip = 0x44D06A;
		});
	HookBegin((LPVOID)0x44E5E0, [](Register& reg) {
		if (EventStages::Dispatch((GridItem*)reg.eax, { GridItemEventStage::UpdateBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		GridItem* aGridItem = (GridItem*)reg.eax;
		if (aGridItem == nullptr)
		{
			return;
		}
		INewGridItem* aNewGridItem = GetNewGridItem(aGridItem);
		if (aNewGridItem != nullptr)
		{
			aNewGridItem->Update(aGridItem, gModManager->getIExtraClass());
		}
		for (IGridItemEvent* aEvent : gModManager->getIGridItemEvents())
		{
			int aType = aEvent->getGridItemType();
			if (aType < 0 || aType == aGridItem->mGridItemType)
			{
				aEvent->Update(aGridItem, gModManager->getIExtraClass());
			}
		}
		if (aNewGridItem && aNewGridItem->GetVTableVersion() >= 3 && !aGridItem->mDead &&
			GetGridItemDefinition(aGridItem->mGridItemType).mLifeTime > 0 && --aGridItem->mGridItemCounter <= 0)
			aGridItem->GridItemDie();
		if (aGridItem->mDead) reg.eip = Asm_Ret();
		});
	HookBegin((LPVOID)0x44D140, [](Register& reg) {
		if (EventStages::Dispatch((GridItem*)reg.edx, { GridItemEventStage::DrawBegin, (Sexy::Graphics*)reg.ecx }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		GridItem* aGridItem = (GridItem*)reg.edx;
		Sexy::Graphics* aGraphics = (Sexy::Graphics*)reg.ecx;
		if (aGridItem == nullptr || aGraphics == nullptr)
		{
			return;
		}
		INewGridItem* aNewGridItem = GetNewGridItem(aGridItem);
		if (aGridItem->mGridItemType == GRIDITEM_ZEN_TOOL && !aGridItem->mDead)
			NewPlantNeedManager::DrawTool(aGridItem, aGraphics);
		if (aNewGridItem == nullptr && gModManager->getIGridItemEvents().empty())
		{
			return;
		}
		aGraphics->PushState();
		if (aNewGridItem != nullptr)
		{
			ShadowHooks::DrawNewGridItem(aGridItem, aGraphics);
			aNewGridItem->Draw(aGridItem, gModManager->getIExtraClass(), aGraphics);
		}
		for (IGridItemEvent* aEvent : gModManager->getIGridItemEvents())
		{
			int aType = aEvent->getGridItemType();
			if (aType < 0 || aType == aGridItem->mGridItemType)
			{
				aEvent->Draw(aGridItem, gModManager->getIExtraClass(), aGraphics);
			}
		}
		aGraphics->PopState();
		});
	HookBegin((LPVOID)0x44D000, [](Register& reg) {
		if (EventStages::Dispatch((GridItem*)reg.esi, { GridItemEventStage::DieBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		GridItem* aGridItem = (GridItem*)reg.esi;
		if (aGridItem == nullptr)
		{
			return;
		}
		INewGridItem* aNewGridItem = GetNewGridItem(aGridItem);
		if (aNewGridItem != nullptr)
		{
			aNewGridItem->Die(aGridItem, gModManager->getIExtraClass());
		}
		for (IGridItemEvent* aEvent : gModManager->getIGridItemEvents())
		{
			int aType = aEvent->getGridItemType();
			if (aType < 0 || aType == aGridItem->mGridItemType)
			{
				aEvent->Die(aGridItem, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x481A4F, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSaveGame = (SaveGameContext*)reg.ebx;
		SyncBoardObjectTypes(aSaveGame, aBoard, aBoard->mGridItems, &GridItem::mGridItemType,
			&ModInformation::mNewGridItemStartType, &ModInformation::mNewGridItemCount, (GRIDITEM_IZOMBIE_BRAIN + 1));
		SyncObjectExtraClassData<GridItem>(aSaveGame, &aBoard->mGridItems,
			gModManager->getGridItemExtraClass(), gModManager->getGridItemSaves(), ObjectSaveFormat::OBJ1);
		});
}
