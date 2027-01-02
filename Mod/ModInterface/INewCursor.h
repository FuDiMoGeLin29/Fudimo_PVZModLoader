#pragma once
#include "Internal/ModInterface.h"
#include "Internal/CursorContext.h"

/// <summary>
/// 定义由 CursorObject 持有的战场光标工具。
/// </summary>
/// <remarks>由 Mod 保管此接口实例至游戏退出。续关时按稳定标识解析本次运行的 CursorType。</remarks>
class INewCursor : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return VTableVersion; }

	/// <summary>
	/// 提供此战场光标类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 在玩家拿起此工具时初始化光标状态。
	/// </summary>
	/// <param name="theCursor">当前场地持有的光标对象。</param>
	virtual void OnPickedUp(CursorObject* theCursor) {}
	/// <summary>
	/// 续关恢复工具后重新建立临时状态。
	/// </summary>
	/// <param name="theCursor">当前场地持有的光标对象。</param>
	/// <remarks>此时已绑定场地和应用，地图及玩法数据也已恢复。默认调用 OnPickedUp。</remarks>
	virtual void OnLoaded(CursorObject* theCursor) { OnPickedUp(theCursor); }
	/// <summary>
	/// 取消或放下工具时清理光标状态。
	/// </summary>
	/// <param name="theCursor">当前场地持有的光标对象。</param>
	virtual void OnCleared(CursorObject* theCursor) {}
	/// <summary>
	/// 根据鼠标所在位置更新光标状态。
	/// </summary>
	/// <param name="theContext">光标、所在场地及鼠标命中位置的快照。</param>
	virtual void Update(const CursorContext& theContext) {}

	/// <summary>
	/// 以鼠标热点为原点绘制手持工具。
	/// </summary>
	/// <param name="theContext">光标、所在场地及鼠标命中位置的快照。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>使用屏幕像素绘制，地面预览应放在 DrawPreview 中。</remarks>
	virtual void Draw(const CursorContext& theContext, Sexy::Graphics* g) = 0;
	/// <summary>
	/// 以当前格左上角为原点绘制落点预览。
	/// </summary>
	/// <param name="theContext">光标、所在场地及鼠标命中位置的快照。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>图形上下文已应用地形高度和镜头变换。</remarks>
	virtual void DrawPreview(const CursorContext& theContext, Sexy::Graphics* g) {}

	/// <summary>
	/// 处理持有工具时的左键点击。
	/// </summary>
	/// <param name="theContext">光标、所在场地及鼠标命中位置的快照。</param>
	/// <param name="theClickCount">本次鼠标操作的点击计数。</param>
	/// <returns>返回 true 继续持有，返回 false 在使用后放下工具。</returns>
	/// <remarks>右键和 Esc 沿用原版取消流程。</remarks>
	virtual bool MouseDown(const CursorContext& theContext, int theClickCount) { return true; }
	/// <summary>
	/// 处理工具的鼠标释放操作。
	/// </summary>
	/// <param name="theContext">光标、所在场地及鼠标命中位置的快照。</param>
	/// <param name="theClickCount">本次鼠标操作的点击计数。</param>
	virtual void MouseUp(const CursorContext& theContext, int theClickCount) {}
};
