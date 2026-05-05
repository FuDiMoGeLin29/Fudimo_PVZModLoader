#pragma once
#include "Image.h"
#include "Font.h"
#include "SexyMatrix.h"
#include "Color.h"
#include "FilterEffect.h"
#include "DataArray.h"

enum AttachmentID;

enum
{
	RENDER_GROUP_HIDDEN = -1,
	RENDER_GROUP_NORMAL = 0
};

enum ReanimationID
{
	REANIMATIONID_NULL
};

enum ReanimationType
{
	REANIM_NONE = -1,
	REANIM_LOADBAR_SPROUT,
	REANIM_LOADBAR_ZOMBIEHEAD,
	REANIM_SODROLL,
	REANIM_FINAL_WAVE,
	REANIM_PEASHOOTER,
	REANIM_WALLNUT,
	REANIM_LILYPAD,
	REANIM_SUNFLOWER,
	REANIM_LAWNMOWER,
	REANIM_READYSETPLANT,
	REANIM_CHERRYBOMB,
	REANIM_SQUASH,
	REANIM_DOOMSHROOM,
	REANIM_SNOWPEA,
	REANIM_REPEATER,
	REANIM_SUNSHROOM,
	REANIM_TALLNUT,
	REANIM_FUMESHROOM,
	REANIM_PUFFSHROOM,
	REANIM_HYPNOSHROOM,
	REANIM_CHOMPER,
	REANIM_ZOMBIE,
	REANIM_SUN,
	REANIM_POTATOMINE,
	REANIM_SPIKEWEED,
	REANIM_SPIKEROCK,
	REANIM_THREEPEATER,
	REANIM_MARIGOLD,
	REANIM_ICESHROOM,
	REANIM_ZOMBIE_FOOTBALL,
	REANIM_ZOMBIE_NEWSPAPER,
	REANIM_ZOMBIE_ZAMBONI,
	REANIM_SPLASH,
	REANIM_JALAPENO,
	REANIM_JALAPENO_FIRE,
	REANIM_COIN_SILVER,
	REANIM_ZOMBIE_CHARRED,
	REANIM_ZOMBIE_CHARRED_IMP,
	REANIM_ZOMBIE_CHARRED_DIGGER,
	REANIM_ZOMBIE_CHARRED_ZAMBONI,
	REANIM_ZOMBIE_CHARRED_CATAPULT,
	REANIM_ZOMBIE_CHARRED_GARGANTUAR,
	REANIM_SCRAREYSHROOM,
	REANIM_PUMPKIN,
	REANIM_PLANTERN,
	REANIM_TORCHWOOD,
	REANIM_SPLITPEA,
	REANIM_SEASHROOM,
	REANIM_BLOVER,
	REANIM_FLOWER_POT,
	REANIM_CACTUS,
	REANIM_DANCER,
	REANIM_TANGLEKELP,
	REANIM_STARFRUIT,
	REANIM_POLEVAULTER,
	REANIM_BALLOON,
	REANIM_GARGANTUAR,
	REANIM_IMP,
	REANIM_DIGGER,
	REANIM_DIGGER_DIRT,
	REANIM_ZOMBIE_DOLPHINRIDER,
	REANIM_POGO,
	REANIM_BACKUP_DANCER,
	REANIM_BOBSLED,
	REANIM_JACKINTHEBOX,
	REANIM_SNORKEL,
	REANIM_BUNGEE,
	REANIM_CATAPULT,
	REANIM_LADDER,
	REANIM_PUFF,
	REANIM_SLEEPING,
	REANIM_GRAVE_BUSTER,
	REANIM_ZOMBIES_WON,
	REANIM_MAGNETSHROOM,
	REANIM_BOSS,
	REANIM_CABBAGEPULT,
	REANIM_KERNELPULT,
	REANIM_MELONPULT,
	REANIM_COFFEEBEAN,
	REANIM_UMBRELLALEAF,
	REANIM_GATLINGPEA,
	REANIM_CATTAIL,
	REANIM_GLOOMSHROOM,
	REANIM_BOSS_ICEBALL,
	REANIM_BOSS_FIREBALL,
	REANIM_COBCANNON,
	REANIM_GARLIC,
	REANIM_GOLD_MAGNET,
	REANIM_WINTER_MELON,
	REANIM_TWIN_SUNFLOWER,
	REANIM_POOL_CLEANER,
	REANIM_ROOF_CLEANER,
	REANIM_FIRE_PEA,
	REANIM_IMITATER,
	REANIM_YETI,
	REANIM_BOSS_DRIVER,
	REANIM_LAWN_MOWERED_ZOMBIE,
	REANIM_CRAZY_DAVE,
	REANIM_TEXT_FADE_ON,
	REANIM_HAMMER,
	REANIM_SLOT_MACHINE_HANDLE,
	REANIM_CREDITS_FOOTBALL,
	REANIM_CREDITS_JACKBOX,
	REANIM_SELECTOR_SCREEN,
	REANIM_PORTAL_CIRCLE,
	REANIM_PORTAL_SQUARE,
	REANIM_ZENGARDEN_SPROUT,
	REANIM_ZENGARDEN_WATERINGCAN,
	REANIM_ZENGARDEN_FERTILIZER,
	REANIM_ZENGARDEN_BUGSPRAY,
	REANIM_ZENGARDEN_PHONOGRAPH,
	REANIM_DIAMOND,
	REANIM_ZOMBIE_HAND,
	REANIM_STINKY,
	REANIM_RAKE,
	REANIM_RAIN_CIRCLE,
	REANIM_RAIN_SPLASH,
	REANIM_ZOMBIE_SURPRISE,
	REANIM_COIN_GOLD,
	REANIM_TREEOFWISDOM,
	REANIM_TREEOFWISDOM_CLOUDS,
	REANIM_TREEOFWISDOM_TREEFOOD,
	REANIM_CREDITS_MAIN,
	REANIM_CREDITS_MAIN2,
	REANIM_CREDITS_MAIN3,
	REANIM_ZOMBIE_CREDITS_DANCE,
	REANIM_CREDITS_STAGE,
	REANIM_CREDITS_BIGBRAIN,
	REANIM_CREDITS_FLOWER_PETALS,
	REANIM_CREDITS_INFANTRY,
	REANIM_CREDITS_THROAT,
	REANIM_CREDITS_CRAZYDAVE,
	REANIM_CREDITS_BOSSDANCE,
	REANIM_ZOMBIE_CREDITS_SCREEN_DOOR,
	REANIM_ZOMBIE_CREDITS_CONEHEAD,
	REANIM_CREDITS_ZOMBIEARMY1,
	REANIM_CREDITS_ZOMBIEARMY2,
	REANIM_CREDITS_TOMBSTONES,
	REANIM_CREDITS_SOLARPOWER,
	REANIM_CREDITS_ANYHOUR,
	REANIM_CREDITS_WEARETHEUNDEAD,
	REANIM_CREDITS_DISCOLIGHTS,
	REANIM_FLAG,
	REANIM_BOSS_DRIVER_2,
	NUM_REANIMS
};

enum ReanimLoopType
{
	REANIM_LOOP,
	REANIM_LOOP_FULL_LAST_FRAME,
	REANIM_PLAY_ONCE,
	REANIM_PLAY_ONCE_AND_HOLD,
	REANIM_PLAY_ONCE_FULL_LAST_FRAME,
	REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD
};

class ReanimatorTransform
{
public:
	float							mTransX;
	float							mTransY;
	float							mSkewX;
	float							mSkewY;
	float							mScaleX;
	float							mScaleY;
	float							mFrame;
	float							mAlpha;
	Sexy::Image* mImage;
	Sexy::Font* mFont;
	const char* mText;

public:
	//ReanimatorTransform();
};

class ReanimatorTrack
{
public:
	const char* mName;							//+0x0：轨道名称
	ReanimatorTransform* mTransforms;					//+0x4：每一帧的动画变换的数组
	int								mTransformCount;				//+0x8：动画变换数量，即帧数量

public:
	//ReanimatorTrack();
};

class ReanimAtlas
{

};

class ReanimatorDefinition
{
public:
	ReanimatorTrack* mTracks;
	int								mTrackCount;
	float							mFPS;
	ReanimAtlas* mReanimAtlas;

public:
	//ReanimatorDefinition();
};

class ReanimatorTrackInstance
{
public:
	int								mBlendCounter;					//+0x0
	int								mBlendTime;						//+0x4
	ReanimatorTransform				mBlendTransform;				//+0x8
	float							mShakeOverride;					//+0x34
	float							mShakeX;						//+0x38
	float							mShakeY;						//+0x3C
	AttachmentID					mAttachmentID;					//+0x40
	Sexy::Image* mImageOverride;					//+0x44
	int								mRenderGroup;					//+0x48
	Sexy::Color						mTrackColor;					//+0x4C
	bool							mIgnoreClipRect;				//+0x5C
	bool							mTruncateDisappearingFrames;	//+0x5D
	bool							mIgnoreColorOverride;			//+0x5E
	bool							mIgnoreExtraAdditiveColor;		//+0x5F

public:
	//ReanimatorTrackInstance();
};

class Reanimation;

class ReanimationHolder
{
public:
	DataArray<Reanimation>		  mReanimations;

public:
	//ReanimationHolder();
	//~ReanimationHolder();

	//void							InitializeHolder();
	//void							DisposeHolder();
	Reanimation* AllocReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType);
};

class Reanimation
{
public:
	ReanimationType					mReanimationType;
	float							mAnimTime;
	float							mAnimRate;
	ReanimatorDefinition*			mDefinition;
	ReanimLoopType					mLoopType;
	bool							mDead;
	int								mFrameStart;
	int								mFrameCount;
	int								mFrameBasePose;
	Sexy::SexyTransform2D			mOverlayMatrix;
	Sexy::Color						mColorOverride;
	ReanimatorTrackInstance*		mTrackInstances;
	int								mLoopCount;
	ReanimationHolder*				mReanimationHolder;
	bool							mIsAttachment;
	int								mRenderOrder;
	Sexy::Color						mExtraAdditiveColor;
	bool							mEnableExtraAdditiveDraw;
	Sexy::Color						mExtraOverlayColor;
	bool							mEnableExtraOverlayDraw;
	float							mLastFrameTime;
	FilterEffect					mFilterEffect;

public:
    void						SetImageOverride(const char* theTrackName, Sexy::Image* theImage = 0);
	void						SetFramesForLayer(const char* theTrackName);
	void						ReanimationDie();
	bool						IsAnimPlaying(const char* theTrackName);
	void						PlayReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate);
	void						SetPosition(float theX, float theY);
	void						OverrideScale(float theScaleX, float theScaleY);
	void						OverrideScaleByMultiplier(float theScaleXMultiplier, float theScaleYMultiplier);
	int							FindTrackIndex(const char* theTrackName);
	void						AssignRenderGroupToTrack(const char* theTrackName, int theRenderGroup);
	void						AssignRenderGroupToPrefix(const char* theTrackName, int theRenderGroup);
	ReanimatorTrackInstance*	GetTrackInstanceByName(const char* theTrackName);
	bool						ShouldTriggerTimedEvent(float theEventTime);
	void						GetTrackMatrix(Sexy::SexyTransform2D& theMatrix, int theTrackIndex);
	bool						TrackExists(const char* theTrackName);
};

class ReanimationParams
{
public:
	ReanimationType					mReanimationType;
	const char* mReanimFileName;
	int								mReanimParamFlags;
};