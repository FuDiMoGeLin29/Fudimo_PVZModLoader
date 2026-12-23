#include "GridItemHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewGridItem.h"
#include "../ModInterface/IGridItemEvent.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "ExtraClassSyncFuncs.h"

static INewGridItem* GetNewGridItem(GridItem* theGridItem)
{
	int aType = theGridItem->mGridItemType;
	return aType >= (GRIDITEM_IZOMBIE_BRAIN + 1) ? gModManager->getNewGridItem(aType - (GRIDITEM_IZOMBIE_BRAIN + 1)) : nullptr;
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
		});
	HookBegin((LPVOID)0x44D140, [](Register& reg) {
		GridItem* aGridItem = (GridItem*)reg.edx;
		Sexy::Graphics* aGraphics = (Sexy::Graphics*)reg.ecx;
		if (aGridItem == nullptr || aGraphics == nullptr)
		{
			return;
		}
		INewGridItem* aNewGridItem = GetNewGridItem(aGridItem);
		if (aNewGridItem == nullptr && gModManager->getIGridItemEvents().empty())
		{
			return;
		}
		aGraphics->PushState();
		if (aNewGridItem != nullptr)
		{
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
