#pragma once
#include "ModInformation.h"
#include "ModIni.h"
#include "../ModInterface/IReloadableDataReader.h"

class IObjectRegistry;
class IModDataReader;
class INewPlant;
class INewProjectile;
class INewZombie;
enum HelmType;
class INewCoin;
class INewLawnMower;
class INewGridItem;
class INewSpecialSeedCard;

namespace ModDataManager
{
	constexpr const char* PACK_NAME = "FudimoPack.ini";
	ModIni::Result ReadManifest(ModInformation& theMod);
	class DataBackground;
	struct DataImage;
	struct Objects
	{
		std::vector<INewPlant*> mPlants;
		std::vector<INewSpecialSeedCard*> mCards;
		std::vector<DataImage*> mImages;
		std::vector<INewProjectile*> mProjectiles;
		std::vector<INewZombie*> mZombies;
		std::vector<DataBackground*> mBackgrounds;
		std::vector<INewCoin*> mCoins;
		std::vector<INewLawnMower*> mLawnMowers;
		std::vector<INewGridItem*> mGridItems;
		void Register(IObjectRegistry* theRegistry) const;
	};
	bool RegisterReader(ModInformation* theMod, const char* theName, IModDataReader* theReader);
	Objects ReadObjects(ModInformation& theMod);
	HelmType GetZombieHelm(int theType);
	void Load(const std::vector<ModInformation*>& theOrder);
	void ApplyDefinitions();
	bool Reload();
	bool RegisterReloadable(ModInformation* theMod, const char* theName, IReloadableDataReader* theReader,
		const ModDataField* theFields, int theCount);
	bool Decode(const ModDataField& field, const char* text, ModDecodedValue& result);
	bool Encode(const ModDataField& field, const ModDecodedValue& value, char* buffer, int capacity);
	bool FilterConditions(const ModInformation& mod, std::vector<ModIni::Entry>& entries, const char* path);
}
