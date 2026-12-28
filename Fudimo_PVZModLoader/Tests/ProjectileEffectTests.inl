// 1051 的实参位置与寄存器，直接调用发布版注册的回调，不依赖游戏进程。
#include "ModManager/ProjectileEffectPositions.inl"

namespace ProjectileEffectTests
{
	static Sexy::Image* ball;

	static void Run()
	{
		auto saved = registered;
		InitProjectileEffectPositions();
		CHECK(registered.size() == saved.size() + 5);
		auto shot = (Projectile*)calloc(1, sizeof(Projectile));
		shot->mX = 123; // 本帧碰撞发生在 mX、mY 写回之前。
		shot->mY = 234;
		shot->mPosX = 98.25f;
		shot->mPosY = 301.5f;
		auto image = (Sexy::Image*)calloc(1, sizeof(Sexy::Image));
		image->mNumRows = image->mNumCols = 2;
		for (float z : { 0.0f, -38.25f, 95.5f })
		{
			shot->mPosZ = z;
			auto check = [&](int address, int slot, bool ebp, float x, float y)
			{
				float args[12], expected[12];
				for (int i = 0; i < 12; ++i) args[i] = expected[i] = i + 20.0f;
				expected[0] = x;
				expected[slot] = y;
				Register r = {};
				r.esp = (int)args;
				if (ebp) r.ebp = (int)shot;
				else r.edi = (int)shot;
				registered.at(address)(r);
				CHECK(!memcmp(args, expected, sizeof(args)));
				CHECK(shot->mPosX == 98.25f && shot->mPosY == 301.5f && shot->mPosZ == z && !shot->mDead);
			};

			ball = image;
			image->mWidth = image->mHeight = 62;
			check(0x46D75B, 1, true, 113.75f, 317.0f + z);
			image->mWidth = 80;
			image->mHeight = 50;
			check(0x46D75B, 1, true, 118.25f, 314.0f + z);
			ball = nullptr;
			check(0x46D75B, 1, true, 20, 21 + z);
			check(0x46D042, 1, true, 20, 21 + z);
			check(0x46E0B7, 8, false, 20, 28 + z);
			check(0x46ED9B, 5, false, 20, 25 + z);
			check(0x46E293, 1, false, 20, 21 + z);
		}
		free(image);
		free(shot);
		registered = saved;
		puts("PASS: reflected basketball centers, projectile splats and fire effects at three elevations");
	}
}

int Sexy::Image::GetCelWidth() { return mWidth / mNumCols; }
int Sexy::Image::GetCelHeight() { return mHeight / mNumRows; }
