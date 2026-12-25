#pragma once
#include "../PVZForward.h"
#ifndef __SAVEGAMECONTEXT_H__
#define __SAVEGAMECONTEXT_H__

#include "../SexyAppFramework/Buffer.h"

class Board;
class Trail;
class Reanimation;
class TodParticleSystem;
class TodParticleEmitter;
class ReanimatorDefinition;
class TodParticleDefinition;
class TrailDefinition;
namespace Sexy
{
	class Image;
}

struct SaveFileHeader
{
	unsigned int		mMagicNumber;
	unsigned int		mBuildVersion;
	unsigned int		mBuildDate;
};

class SaveGameContext
{
public:
	Sexy::Buffer		mBuffer;			//+0x0
	bool				mFailed;			//+0x20
	bool				mReading;			//+0x21

public:
	int ByteLeftToRead();
	void				SyncBytes(void* theDest, int theReadSize);
	void				SyncInt(int& theInt);
	void SyncUint(unsigned int& theInt);
	//void				SyncReanimationDef(ReanimatorDefinition*& theDefinition);
	//void				SyncParticleDef(TodParticleDefinition*& theDefinition);
	//void				SyncTrailDef(TrailDefinition*& theDefinition);
	//void				SyncImage(Sexy::Image*& theImage);

public:
	void SyncReanimationDef(ReanimatorDefinition*& theDefinition);  // 0x4814C0
	void SyncParticleDef(TodParticleDefinition*& theDefinition);  // 0x481560
	void SyncTrailDef(TrailDefinition*& theDefinition);  // 0x4815F0
	void SyncImage(Sexy::Image*& theImage);  // 0x481690
};

//void					SyncDataIDList(TodList<unsigned int>* theDataIDList, SaveGameContext& theContext, TodAllocator* theAllocator);
//void					SyncParticleEmitter(TodParticleSystem* theParticleSystem, TodParticleEmitter* theParticleEmitter, SaveGameContext& theContext);
//void					SyncParticleSystem(Board* theBoard, TodParticleSystem* theParticleSystem, SaveGameContext& theContext);
//void					SyncReanimation(Board* theBoard, Reanimation* theReanimation, SaveGameContext& theContext);
//void					SyncBoard(SaveGameContext& theContext, Board* theBoard);
//void					FixBoardAfterLoad(Board* theBoard);
//bool					LawnLoadGame(Board* theBoard, const std::string& theFilePath);
//bool					LawnSaveGame(Board* theBoard, const std::string& theFilePath);

#endif

void SyncParticleEmitter(TodParticleSystem* theParticleSystem, TodParticleEmitter* theParticleEmitter, SaveGameContext& theContext);  // 0x4817C0

void SyncParticleSystem(Board* theBoard, TodParticleSystem* theParticleSystem, SaveGameContext& theContext);  // 0x481880

void SyncReanimation(Board* theBoard, Reanimation* theReanimation, SaveGameContext& theContext);  // 0x4818F0

void SyncTrail(Board* theBoard, Trail* theTrail, SaveGameContext& theContext);  // inlined at 0x481C9A

void SyncBoard(SaveGameContext& theContext, Board* theBoard);  // 0x4819D0

void FixBoardAfterLoad(Board* theBoard);  // 0x481CE0

bool LawnLoadGame(Board* theBoard, const std_string_PVZ& theFilePath);  // 0x481FE0

bool LawnSaveGame(Board* theBoard, const std_string_PVZ& theFilePath);  // 0x4820D0

void SyncDataIDList(TodList<unsigned int>* theDataIDList, SaveGameContext& theContext, TodAllocator* theAllocator);  // 0x481710
