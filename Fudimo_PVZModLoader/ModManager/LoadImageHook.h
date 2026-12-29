#pragma once
#include "Memory64.h"

class LoadImageHook {
public:
    static void Init();
    static void AddModPak();
    static Memory64::Block OpenSharedResource(const void* owner, const char* name);
};