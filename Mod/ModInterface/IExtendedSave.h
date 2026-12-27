#pragma once
#include "Internal/ExtraClassTargets.inl"
#include "IObjectSave.h"
#include "Internal/ExtraClassKey.h"

using ITypeSave = IObjectSave<ModTypeState>;
using IGridSquareSave = IObjectSave<ModGridSquareState>;
using IPlantRowSave = IObjectSave<ModPlantRowState>;
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) using I##Name##Save = IObjectSave<T>;
#define FUDIMO_TYPE_STATE(Name, Kind, Scope) using I##Name##Save = ITypeSave;
#define FUDIMO_NAMED_STATE(Name) using I##Name##Save = ITypeSave;
FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
FUDIMO_FOR_EACH_TYPE_STATE(FUDIMO_TYPE_STATE)
FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE
using IEmitterSave = IParticleEmitterSave;
