#pragma once
#include "Internal/ModInterface.h"
#include "Internal/BackgroundSettings.h"
#include "IMiniGameMap.h"

namespace Sexy { class Image; }

/// <summary>
/// 定义新背景的图片、地形规则和场景绘制。
/// </summary>
/// <remarks>通过 RegisterNewBackground 登记。关卡可以覆盖背景提供的地图和各层绘制。</remarks>
class INewBackground : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 7;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 7。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }

	/// <summary>
	/// 绘制背景时取得当前底图。
	/// </summary>
	/// <returns>背景图片指针。返回 nullptr 且 DrawMapBackdrop 未接管时使用原版底图。</returns>
	/// <remarks>可以返回 RegisterNewImage 或 RegisterNewImageFromFilename 延迟回填的指针。</remarks>
	virtual Sexy::Image* GetImage() = 0;
	/// <summary>
	/// 获取背景左边缘相对场地原点的水平偏移。
	/// </summary>
	/// <returns>以像素为单位的水平偏移，原版 1400×600 背景默认使用 -220。</returns>
	virtual int GetOffsetX() { return -220; }
	/// <summary>
	/// 获取背景上边缘相对场地原点的垂直偏移。
	/// </summary>
	/// <returns>以像素为单位的垂直偏移，默认值为 0。</returns>
	virtual int GetOffsetY() { return 0; }
	/// <summary>
	/// 提供此背景类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，返回 nullptr 时按同类对象的注册顺序识别。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() { return nullptr; }

	/// <summary>
	/// 在注册时设置背景的基础地形和场地规则。
	/// </summary>
	/// <param name="theSettings">本次注册要写入的背景参数。</param>
	/// <remarks>每个背景登记时调用一次。未指定的行类型、行高和坡度由 mTerrain 决定。</remarks>
	virtual void GetBackgroundSettings(BackgroundSettings& theSettings) {}

	/// <summary>
	/// 为使用本背景的关卡提供默认地图。
	/// </summary>
	/// <param name="theMap">接收背景地图定义的对象。</param>
	/// <returns>返回 true 提供背景地图，返回 false 表示不提供。</returns>
	/// <remarks>数组保持有效至 RegisterNewBackground 返回。关卡提供了地图时以关卡的完整定义为准。</remarks>
	virtual bool GetMapDefinition(LawnMapDefinition& theMap) { return false; }
	/// <summary>
	/// 在底图和场景效果之后、场上单位之前绘制地图装饰。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前关卡绑定的自定义地图。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>仅在关卡沿用此背景地图时调用。使用世界坐标。图形上下文已应用镜头平移、缩放和画面裁剪。</remarks>
	virtual void DrawMap(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}

	/// <summary>
	/// 在原版选择图片前绘制完整地图底图。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前关卡绑定的自定义地图。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 跳过原版底图，返回 false 继续选择底图。</returns>
	/// <remarks>仅在关卡沿用此背景地图时调用。坐标系与 DrawMap 一致。局部装饰请放在 DrawMap 中绘制。</remarks>
	virtual bool DrawMapBackdrop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }

	/// <summary>
	/// 在僵尸进屋时绘制门内背景。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前自定义地图。没有地图时为 nullptr。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>有地图时使用已应用镜头变换的世界坐标，否则使用 Board 坐标。新增背景默认不绘制这一层。</remarks>
	virtual void DrawHouseDoorBottom(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}
	/// <summary>
	/// 在僵尸进屋时绘制前景门框或墙面遮罩。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前自定义地图。没有地图时为 nullptr。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>有地图时使用已应用镜头变换的世界坐标，否则使用 Board 坐标。新增背景默认不绘制这一层。</remarks>
	virtual void DrawHouseDoorTop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}

	/// <summary>
	/// 每局在小游戏的 Initialize 之前设置场景效果。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <remarks>可调用 Board::SetPoolEffectType 和 Board::SetCutSceneType。读档时恢复已保存的选择。</remarks>
	virtual void Initialize(Board* theBoard) {}
};
