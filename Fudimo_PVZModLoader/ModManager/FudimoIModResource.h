#pragma once
#include "../ModInterface/IModResource.h"
#include <map>
#include <string>

class FudimoIModResource : public IModResource
{
private:
	bool mAudioReady = false;
	int mNextMusicId = 1000;
	std::map<std::string, int> mMusicIds;
public:
	static void Init();
	virtual int LoadNewSound(const char* theFilename) override;
	virtual void PlayNewSound(int theSoundId) override;
	virtual int LoadNewMusic(const char* theFilename) override;
	virtual void PlayNewMusic(int theMusicId, bool theLoop) override;
	virtual void StopNewMusic(int theMusicId) override;
};
