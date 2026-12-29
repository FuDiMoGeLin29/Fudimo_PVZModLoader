#pragma once
#include "SharedImagePixels.h"

namespace Sexy { class MemoryImage; }

class LoadImageHook {
public:
    inline static Memory64::ImageCache<Sexy::MemoryImage> mPixels;
    inline static bool mShareImages = false;
    static void Update();
    static void Init();
    static void AddModPak();
    static Memory64::Block OpenSharedResource(const void* owner, const char* name);
};