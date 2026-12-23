#pragma once

class GridItem;

class GridItemHook
{
public:
	static void InitHooks();
	static void Initialize(GridItem* theGridItem);
};
