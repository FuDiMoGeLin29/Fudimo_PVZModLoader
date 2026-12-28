// Export the same world coordinates as the actual level for the offline terrain renderer.
#define MODLOADOR_EXPORTS
#include "ModManager/MiniGameMap.h"
#include "../../../Mod/TerraceTerrain.inl"
#include <cstdio>
#include <cstdlib>

// This host exports map coordinates only. The virtual camera methods in
// MiniGameMap reference these native functions but must never run them here.
void TodParticleSystem::SystemMove(float, float) { std::abort(); }
void TodParticleSystem::OverrideScale(float) { std::abort(); }

int main()
{
	ExampleHooks::TerraceTerrain terrain;
	LawnMapDefinition def;
	terrain.GetMapDefinition(def);
	MiniGameMap map;
	if (!map.Build(def, BACKGROUND_1_DAY)) return 1;
	printf("%d %d %d %d\n", map.GetWidth(), map.GetHeight(), map.GetColumns(), map.GetRows());
	for (int row = 0; row < map.GetRows(); ++row)
		for (int col = 0; col < map.GetColumns(); ++col)
		{
			MiniGameCell c;
			if (!map.GetCell(col, row, c)) return 1;
			printf("%d %d %d %d %d\n", c.mX, c.mY, c.mRightY, c.mWidth, c.mHeight);
		}
}
