#pragma once
#include "Internal/ExtraClassTargets.inl"
#include "IObjectSave.h"
#include "Internal/ExtraClassKey.h"

/// <summary>
/// 以 ModTypeState 为对象读写同一类型共享的数据。
/// </summary>
/// <remarks>类型和命名资源的 IXxxSave 共用此接口。实例的 IXxxSave 直接以对应的游戏对象为读写目标，例如 ISeedPacketSave 使用 SeedPacket。</remarks>
typedef IObjectSave<ModTypeState> ITypeSave;
/// <summary>
/// 以格子坐标和所在场地定位单格的存档数据。
/// </summary>
typedef IObjectSave<ModGridSquareState> IGridSquareSave;
/// <summary>
/// 按场地和行号保存种植行的附加数据。
/// </summary>
typedef IObjectSave<ModPlantRowState> IPlantRowSave;
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) typedef IObjectSave<T> I##Name##Save;
#define FUDIMO_TYPE_STATE(Name, Scope) typedef ITypeSave I##Name##Save;
#define FUDIMO_NAMED_STATE(Name) typedef ITypeSave I##Name##Save;
/// <summary>
/// 按实例类型提供的存读档接口。
/// </summary>
/// <remarks>例如 ISeedPacketSave 以 SeedPacket 为读写对象，IHelmSave 以佩戴头盔的 Zombie 为读写对象。</remarks>
FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
/// <summary>
/// 按类型编号保存共享数据的接口。
/// </summary>
/// <remarks>各类接口均以 ModTypeState 传入类型和所属范围。</remarks>
FUDIMO_FOR_EACH_TYPE_STATE(FUDIMO_TYPE_STATE)
/// <summary>
/// 按资源名称保存数据的接口。
/// </summary>
/// <remarks>从 ModTypeState::mName 读取登记的名称，此时 mType 为 -1。</remarks>
FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE
