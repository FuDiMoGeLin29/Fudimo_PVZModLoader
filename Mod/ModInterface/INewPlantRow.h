#pragma once
#include "Internal/ModInterface.h"
#include "Internal/LawnMapDefinition.h"

/// <summary>
/// 定义整行的基础地形和行为。
/// </summary>
/// <remarks>影响出怪、小推车、水池和原版植物对行属性的判断。</remarks>
class INewPlantRow : public ModInterface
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
	/// 提供此种植行类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 选择原版处理本行时采用的行类型。
	/// </summary>
	/// <returns>原版行类型，默认使用 PLANTROW_NORMAL。</returns>
	virtual PlantRowType GetBaseType() { return PLANTROW_NORMAL; }
	/// <summary>
	/// 检查本行是否允许在指定格子种植。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theCol">从 0 开始的格子列号。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	/// <param name="theSeed">准备种植的植物类型。</param>
	/// <returns>返回 false 禁止种植，返回 true 继续其余种植检查。</returns>
	virtual bool CanPlantAt(Board* theBoard, int theCol, int theRow, SeedType theSeed) { return true; }
	/// <summary>
	/// 更新此类型的一整行。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	virtual void Update(Board* theBoard, int theRow) {}
	/// <summary>
	/// 绘制本行的附加内容，每行只调用一次。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theFirstCell">行首格子的信息，包含位置、行高和坡度。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(Board* theBoard, const MiniGameCell& theFirstCell, Sexy::Graphics* g) {}
};
