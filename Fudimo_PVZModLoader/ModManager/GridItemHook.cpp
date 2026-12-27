#include "GridItemHook.h"
#include "ShadowHooks.h"
#include "NewPlantNeedManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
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
	tool->mGridItemType = GRIDITEM_ZEN_TOOL;
	tool->mGridItemState = type;
	tool->mGridX = plant->mPlantCol;
	tool->mGridY = plant->mRow;
	tool->mPosX = (float)plant->mX + 40;
	tool->mPosY = (float)plant->mY + 40;
	tool->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_ABOVE_UI, 0, 0);
	GridItemHook::Initialize(tool);
	if (!tool->mDead) NewPlantNeedManager::InitializeTool(tool, plant);
	return tool->mDead ? nullptr : tool;
}

void GridItem::GridItemInitialize(int theGridX, int theGridY, GridItemType theType)
{
	mGridItemType = theType;
	mGridX = theGridX;
	mGridY = theGridY;
	mPosX = (float)mBoard->GridToPixelX(theGridX, theGridY);
	mPosY = (float)mBoard->GridToPixelY(theGridX, theGridY);
	mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PLANT, theGridY, 800);
	GridItemHook::Initialize(this);
}

void GridItemHook::Initialize(GridItem* aGridItem)
{
	if (aGridItem->mBoard != nullptr)
	{
		gModManager->getGridItemExtraClass().Clear(aGridItem->mBoard->mGridItems, aGridItem);
	}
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
}

void GridItemHook::InitHooks()
{
	HookBegin((LPVOID)0x44E5E0, [](Register& reg) {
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
