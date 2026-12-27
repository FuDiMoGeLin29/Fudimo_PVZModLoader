#pragma once

class GridItem;
namespace Sexy { class Graphics; }

namespace ShadowHooks
{
	bool Init();
	void DrawNewGridItem(GridItem* item, Sexy::Graphics* g);
}
