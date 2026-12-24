#pragma once

namespace
{
// 开场和战斗共用同一个绘制变换。开场只临时替换原版横移，不改玩家的镜头。
// 地图右边留出街道，宽度按 1051 的 800 个逻辑像素计算，不依赖窗口分辨率。
constexpr int PreviewStreetWidth = 240;
static_assert(offsetof(CutScene, mSeedChoosing) == 0x2C && offsetof(CutScene, mPlacedZombies) == 0x35);
static_assert(offsetof(ToolTipWidget, mX) == 0x54 && offsetof(ToolTipWidget, mY) == 0x58);
static_assert(offsetof(Sexy::GraphicsState, mScaleX) == 0x10 && offsetof(Sexy::GraphicsState, mClipRect) == 0x20);

struct MapViewTransform
{
	float mScale = 1;
	float mOffsetX = 0, mOffsetY = 0; // 相对 Board 的附加平移，先平移后缩放

	static float FitWidth(const MiniGameMap& map)
	{
		return (std::min)(1.0f, 800.0f / (map.GetWidth() + PreviewStreetWidth));
	}

	static bool IsIntro(Board* b, const MiniGameMap& map)
	{
		return (map.GetWidth() > map.mViewWidth || map.GetHeight() > map.mViewHeight) && b->mApp && b->mApp->mGameScene == SCENE_LEVEL_INTRO && b->mCutScene;
	}

	MapViewTransform(Board* b, const MiniGameMap& map)
	{
		if (!IsIntro(b, map))
		{
			mScale = map.GetZoom();
			if (mScale == 1) return;
			// Graphics 先平移再缩放，将视口原点固定在屏幕上。
			mOffsetX = map.ViewLeft() / mScale - map.mViewX;
			mOffsetY = map.ViewTop() / mScale - map.mViewY;
			return;
		}
		auto scene = b->mCutScene;
		int time = scene->mCutsceneTime - scene->mCrazyDaveTime;
		// 选卡时计时暂停，跳过动画也可能直接到达选卡或开战。
		float p = scene->mSeedChoosing ? 1.0f :
			(std::min)((time - 1500) / 2000.0f, (6000 - time) / 1500.0f);
		if (p <= 0) return;
		p = (std::min)(p, 1.0f);
		// 与 CutScene::CalcPosition 的 CURVE_EASE_IN_OUT 一致，避免回程先向右再向左。
		auto curve = [](float t) { return t * t * (3 - 2 * t); };
		p = curve(curve(p));

		float target = FitWidth(map);
		mScale = target + (1 - target) * (1 - p);
		// 原版从 220（重新选卡时为 0）移至 -380，再从 -380 回到 0。
		// 完全展开后直接对齐草坪左端，兼容跳过开场时 Board 尚未移动的帧。
		int left = (std::max)(0, 800 - map.GetWidth() - PreviewStreetWidth);
		mOffsetX = p * ((p == 1 ? -b->mX : 380) + map.GetCameraX() + left - map.mViewX);
		mOffsetY = p * ((600 / target - map.GetHeight()) * 0.5f - map.mViewY + map.GetCameraY() - b->mY);
	}
};

// 复用原版根据出怪表挑出的对象，包括 Mod 僵尸。只移动预览对象，不改行号、
// 出怪波次、组合关系或原版图层。按原来的前后次序铺满街道。
void LayoutStreetZombies(Board* b, const MiniGameMap& map)
{
	if (!MapViewTransform::IsIntro(b, map) || !b->mCutScene->mPlacedZombies)
	{
		gGame.mStreetReady = false;
		return;
	}
	if (gGame.mStreetReady || !b->mZombies.mBlock) return;
	std::vector<Zombie*> street;
	Zombie* z = nullptr;
	while (b->mZombies.IterateNext(z))
		if (!z->mDead && z->mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
			street.push_back(z);
	if (street.empty()) return;
	std::stable_sort(street.begin(), street.end(), [](Zombie* a, Zombie* b) {
		return a->mRenderOrder < b->mRenderOrder;
	});

	// 纵向特别长的地图仍按宽度缩放，队列避开顶部菜单和下方按钮。
	float height = (std::min)((float)map.GetHeight(), 520 / MapViewTransform::FitWidth(map));
	float middle = map.mViewY + map.GetHeight() * 0.5f - 60;
	float span = (std::max)(0.0f, height - 120);
	int count = (int)street.size();
	for (int i = 0; i < count; ++i)
	{
		z = street[i];
		float fraction = count == 1 ? 0.5f : (float)i / (count - 1);
		int x = map.mViewX + map.GetWidth();
		bool large = z->mZombieType == ZOMBIE_GARGANTUAR || z->mZombieType == ZOMBIE_REDEYE_GARGANTUAR ||
			z->mZombieType == ZOMBIE_ZAMBONI || z->mZombieType == ZOMBIE_BOBSLED;
		z->mPosX = (float)(x + (large ? 0 : count == 1 ? 50 : i % 2 * 90 + (i / 2 % 2) * 12));
		z->mPosY = middle + span * (fraction - 0.5f);
		z->mX = (int)z->mPosX;
		z->mY = (int)z->mPosY;
	}
	gGame.mStreetReady = true;
}

// DrawImage(x,y) 自带缩放。矩形重载、动画三角组和矩阵绘制绕过了
// Graphics::mScaleX/Y，分别在提交前换算一次。其他绘图目标（如缓存）不参与。
thread_local Sexy::Graphics* gMapGraphics = nullptr;

void BeginMapView(Sexy::Graphics* g, const MapViewTransform& view)
{
	g->mTransX += view.mOffsetX;
	g->mTransY += view.mOffsetY;
	if (view.mScale == 1) return;
	g->mScaleX = g->mScaleY = view.mScale;
	g->mScaleOrigX = g->mScaleOrigY = 0;
	gMapGraphics = g;
}

bool IsMapTarget(Sexy::Graphics* g)
{
	return gMapGraphics && g && g->mDestImage == gMapGraphics->mDestImage;
}

template<int Offset>
void __stdcall ScaleMapRect(Register& r)
{
	auto g = (Sexy::Graphics*)r.esi;
	if (!IsMapTarget(g)) return;
	float scale = gMapGraphics->mScaleX;
	// 放大后边框可能超出裁剪区，改用原版分四条边的 FillRect 路径。
	if (Offset == 0x30 && scale > 1)
	{
		r.eip = 0x586E90;
		return;
	}
	auto& rect = *(Sexy::Rect*)(r.esp + Offset);
	// 分别取整两条边，连续绘制的坡面不会漏出一像素的缝。
	int x = (int)std::round(rect.mX * scale), y = (int)std::round(rect.mY * scale);
	rect.mWidth = (int)std::round((rect.mX + rect.mWidth) * scale) - x;
	rect.mHeight = (int)std::round((rect.mY + rect.mHeight) * scale) - y;
	rect.mX = x;
	rect.mY = y;
}

template<int Arg>
void __stdcall ScaleMapMatrix(Register& r)
{
	if (!gMapGraphics) return;
	auto args = (int*)r.esp;
	auto g = (Sexy::Graphics*)(Arg == 1 ? r.esi : args[1]);
	if (!IsMapTarget(g)) return;
	// 原矩阵可能还要用于同一轨道的高亮和附件，不能原地修改。
	static thread_local float matrix[9];
	auto src = (const float*)args[Arg];
	for (int i = 0; i < 6; ++i) matrix[i] = src[i] * gMapGraphics->mScaleX;
	for (int i = 6; i < 9; ++i) matrix[i] = src[i];
	args[Arg] = (int)matrix;
}

template<class Installer>
void InstallMapPreviewHooks(Installer install)
{
	install((LPVOID)0x586D8D, ScaleMapRect<8>);    // FillRect，裁剪前
	install((LPVOID)0x586E6F, ScaleMapRect<0x30>); // DrawRect，越界分支由 FillRect 处理
	install((LPVOID)0x5874EE, ScaleMapRect<8>);    // DrawImageMirror，非镜像分支走 DrawImage
	install((LPVOID)0x58755F, ScaleMapRect<0x18>); // DrawImage(x,y,w,h)
	install((LPVOID)0x5875F3, ScaleMapRect<0x10>); // DrawImage(dst,src)
	install((LPVOID)0x512650, ScaleMapMatrix<1>);  // TodBltMatrix
	install((LPVOID)0x446300, ScaleMapMatrix<2>);  // TodTriangleGroup::AddTriangle

	// Plant::DrawSeedType 和 LawnMower::Draw 都会复制 Graphics，再把其中的倍率
	// 乘进缓存贴图的尺寸和偏移。只在副本中去掉镜头倍率，由最后的矩阵统一缩放。
	// 在反向射手翻转、巨型坚果放大等原版处理之前执行，保留植物自己的变换。
	auto prepareSprite = [](Register& r) {
		auto local = (Sexy::Graphics*)r.edi;
		if (!IsMapTarget(local) || local == gMapGraphics) return;
		local->mScaleX /= gMapGraphics->mScaleX;
		local->mScaleY /= gMapGraphics->mScaleY;
	};
	install((LPVOID)0x4660E8, prepareSprite); // DrawSeedType 刚构造完 aSeedG
	install((LPVOID)0x458CB7, prepareSprite); // 入场和待命的小推车调用 DrawCachedMower 前

	// DrawCachedPlant 有两条路径。预览副本在软件渲染下也要走矩阵分支，
	// 否则原版看到倍率为 1 就直接贴图，跳过镜头缩放。场上植物直接传入的
	// Graphics 仍带有镜头倍率，使用 DrawImage 自带的缩放，避免二次缩放。
	install((LPVOID)0x470056, [](Register& r) {
		if (!gMapGraphics) return;
		auto g = *(Sexy::Graphics**)(r.esp + 0x2C);
		if (!IsMapTarget(g)) return;
		r.esi = (int)g;
		r.eip = g == gMapGraphics ? 0x470081 : 0x4700B2;
	});

	// 泳池推车出入水面时另设了裁剪框。SetClipRect 已加上平移，在与画面求交前缩放。
	install((LPVOID)0x5877C6, [](Register& r) {
		if (gMapGraphics && *(int*)(r.esp + 0x3C) == 0x458C40)
			ScaleMapRect<8>(r);
	});

	// ZombieHitTest 的入参和提示框的坐标都已经减去了控件原点。
	install((LPVOID)0x40E780, [](Register& r) {
		auto args = (int*)r.esp;
		auto b = (Board*)args[1];
		auto map = ActiveMap(b);
		if (!map || !MapViewTransform::IsIntro(b, *map)) return;
		MapViewTransform view(b, *map);
		args[2] = (int)std::round((args[2] + b->mX) / view.mScale - b->mX - view.mOffsetX) + map->GetCameraX();
		args[3] = (int)std::round((args[3] + b->mY) / view.mScale - b->mY - view.mOffsetY) + map->GetCameraY();
	});
	install((LPVOID)0x40F15F, [](Register& r) {
		auto b = (Board*)r.ebp;
		auto map = ActiveMap(b);
		if (!map || !MapViewTransform::IsIntro(b, *map)) return;
		MapViewTransform view(b, *map);
		auto tip = b->mToolTip;
		tip->mX = (int)std::round((tip->mX + b->mX + view.mOffsetX - map->GetCameraX()) * view.mScale) - b->mX;
		tip->mY = (int)std::round((tip->mY + b->mY + view.mOffsetY - map->GetCameraY()) * view.mScale) - b->mY;
	});
}
}
