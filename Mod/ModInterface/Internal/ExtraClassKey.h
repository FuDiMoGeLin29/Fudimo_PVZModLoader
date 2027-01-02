#pragma once
#include "ExtraClassTargets.inl"
#include "ModType.h"

class Board;
class PlayerInfo;
class SeedPacket;
class ModGameObject;
class PottedPlant;
class TodParticleSystem;
class TodParticleEmitter;
class TodParticle;
class Trail;
class Attachment;
class AttachEffect;
class MagnetItem;

/// <summary>
/// 附加数据的存储范围，Board 跟随关卡，Player 跟随玩家档案。
/// </summary>
enum class ExtraClassScope : int
{
	/// <summary>跟随本局场地保存。</summary>
	Board,
	/// <summary>跟随玩家档案保存。</summary>
	Player
};

/// <summary>
/// 存读档回调中用于定位类型或命名资源的描述信息。
/// </summary>
/// <remarks>描述对象的地址只在本次回调中有效。</remarks>
struct ModTypeState
{
	/// <summary>目标对象类别，按名称登记的资源使用 ModType::Count。</summary>
	ModType mKind;
	/// <summary>本次运行中的类型编号，按名称登记的资源为 -1。</summary>
	int mType;
	/// <summary>本次处理的类型或资源名称。</summary>
	const char* mName;
	/// <summary>关卡范围的数据对应的场地。</summary>
	Board* mBoard;
	/// <summary>玩家范围的数据对应的档案。</summary>
	PlayerInfo* mPlayer;
};
/// <summary>
/// 存读档回调中的格子位置，mBoard 为场地，mX 和 mY 是从 0 开始的列号和行号。
/// </summary>
struct ModGridSquareState
{
	/// <summary>本次回调关联的场地。</summary>
	Board* mBoard;
	/// <summary>从 0 开始的格子列号。</summary>
	int mX;
	/// <summary>从 0 开始的格子行号。</summary>
	int mY;
};
/// <summary>
/// 存读档回调中的行位置，mBoard 为场地，mRow 是从 0 开始的行号。
/// </summary>
struct ModPlantRowState
{
	/// <summary>本次回调关联的场地。</summary>
	Board* mBoard;
	/// <summary>从 0 开始的行号。</summary>
	int mRow;
};

/// <summary>
/// 附加数据关联的目标，包括对象实例、类型和命名资源。
/// </summary>
enum class ExtraClassTarget : int
{
	/// <summary>关卡场地。</summary>
	Board,
	/// <summary>玩家档案。</summary>
	Player,
	/// <summary>特定格子。</summary>
	GridSquare,
	/// <summary>特定行。</summary>
	PlantRow,
	/// <summary>按类型编号定位的数据。</summary>
	Type,
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) Name,
#define FUDIMO_NAMED_STATE(Name) Name,
	FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
	FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_INSTANCE_STATE
	/// <summary>目标类别总数，不可作为实际目标。</summary>
	Count
};

/// <summary>
/// 标识一组附加数据所属的目标及存储范围。
/// </summary>
/// <remarks>跨 DLL 调用时按引用传递，注册时由加载器复制名称。</remarks>
struct ExtraClassKey
{
	/// <summary>附加数据对应的目标类别。</summary>
	ExtraClassTarget mTarget;
	/// <summary>数据跟随关卡还是玩家档案。</summary>
	ExtraClassScope mScope;
	/// <summary>按类型保存时使用的对象类别，其他情况为 ModType::Count。</summary>
	ModType mKind;
	/// <summary>按名称登记时使用的资源名称，其他情况为 nullptr。</summary>
	const char* mName;

	/// <summary>
	/// 为对象实例构造附加数据键。
	/// </summary>
	/// <param name="target">对象实例所属的目标类别。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>标识对象类别及存储范围的键。</returns>
	static ExtraClassKey Object(ExtraClassTarget target, ExtraClassScope scope = ExtraClassScope::Board)
	{ return { target, scope, ModType::Count, nullptr }; }
	/// <summary>
	/// 为一类运行时类型构造附加数据键。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>按 ModType 和存储范围定位的键。</returns>
	static ExtraClassKey Type(ModType kind, ExtraClassScope scope)
	{ return { ExtraClassTarget::Type, scope, kind, nullptr }; }
	/// <summary>
	/// 为按名称登记的资源构造附加数据键。
	/// </summary>
	/// <param name="target">命名资源的目标类别。</param>
	/// <param name="name">用于定位资源的名称。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>保留所传名称指针的键，使用前请确保名称有效。</returns>
	static ExtraClassKey Named(ExtraClassTarget target, const char* name, ExtraClassScope scope)
	{ return { target, scope, ModType::Count, name }; }
};
