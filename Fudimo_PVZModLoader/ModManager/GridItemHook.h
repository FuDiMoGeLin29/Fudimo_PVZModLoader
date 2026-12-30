#pragma once

class GridItem;
enum GridItemType;

class GridItemHook
{
public:
	static void InitHooks();
	static bool Begin(GridItem* theGridItem, GridItemType theType, int theGridX, int theGridY);
	static bool Initialize(GridItem* theGridItem);
};
