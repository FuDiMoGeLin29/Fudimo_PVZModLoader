#pragma once
#include "Internal/ModInterface.h"
#include "Internal/LawnMapDefinition.h"

/// <summary>
/// 定义地块的基础规则和逐格行为。
/// </summary>
/// <remarks>将注册类型填入 MiniGameTile::mGround，mType 仍可作为关卡自己的标记。</remarks>
class INewGridSquare : public ModInterface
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
	/// 提供此地块类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 指定原版判定水池、高地等属性时采用的基础地形。
	/// </summary>
	/// <returns>原版地形类型，默认是草地 GRIDSQUARE_GRASS。</returns>
	virtual GridSquareType GetBaseType() { return GRIDSQUARE_GRASS; }
	/// <summary>
	/// 检查此地块是否允许种下指定植物。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theCol">从 0 开始的格子列号。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	/// <param name="theSeed">准备种植的植物类型。</param>
	/// <returns>返回 false 禁止种植，返回 true 继续其余种植检查。</returns>
	virtual bool CanPlantAt(Board* theBoard, int theCol, int theRow, SeedType theSeed) { return true; }
	/// <summary>
	/// 更新此类型的单个地块。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theCol">从 0 开始的格子列号。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	virtual void Update(Board* theBoard, int theCol, int theRow) {}
	/// <summary>
	/// 绘制此地块的地形或附加效果。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theCell">当前格子的位置、尺寸和地形信息。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>原版地图使用 Board 坐标，自定义地图与 DrawMap 共用世界坐标。镜头变换由框架处理。</remarks>
	virtual void Draw(Board* theBoard, const MiniGameCell& theCell, Sexy::Graphics* g) {}
};
