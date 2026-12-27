#pragma once
#include "IObjectSave.h"
#include "Internal/ExtraClassKey.h"

using ITypeSave = IObjectSave<ModTypeState>;
using IGridSquareSave = IObjectSave<ModGridSquareState>;
using IPlantRowSave = IObjectSave<ModPlantRowState>;
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) using I##Name##Save = IObjectSave<T>;
#define FUDIMO_TYPE_STATE(Name, Kind, Scope) using I##Name##Save = ITypeSave;
#define FUDIMO_NAMED_STATE(Name) using I##Name##Save = ITypeSave;
#include "Internal/ExtraClassTargets.inl"
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE
using IEmitterSave = IParticleEmitterSave;
