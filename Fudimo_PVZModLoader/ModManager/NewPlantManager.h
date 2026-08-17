#pragma once
#include <vector>
namespace Sexy {
    class MemoryImage;
}

class NewPlantManager {
public:
    static std::vector<Sexy::MemoryImage*> gNewPlantImages;
    static void InitNewPlant();
};