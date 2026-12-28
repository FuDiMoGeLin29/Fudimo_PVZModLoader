// 1051 的抛射物用 mPosY + mPosZ 绘制。只修正特效的场地坐标，保留原版的碰撞、
// 伤害、速度和绘制顺序。镜头平移与缩放在绘制队列中统一处理。
static void InitProjectileEffectPositions()
{
	// UpdateLobMotion 在销毁篮球前创建反弹粒子。这里的 mX、mY 还是上一帧的值。
	HookBegin((LPVOID)0x46D75B, [](Register& reg) {
		auto shot = (Projectile*)reg.ebp;
		auto image = Sexy::GetImageById(Sexy::IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL_ID);
		float* position = (float*)reg.esp;
		if (image)
		{
			// 与 Projectile::Draw 矩阵分支的旋转中心一致，支持替换不同大小的贴图。
			position[0] = shot->mPosX + image->GetCelWidth() * 0.5f;
			position[1] = shot->mPosY + image->GetCelHeight() * 0.5f;
		}
		position[1] += shot->mPosZ;
		});

	// CheckForCollision 中僵尸豌豆击中植物的溅射。
	HookBegin((LPVOID)0x46D042, [](Register& reg) {
		((float*)reg.esp)[1] += ((Projectile*)reg.ebp)->mPosZ;
		});
	// DoImpact 先计算通用命中坐标，卷心菜、黄油和西瓜等后续仍使用原版的上一帧坐标。
	HookBegin((LPVOID)0x46E0B7, [](Register& reg) {
		*(float*)(reg.esp + 0x20) += ((Projectile*)reg.edi)->mPosZ;
		}, OriginalCodeLocation_Front);
	// ConvertToFireball 的动画初始位置与后续 AttachmentUpdateAndMove 使用同一高度。
	HookBegin((LPVOID)0x46ED9B, [](Register& reg) {
		*(float*)(reg.esp + 0x14) += ((Projectile*)reg.edi)->mPosZ;
		});
	// DoImpact 中火豌豆命中时的火焰动画。
	HookBegin((LPVOID)0x46E293, [](Register& reg) {
		((float*)reg.esp)[1] += ((Projectile*)reg.edi)->mPosZ;
		});
}
