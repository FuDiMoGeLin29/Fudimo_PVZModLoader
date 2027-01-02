#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/ColorOverrider.h"

class IExtraClass;
class Projectile;
class ProjectileDefinition;
class Zombie;
namespace Sexy {
	class Graphics;
	class Image;
}

/// <summary>
/// 定义新增子弹的数据和运行时行为。
/// </summary>
/// <remarks>
/// 通过 IObjectRegistry::RegisterNewProjectile 注册，每个接口实例对应一种类型。为兼容已有 Mod，此接口与 IProjectileEvent 各自独立。
/// </remarks>
class INewProjectile : public ModInterface {
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 4;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 4。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 提供新增子弹的定义表数据。
	/// </summary>
	/// <returns>用于建表的 ProjectileDefinition，包含伤害等参数。</returns>
	virtual ProjectileDefinition GetProjectileDef() = 0;
	/// <summary>
	/// 为当前子弹选择绘制贴图。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <returns>本次绘制使用的有效图片，使用期间由 Mod 或资源管理器持有。</returns>
	virtual Sexy::Image* GetProjectileImage(Projectile* theProjectile, IExtraClass* theIExtraClass) = 0;
	/// <summary>
	/// 在子弹初始化时设置实例状态。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Initialize(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 绘制前调整子弹的颜色、叠加效果和滤镜。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theColorOverride">用于设置颜色、叠加色等绘制选项的对象。</param>
	virtual void OverrideColor(Projectile* theProjectile, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {}
	/// <summary>
	/// 在子弹更新时处理本帧逻辑。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在子弹更新弹道时处理运动逻辑。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void UpdateMotion(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在子弹自身贴图绘制完成后追加绘制。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(Projectile* theProjectile, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	/// <summary>
	/// 调整当前子弹贴图的缩放和水平翻转。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theScale">可读写的缩放倍数。</param>
	/// <param name="theMirror">可读写的水平翻转标志。</param>
	virtual void OverrideScaleAndMirror(Projectile* theProjectile, IExtraClass* theIExtraClass,float& theScale, bool& theMirror) {}
	/// <summary>
	/// 处理子弹命中僵尸或地面的事件。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theZombie">被击中的僵尸，命中地面时为 nullptr。</param>
	/// <returns>返回 true 允许命中后销毁子弹，返回 false 保留子弹。</returns>
	/// <remarks>任一回调返回 false 都会保留子弹。要阻止命中伤害，请在对应的 OnProjectileStage 阶段处理。</remarks>
	virtual bool OnImpact(Projectile* theProjectile, IExtraClass* theIExtraClass, Zombie* theZombie) { return true; }
	/// <summary>
	/// 调整子弹阴影的位置、大小和宽高比。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theOffsetX">可改写的水平偏移，单位为像素。</param>
	/// <param name="theOffsetY">可改写的垂直偏移，单位为像素。</param>
	/// <param name="theScale">同时作用于宽度和高度的缩放倍数。</param>
	/// <param name="theStretch">仅作用于宽度的附加拉伸倍数。</param>
	/// <remarks>偏移相对于子弹阴影的绘制起点。阴影宽度乘以 theScale × theStretch，高度乘以 theScale。</remarks>
	virtual void OverrideShadowOffsetAndScaleAndStretch(Projectile* theProjectile, IExtraClass* theIExtraClass, float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	/// <summary>
	/// 在子弹被移除时处理实例清理。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Die(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 检查本次子弹碰撞。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <returns>返回 true 跳过本次原版碰撞检查，返回 false 继续检查。</returns>
	virtual bool CheckForCollision(Projectile* theProjectile, IExtraClass* theIExtraClass) { return false; }
	/// <summary>
	/// 处理子弹的范围伤害。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theZombie">直接命中的僵尸，没有直接命中目标时可为 nullptr。</param>
	/// <returns>返回 true 跳过原版范围伤害，返回 false 继续处理。</returns>
	virtual bool DoSplashDamage(Projectile* theProjectile, IExtraClass* theIExtraClass, Zombie* theZombie) { return false; }
	/// <summary>
	/// 处理子弹转化为火球的操作。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theGridX">发生转化的格子列号，从 0 开始。</param>
	/// <returns>返回 true 阻止本次原版转化，返回 false 继续转化。</returns>
	virtual bool ConvertToFireball(Projectile* theProjectile, IExtraClass* theIExtraClass, int theGridX) { return false; }
	/// <summary>
	/// 处理子弹转化为普通豌豆的操作。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theGridX">发生转化的格子列号，从 0 开始。</param>
	/// <returns>返回 true 阻止本次原版转化，返回 false 继续转化。</returns>
	virtual bool ConvertToPea(Projectile* theProjectile, IExtraClass* theIExtraClass, int theGridX) { return false; }
	/// <summary>
	/// 提供此子弹类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，返回 nullptr 时按同类对象的注册顺序识别。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() { return nullptr; }

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 4;
	/// <summary>
	/// 在子弹操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnProjectileStage(Projectile* theProjectile, IExtraClass* theIExtraClass, const ProjectileEventContext& theEvent) { return false; }
};
