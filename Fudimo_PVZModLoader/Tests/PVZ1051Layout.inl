// Expected Win32 layout. Update only after checking the corresponding game code.

static_assert(sizeof(Sexy::ActiveFontLayer) == 0x1C);
static_assert(offsetof(Sexy::ActiveFontLayer, mBaseFontLayer) == 0x4);
static_assert(offsetof(Sexy::ActiveFontLayer, mScaledImage) == 0x8);
static_assert(offsetof(Sexy::ActiveFontLayer, mOwnsImage) == 0xC);
static_assert(offsetof(Sexy::ActiveFontLayer, mScaledCharImageRects) == 0x10);

static_assert(sizeof(Sexy::AdInstance) == 0x54);
static_assert(offsetof(Sexy::AdInstance, mType) == 0x0);
static_assert(offsetof(Sexy::AdInstance, mWidth) == 0x4);
static_assert(offsetof(Sexy::AdInstance, mHeight) == 0x8);
static_assert(offsetof(Sexy::AdInstance, mResourceList) == 0xC);
static_assert(offsetof(Sexy::AdInstance, mHasAllResources) == 0x18);
static_assert(offsetof(Sexy::AdInstance, mIsNew) == 0x19);
static_assert(offsetof(Sexy::AdInstance, mRemove) == 0x1A);
static_assert(offsetof(Sexy::AdInstance, mJustDownloaded) == 0x1B);
static_assert(offsetof(Sexy::AdInstance, mClickURL) == 0x1C);
static_assert(offsetof(Sexy::AdInstance, mInstanceName) == 0x38);

static_assert(sizeof(Sexy::AnimInfo) == 0x30);
static_assert(offsetof(Sexy::AnimInfo, mAnimType) == 0x0);
static_assert(offsetof(Sexy::AnimInfo, mFrameDelay) == 0x4);
static_assert(offsetof(Sexy::AnimInfo, mNumCels) == 0x8);
static_assert(offsetof(Sexy::AnimInfo, mPerFrameDelay) == 0xC);
static_assert(offsetof(Sexy::AnimInfo, mFrameMap) == 0x1C);
static_assert(offsetof(Sexy::AnimInfo, mTotalAnimTime) == 0x2C);

static_assert(sizeof(AwardScreen) == 0x9C);
static_assert(offsetof(AwardScreen, mStartButton) == 0x88);
static_assert(offsetof(AwardScreen, mMenuButton) == 0x8C);
static_assert(offsetof(AwardScreen, mApp) == 0x90);
static_assert(offsetof(AwardScreen, mFadeInCounter) == 0x94);
static_assert(offsetof(AwardScreen, mAwardType) == 0x98);

static_assert(sizeof(Sexy::BASS_INSTANCE) == 0xD4);
static_assert(offsetof(Sexy::BASS_INSTANCE, mModule) == 0x4);
static_assert(offsetof(Sexy::BASS_INSTANCE, mVersion2) == 0x8);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_GetVersion) == 0xC);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_Init) == 0x10);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_Init2) == 0x14);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_Free) == 0x18);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_Stop) == 0x1C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_Start) == 0x20);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SetGlobalVolumes) == 0x24);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SetVolume) == 0x28);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_GetVolume) == 0x2C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_GetInfo) == 0x30);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SetConfig) == 0x34);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_GetConfig) == 0x38);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelStop) == 0x3C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelPlay) == 0x40);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelPause) == 0x44);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelSetAttributes) == 0x48);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelGetAttributes) == 0x4C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelSetPosition) == 0x50);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelGetPosition) == 0x54);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelSetFlags) == 0x58);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelIsActive) == 0x5C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelSlideAttributes) == 0x60);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelIsSliding) == 0x64);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelGetLevel) == 0x68);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelSetFX) == 0x6C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelRemoveFX) == 0x70);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelGetLength) == 0x74);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelGetData) == 0x78);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelPreBuf) == 0x7C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelSetSync) == 0x80);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ChannelRemoveSync) == 0x84);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_MusicLoad) == 0x88);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_MusicLoad2) == 0x8C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_MusicFree) == 0x90);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_StreamCreateFile) == 0x94);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_StreamFree) == 0x98);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_FXSetParameters) == 0x9C);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_FXGetParameters) == 0xA0);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_MusicGetAttribute) == 0xA4);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_MusicSetAttribute) == 0xA8);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_MusicGetOrders) == 0xAC);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_MusicGetOrderPosition) == 0xB0);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_PluginLoad) == 0xB4);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SampleLoad) == 0xB8);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SampleFree) == 0xBC);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SampleSetInfo) == 0xC0);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SampleGetInfo) == 0xC4);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SampleGetChannel) == 0xC8);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_SampleStop) == 0xCC);
static_assert(offsetof(Sexy::BASS_INSTANCE, BASS_ErrorGetCode) == 0xD0);

static_assert(sizeof(Sexy::BaseRes) == 0x6C);
static_assert(offsetof(Sexy::BaseRes, mType) == 0x4);
static_assert(offsetof(Sexy::BaseRes, mId) == 0x8);
static_assert(offsetof(Sexy::BaseRes, mResGroup) == 0x24);
static_assert(offsetof(Sexy::BaseRes, mPath) == 0x40);
static_assert(offsetof(Sexy::BaseRes, mXMLAttributes) == 0x5C);
static_assert(offsetof(Sexy::BaseRes, mFromProgram) == 0x68);

static_assert(sizeof(Sexy::BassMusicInfo) == 0x28);
static_assert(offsetof(Sexy::BassMusicInfo, mHMusic) == 0x0);
static_assert(offsetof(Sexy::BassMusicInfo, mHStream) == 0x4);
static_assert(offsetof(Sexy::BassMusicInfo, mVolume) == 0x8);
static_assert(offsetof(Sexy::BassMusicInfo, mVolumeAdd) == 0x10);
static_assert(offsetof(Sexy::BassMusicInfo, mVolumeCap) == 0x18);
static_assert(offsetof(Sexy::BassMusicInfo, mStopOnFade) == 0x20);

static_assert(sizeof(Sexy::CharData) == 0x2C);
static_assert(offsetof(Sexy::CharData, mImageRect) == 0x0);
static_assert(offsetof(Sexy::CharData, mOffset) == 0x10);
static_assert(offsetof(Sexy::CharData, mKerningOffsets) == 0x18);
static_assert(offsetof(Sexy::CharData, mWidth) == 0x24);
static_assert(offsetof(Sexy::CharData, mOrder) == 0x28);

static_assert(sizeof(ContinueDialog) == 0x174);
static_assert(offsetof(ContinueDialog, mContinueButton) == 0x16C);
static_assert(offsetof(ContinueDialog, mNewGameButton) == 0x170);

static_assert(sizeof(CreditsOverlay) == 0x8C);
static_assert(offsetof(CreditsOverlay, mParent) == 0x88);

static_assert(sizeof(CreditsTiming) == 0x10);
static_assert(offsetof(CreditsTiming, mFrame) == 0x0);
static_assert(offsetof(CreditsTiming, mWordType) == 0x4);
static_assert(offsetof(CreditsTiming, mWordX) == 0x8);
static_assert(offsetof(CreditsTiming, mBrainType) == 0xC);

static_assert(sizeof(Sexy::D3DInterface) == 0x58);
static_assert(offsetof(Sexy::D3DInterface, mHWnd) == 0x4);
static_assert(offsetof(Sexy::D3DInterface, mWidth) == 0x8);
static_assert(offsetof(Sexy::D3DInterface, mHeight) == 0xC);
static_assert(offsetof(Sexy::D3DInterface, mDD) == 0x10);
static_assert(offsetof(Sexy::D3DInterface, mDDSDrawSurface) == 0x14);
static_assert(offsetof(Sexy::D3DInterface, mZBuffer) == 0x18);
static_assert(offsetof(Sexy::D3DInterface, mD3D) == 0x1C);
static_assert(offsetof(Sexy::D3DInterface, mD3DDevice) == 0x20);
static_assert(offsetof(Sexy::D3DInterface, mD3DViewport) == 0x24);
static_assert(offsetof(Sexy::D3DInterface, mSceneBegun) == 0x3C);
static_assert(offsetof(Sexy::D3DInterface, mIsWindowed) == 0x3D);
static_assert(offsetof(Sexy::D3DInterface, mImageSet) == 0x40);
static_assert(offsetof(Sexy::D3DInterface, mTransformStack) == 0x4C);

static_assert(sizeof(Sexy::D3DTestImage) == 0x10);
static_assert(offsetof(Sexy::D3DTestImage, mBits) == 0x4);
static_assert(offsetof(Sexy::D3DTestImage, mWidth) == 0x8);
static_assert(offsetof(Sexy::D3DTestImage, mHeight) == 0xC);

static_assert(sizeof(Sexy::D3DTester) == 0xC0);
static_assert(offsetof(Sexy::D3DTester, mDD7) == 0x4);
static_assert(offsetof(Sexy::D3DTester, mPrimarySurface) == 0x8);
static_assert(offsetof(Sexy::D3DTester, mTextureSurface) == 0xC);
static_assert(offsetof(Sexy::D3DTester, mTextureSurface2) == 0x10);
static_assert(offsetof(Sexy::D3DTester, mD3D7) == 0x14);
static_assert(offsetof(Sexy::D3DTester, mD3DDevice7) == 0x18);
static_assert(offsetof(Sexy::D3DTester, mRegKey) == 0x1C);
static_assert(offsetof(Sexy::D3DTester, mDisplayGUID) == 0x20);
static_assert(offsetof(Sexy::D3DTester, mDisplayDriver) == 0x30);
static_assert(offsetof(Sexy::D3DTester, mDisplayDescription) == 0x4C);
static_assert(offsetof(Sexy::D3DTester, mTestImage) == 0x68);
static_assert(offsetof(Sexy::D3DTester, mFailureReason) == 0x78);
static_assert(offsetof(Sexy::D3DTester, mWarning) == 0x94);
static_assert(offsetof(Sexy::D3DTester, mMinVidMemory) == 0xB0);
static_assert(offsetof(Sexy::D3DTester, mRecommendedVidMemory) == 0xB4);
static_assert(offsetof(Sexy::D3DTester, mCheckRegistry) == 0xB8);
static_assert(offsetof(Sexy::D3DTester, mShouldWriteToRegistry) == 0xB9);
static_assert(offsetof(Sexy::D3DTester, mResultsChanged) == 0xBA);
static_assert(offsetof(Sexy::D3DTester, mDriverYear) == 0xBC);

static_assert(sizeof(Sexy::DataElement) == 0x8);
static_assert(offsetof(Sexy::DataElement, mIsList) == 0x4);

static_assert(sizeof(Sexy::DataLogEntry) == 0x58);
static_assert(offsetof(Sexy::DataLogEntry, mBuffer) == 0x0);
static_assert(offsetof(Sexy::DataLogEntry, mFileName) == 0x20);
static_assert(offsetof(Sexy::DataLogEntry, mFileExt) == 0x3C);

static_assert(sizeof(DataReader) == 0x18);
static_assert(offsetof(DataReader, mFile) == 0x4);
static_assert(offsetof(DataReader, mData) == 0x8);
static_assert(offsetof(DataReader, mDataLen) == 0xC);
static_assert(offsetof(DataReader, mDataPos) == 0x10);
static_assert(offsetof(DataReader, mOwnData) == 0x14);

static_assert(sizeof(DataReaderException) == 0xC);

static_assert(sizeof(DataSync) == 0x38);
static_assert(offsetof(DataSync, mReader) == 0x4);
static_assert(offsetof(DataSync, mWriter) == 0x8);
static_assert(offsetof(DataSync, mVersion) == 0xC);
static_assert(offsetof(DataSync, mPointerToIntMap) == 0x10);
static_assert(offsetof(DataSync, mIntToPointerMap) == 0x1C);
static_assert(offsetof(DataSync, mPointerSyncList) == 0x28);
static_assert(offsetof(DataSync, mCurPointerIndex) == 0x34);

static_assert(sizeof(DataWriter) == 0x14);
static_assert(offsetof(DataWriter, mFile) == 0x4);
static_assert(offsetof(DataWriter, mData) == 0x8);
static_assert(offsetof(DataWriter, mDataLen) == 0xC);
static_assert(offsetof(DataWriter, mCapacity) == 0x10);

static_assert(sizeof(Sexy::EditListener) == 0x4);

static_assert(sizeof(CheatDialog) == 0x178);
static_assert(offsetof(CheatDialog, mApp) == 0x170);
static_assert(offsetof(CheatDialog, mLevelEditWidget) == 0x174);

static_assert(sizeof(Sexy::EditWidget) == 0x124);
static_assert(offsetof(Sexy::EditWidget, mId) == 0x88);
static_assert(offsetof(Sexy::EditWidget, mString) == 0x8C);
static_assert(offsetof(Sexy::EditWidget, mPasswordDisplayString) == 0xA8);
static_assert(offsetof(Sexy::EditWidget, mFont) == 0xC4);
static_assert(offsetof(Sexy::EditWidget, mWidthCheckList) == 0xC8);
static_assert(offsetof(Sexy::EditWidget, mEditListener) == 0xD4);
static_assert(offsetof(Sexy::EditWidget, mShowingCursor) == 0xD8);
static_assert(offsetof(Sexy::EditWidget, mDrawSelOverride) == 0xD9);
static_assert(offsetof(Sexy::EditWidget, mHadDoubleClick) == 0xDA);
static_assert(offsetof(Sexy::EditWidget, mCursorPos) == 0xDC);
static_assert(offsetof(Sexy::EditWidget, mHilitePos) == 0xE0);
static_assert(offsetof(Sexy::EditWidget, mBlinkAcc) == 0xE4);
static_assert(offsetof(Sexy::EditWidget, mBlinkDelay) == 0xE8);
static_assert(offsetof(Sexy::EditWidget, mLeftPos) == 0xEC);
static_assert(offsetof(Sexy::EditWidget, mMaxChars) == 0xF0);
static_assert(offsetof(Sexy::EditWidget, mMaxPixels) == 0xF4);
static_assert(offsetof(Sexy::EditWidget, mPasswordChar) == 0xF8);
static_assert(offsetof(Sexy::EditWidget, mUndoString) == 0xFC);
static_assert(offsetof(Sexy::EditWidget, mUndoCursor) == 0x118);
static_assert(offsetof(Sexy::EditWidget, mUndoHilitePos) == 0x11C);
static_assert(offsetof(Sexy::EditWidget, mLastModifyIdx) == 0x120);

static_assert(sizeof(Sexy::EncodingParser) == 0x20);
static_assert(offsetof(Sexy::EncodingParser, mFile) == 0x4);
static_assert(offsetof(Sexy::EncodingParser, mBufferedText) == 0x8);
static_assert(offsetof(Sexy::EncodingParser, mGetCharFunc) == 0x18);
static_assert(offsetof(Sexy::EncodingParser, mForcedEncodingType) == 0x1C);
static_assert(offsetof(Sexy::EncodingParser, mFirstChar) == 0x1D);
static_assert(offsetof(Sexy::EncodingParser, mByteSwap) == 0x1E);

static_assert(sizeof(Sexy::DescParser) == 0x6C);
static_assert(offsetof(Sexy::DescParser, mCmdSep) == 0x20);
static_assert(offsetof(Sexy::DescParser, mError) == 0x24);
static_assert(offsetof(Sexy::DescParser, mCurrentLineNum) == 0x40);
static_assert(offsetof(Sexy::DescParser, mCurrentLine) == 0x44);
static_assert(offsetof(Sexy::DescParser, mDefineMap) == 0x60);

static_assert(sizeof(Sexy::FModMusicInfo) == 0x28);
static_assert(offsetof(Sexy::FModMusicInfo, mHSample) == 0x0);
static_assert(offsetof(Sexy::FModMusicInfo, mHMusic) == 0x4);
static_assert(offsetof(Sexy::FModMusicInfo, mVolume) == 0x8);
static_assert(offsetof(Sexy::FModMusicInfo, mVolumeAdd) == 0x10);
static_assert(offsetof(Sexy::FModMusicInfo, mVolumeCap) == 0x18);
static_assert(offsetof(Sexy::FModMusicInfo, mStopOnFade) == 0x20);
static_assert(offsetof(Sexy::FModMusicInfo, mRepeats) == 0x21);

static_assert(sizeof(Sexy::FontData) == 0xD8);
static_assert(offsetof(Sexy::FontData, mInitialized) == 0x6C);
static_assert(offsetof(Sexy::FontData, mRefCount) == 0x70);
static_assert(offsetof(Sexy::FontData, mApp) == 0x74);
static_assert(offsetof(Sexy::FontData, mDefaultPointSize) == 0x78);
static_assert(offsetof(Sexy::FontData, mCharMap) == 0x7C);
static_assert(offsetof(Sexy::FontData, mFontLayerList) == 0x88);
static_assert(offsetof(Sexy::FontData, mFontLayerMap) == 0x94);
static_assert(offsetof(Sexy::FontData, mSourceFile) == 0xA0);
static_assert(offsetof(Sexy::FontData, mFontErrorHeader) == 0xBC);

static_assert(sizeof(Sexy::FontLayer) == 0xD8);
static_assert(offsetof(Sexy::FontLayer, mFontData) == 0x0);
static_assert(offsetof(Sexy::FontLayer, mExtendedInfo) == 0x4);
static_assert(offsetof(Sexy::FontLayer, mLayerName) == 0x10);
static_assert(offsetof(Sexy::FontLayer, mRequiredTags) == 0x2C);
static_assert(offsetof(Sexy::FontLayer, mExcludedTags) == 0x3C);
static_assert(offsetof(Sexy::FontLayer, mCharDataMap) == 0x4C);
static_assert(offsetof(Sexy::FontLayer, mColorMult) == 0x58);
static_assert(offsetof(Sexy::FontLayer, mColorAdd) == 0x68);
static_assert(offsetof(Sexy::FontLayer, mImage) == 0x78);
static_assert(offsetof(Sexy::FontLayer, mImageFileName) == 0x84);
static_assert(offsetof(Sexy::FontLayer, mDrawMode) == 0xA0);
static_assert(offsetof(Sexy::FontLayer, mOffset) == 0xA4);
static_assert(offsetof(Sexy::FontLayer, mSpacing) == 0xAC);
static_assert(offsetof(Sexy::FontLayer, mMinPointSize) == 0xB0);
static_assert(offsetof(Sexy::FontLayer, mMaxPointSize) == 0xB4);
static_assert(offsetof(Sexy::FontLayer, mPointSize) == 0xB8);
static_assert(offsetof(Sexy::FontLayer, mAscent) == 0xBC);
static_assert(offsetof(Sexy::FontLayer, mAscentPadding) == 0xC0);
static_assert(offsetof(Sexy::FontLayer, mHeight) == 0xC4);
static_assert(offsetof(Sexy::FontLayer, mDefaultHeight) == 0xC8);
static_assert(offsetof(Sexy::FontLayer, mLineSpacingOffset) == 0xCC);
static_assert(offsetof(Sexy::FontLayer, mBaseOrder) == 0xD0);
static_assert(offsetof(Sexy::FontLayer, mUseAlphaCorrection) == 0xD4);

static_assert(sizeof(Sexy::FontRes) == 0xB8);
static_assert(offsetof(Sexy::FontRes, mFont) == 0x6C);
static_assert(offsetof(Sexy::FontRes, mImage) == 0x70);
static_assert(offsetof(Sexy::FontRes, mImagePath) == 0x74);
static_assert(offsetof(Sexy::FontRes, mTags) == 0x90);
static_assert(offsetof(Sexy::FontRes, mSysFont) == 0xAC);
static_assert(offsetof(Sexy::FontRes, mBold) == 0xAD);
static_assert(offsetof(Sexy::FontRes, mItalic) == 0xAE);
static_assert(offsetof(Sexy::FontRes, mUnderline) == 0xAF);
static_assert(offsetof(Sexy::FontRes, mShadow) == 0xB0);
static_assert(offsetof(Sexy::FontRes, mSize) == 0xB4);

static_assert(sizeof(GameOverDialog) == 0x170);
static_assert(offsetof(GameOverDialog, mMenuButton) == 0x16C);

static_assert(sizeof(Sexy::GraphicsAutoState) == 0x4);
static_assert(offsetof(Sexy::GraphicsAutoState, mG) == 0x0);

static_assert(sizeof(Sexy::HTTPTransfer) == 0x100);
static_assert(offsetof(Sexy::HTTPTransfer, mTransferId) == 0x4);
static_assert(offsetof(Sexy::HTTPTransfer, mSocket) == 0x8);
static_assert(offsetof(Sexy::HTTPTransfer, mSendStr) == 0xC);
static_assert(offsetof(Sexy::HTTPTransfer, mSpecifiedBaseURL) == 0x28);
static_assert(offsetof(Sexy::HTTPTransfer, mSpecifiedRelURL) == 0x44);
static_assert(offsetof(Sexy::HTTPTransfer, mURL) == 0x60);
static_assert(offsetof(Sexy::HTTPTransfer, mProto) == 0x7C);
static_assert(offsetof(Sexy::HTTPTransfer, mHost) == 0x98);
static_assert(offsetof(Sexy::HTTPTransfer, mPort) == 0xB4);
static_assert(offsetof(Sexy::HTTPTransfer, mPath) == 0xB8);
static_assert(offsetof(Sexy::HTTPTransfer, mContentLength) == 0xD4);
static_assert(offsetof(Sexy::HTTPTransfer, mContent) == 0xD8);
static_assert(offsetof(Sexy::HTTPTransfer, mTransferPending) == 0xF4);
static_assert(offsetof(Sexy::HTTPTransfer, mThreadRunning) == 0xF5);
static_assert(offsetof(Sexy::HTTPTransfer, mExiting) == 0xF6);
static_assert(offsetof(Sexy::HTTPTransfer, mAborted) == 0xF7);
static_assert(offsetof(Sexy::HTTPTransfer, mResult) == 0xF8);
static_assert(offsetof(Sexy::HTTPTransfer, mDemoLastKnownResult) == 0xFC);

static_assert(sizeof(Sexy::HyperlinkWidget) == 0x148);
static_assert(offsetof(Sexy::HyperlinkWidget, mColor) == 0x120);
static_assert(offsetof(Sexy::HyperlinkWidget, mOverColor) == 0x130);
static_assert(offsetof(Sexy::HyperlinkWidget, mUnderlineSize) == 0x140);
static_assert(offsetof(Sexy::HyperlinkWidget, mUnderlineOffset) == 0x144);

static_assert(sizeof(Sexy::Image) == 0x38);
static_assert(offsetof(Sexy::Image, mDrawn) == 0x4);
static_assert(offsetof(Sexy::Image, mFilePath) == 0x8);
static_assert(offsetof(Sexy::Image, mWidth) == 0x24);
static_assert(offsetof(Sexy::Image, mHeight) == 0x28);
static_assert(offsetof(Sexy::Image, mNumRows) == 0x2C);
static_assert(offsetof(Sexy::Image, mNumCols) == 0x30);
static_assert(offsetof(Sexy::Image, mAnimInfo) == 0x34);

static_assert(sizeof(Sexy::ImageFont) == 0x50);
static_assert(offsetof(Sexy::ImageFont, mFontData) == 0x14);
static_assert(offsetof(Sexy::ImageFont, mPointSize) == 0x18);
static_assert(offsetof(Sexy::ImageFont, mTagVector) == 0x1C);
static_assert(offsetof(Sexy::ImageFont, mActivateAllLayers) == 0x2C);
static_assert(offsetof(Sexy::ImageFont, mActiveListValid) == 0x2D);
static_assert(offsetof(Sexy::ImageFont, mActiveLayerList) == 0x30);
static_assert(offsetof(Sexy::ImageFont, mScale) == 0x40);
static_assert(offsetof(Sexy::ImageFont, mForceScaledImagesWhite) == 0x48);

static_assert(sizeof(Sexy::ImageRes) == 0x110);
static_assert(offsetof(Sexy::ImageRes, mImage) == 0x6C);
static_assert(offsetof(Sexy::ImageRes, mAlphaImage) == 0x78);
static_assert(offsetof(Sexy::ImageRes, mAlphaGridImage) == 0x94);
static_assert(offsetof(Sexy::ImageRes, mVariant) == 0xB0);
static_assert(offsetof(Sexy::ImageRes, mAutoFindAlpha) == 0xCC);
static_assert(offsetof(Sexy::ImageRes, mPalletize) == 0xCD);
static_assert(offsetof(Sexy::ImageRes, mA4R4G4B4) == 0xCE);
static_assert(offsetof(Sexy::ImageRes, mA8R8G8B8) == 0xCF);
static_assert(offsetof(Sexy::ImageRes, mDDSurface) == 0xD0);
static_assert(offsetof(Sexy::ImageRes, mPurgeBits) == 0xD1);
static_assert(offsetof(Sexy::ImageRes, mMinimizeSubdivisions) == 0xD2);
static_assert(offsetof(Sexy::ImageRes, mRows) == 0xD4);
static_assert(offsetof(Sexy::ImageRes, mCols) == 0xD8);
static_assert(offsetof(Sexy::ImageRes, mAlphaColor) == 0xDC);
static_assert(offsetof(Sexy::ImageRes, mAnimInfo) == 0xE0);

static_assert(sizeof(ImitaterDialog) == 0x174);
static_assert(offsetof(ImitaterDialog, mToolTip) == 0x16C);
static_assert(offsetof(ImitaterDialog, mToolTipSeed) == 0x170);

static_assert(sizeof(Sexy::InternetManager) == 0x54C);
static_assert(offsetof(Sexy::InternetManager, mNumMoreGamesAds) == 0x4);
static_assert(offsetof(Sexy::InternetManager, mVersionCheckTransfer) == 0x8);
static_assert(offsetof(Sexy::InternetManager, mFileTransfers) == 0x108);
static_assert(offsetof(Sexy::InternetManager, mParsed) == 0x508);
static_assert(offsetof(Sexy::InternetManager, mIsUpToDate) == 0x509);
static_assert(offsetof(Sexy::InternetManager, mDoingTransfers) == 0x50A);
static_assert(offsetof(Sexy::InternetManager, mUpdateURL) == 0x50C);
static_assert(offsetof(Sexy::InternetManager, mAdInstanceList) == 0x528);
static_assert(offsetof(Sexy::InternetManager, mOldAdInstanceList) == 0x534);
static_assert(offsetof(Sexy::InternetManager, mPendingResourceList) == 0x540);

static_assert(sizeof(LawnEditWidget) == 0x12C);
static_assert(offsetof(LawnEditWidget, mDialog) == 0x124);
static_assert(offsetof(LawnEditWidget, mAutoCapFirstLetter) == 0x128);

static_assert(sizeof(Sexy::ListDataElement) == 0x18);
static_assert(offsetof(Sexy::ListDataElement, mElementVector) == 0x8);

static_assert(sizeof(Sexy::MTAutoDisallowRand) == 0x1);

static_assert(sizeof(Sexy::MTRand) == 0x9C4);
static_assert(offsetof(Sexy::MTRand, mt) == 0x0);
static_assert(offsetof(Sexy::MTRand, mti) == 0x9C0);

static_assert(sizeof(Sexy::MemoryImage) == 0x6C);
// MSVC exposes the SDK pixel fields as properties over native pointers.
#if defined(_MSC_VER) && !defined(MODLOADOR_EXPORTS)
#define IMAGE_BUFFER_OFFSET(field) offsetof(Sexy::MemoryImage, field##Storage)
#else
#define IMAGE_BUFFER_OFFSET(field) offsetof(Sexy::MemoryImage, field)
#endif
static_assert(IMAGE_BUFFER_OFFSET(mBits) == 0x38);
static_assert(offsetof(Sexy::MemoryImage, mBitsChangedCount) == 0x3C);
static_assert(offsetof(Sexy::MemoryImage, mD3DData) == 0x40);
static_assert(offsetof(Sexy::MemoryImage, mD3DFlags) == 0x44);
static_assert(IMAGE_BUFFER_OFFSET(mColorTable) == 0x48);
static_assert(IMAGE_BUFFER_OFFSET(mColorIndices) == 0x4C);
static_assert(offsetof(Sexy::MemoryImage, mForcedMode) == 0x50);
static_assert(offsetof(Sexy::MemoryImage, mHasTrans) == 0x51);
static_assert(offsetof(Sexy::MemoryImage, mHasAlpha) == 0x52);
static_assert(offsetof(Sexy::MemoryImage, mIsVolatile) == 0x53);
static_assert(offsetof(Sexy::MemoryImage, mPurgeBits) == 0x54);
static_assert(offsetof(Sexy::MemoryImage, mWantPal) == 0x55);
static_assert(IMAGE_BUFFER_OFFSET(mNativeAlphaData) == 0x58);
static_assert(IMAGE_BUFFER_OFFSET(mRLAlphaData) == 0x5C);
static_assert(IMAGE_BUFFER_OFFSET(mRLAdditiveData) == 0x60);
#undef IMAGE_BUFFER_OFFSET
static_assert(offsetof(Sexy::MemoryImage, mBitsChanged) == 0x64);
static_assert(offsetof(Sexy::MemoryImage, mApp) == 0x68);

static_assert(sizeof(Sexy::DDImage) == 0xEC);
static_assert(offsetof(Sexy::DDImage, mDDInterface) == 0x6C);
static_assert(offsetof(Sexy::DDImage, mSurface) == 0x70);
static_assert(offsetof(Sexy::DDImage, mSurfaceSet) == 0x74);
static_assert(offsetof(Sexy::DDImage, mNoLock) == 0x75);
static_assert(offsetof(Sexy::DDImage, mVideoMemory) == 0x76);
static_assert(offsetof(Sexy::DDImage, mFirstPixelTrans) == 0x77);
static_assert(offsetof(Sexy::DDImage, mWantDDSurface) == 0x78);
static_assert(offsetof(Sexy::DDImage, mDrawToBits) == 0x79);
static_assert(offsetof(Sexy::DDImage, mLockCount) == 0x7C);
static_assert(offsetof(Sexy::DDImage, mLockedSurfaceDesc) == 0x80);

static_assert(sizeof(MessageWidget) == 0x31C);
static_assert(offsetof(MessageWidget, mApp) == 0x0);
static_assert(offsetof(MessageWidget, mLabel) == 0x4);
static_assert(offsetof(MessageWidget, mDisplayTime) == 0x84);
static_assert(offsetof(MessageWidget, mDuration) == 0x88);
static_assert(offsetof(MessageWidget, mMessageStyle) == 0x8C);
static_assert(offsetof(MessageWidget, mTextReanimID) == 0x90);
static_assert(offsetof(MessageWidget, mReanimType) == 0x290);
static_assert(offsetof(MessageWidget, mSlideOffTime) == 0x294);
static_assert(offsetof(MessageWidget, mLabelNext) == 0x298);
static_assert(offsetof(MessageWidget, mMessageStyleNext) == 0x318);

static_assert(sizeof(Music) == 0x4C);
static_assert(offsetof(Music, mApp) == 0x0);
static_assert(offsetof(Music, mMusicInterface) == 0x4);
static_assert(offsetof(Music, mCurMusicTune) == 0x8);
static_assert(offsetof(Music, mCurMusicFileMain) == 0xC);
static_assert(offsetof(Music, mCurMusicFileDrums) == 0x10);
static_assert(offsetof(Music, mCurMusicFileHihats) == 0x14);
static_assert(offsetof(Music, mBurstOverride) == 0x18);
static_assert(offsetof(Music, mBaseBPM) == 0x1C);
static_assert(offsetof(Music, mBaseModSpeed) == 0x20);
static_assert(offsetof(Music, mMusicBurstState) == 0x24);
static_assert(offsetof(Music, mBurstStateCounter) == 0x28);
static_assert(offsetof(Music, mMusicDrumsState) == 0x2C);
static_assert(offsetof(Music, mQueuedDrumTrackPackedOrder) == 0x30);
static_assert(offsetof(Music, mDrumsStateCounter) == 0x34);
static_assert(offsetof(Music, mPauseOffset) == 0x38);
static_assert(offsetof(Music, mPauseOffsetDrums) == 0x3C);
static_assert(offsetof(Music, mPaused) == 0x40);
static_assert(offsetof(Music, mMusicDisabled) == 0x41);
static_assert(offsetof(Music, mFadeOutCounter) == 0x44);
static_assert(offsetof(Music, mFadeOutDuration) == 0x48);

static_assert(sizeof(MusicFileData) == 0x4);
static_assert(offsetof(MusicFileData, mFileData) == 0x0);

static_assert(sizeof(Sexy::MusicInterface) == 0x4);

static_assert(sizeof(Sexy::BassMusicInterface) == 0x18);
static_assert(offsetof(Sexy::BassMusicInterface, mMusicMap) == 0x4);
static_assert(offsetof(Sexy::BassMusicInterface, mMaxMusicVolume) == 0x10);
static_assert(offsetof(Sexy::BassMusicInterface, mMusicLoadFlags) == 0x14);

static_assert(sizeof(Sexy::FModMusicInterface) == 0x20);
static_assert(offsetof(Sexy::FModMusicInterface, mMusicMap) == 0x4);
static_assert(offsetof(Sexy::FModMusicInterface, mMasterVolume) == 0x10);
static_assert(offsetof(Sexy::FModMusicInterface, mMaxMusicVolume) == 0x18);
static_assert(offsetof(Sexy::FModMusicInterface, mMaxSampleVolume) == 0x1C);

static_assert(sizeof(Sexy::NativeDisplay) == 0x2C);
static_assert(offsetof(Sexy::NativeDisplay, mRGBBits) == 0x4);
static_assert(offsetof(Sexy::NativeDisplay, mRedMask) == 0x8);
static_assert(offsetof(Sexy::NativeDisplay, mGreenMask) == 0xC);
static_assert(offsetof(Sexy::NativeDisplay, mBlueMask) == 0x10);
static_assert(offsetof(Sexy::NativeDisplay, mRedBits) == 0x14);
static_assert(offsetof(Sexy::NativeDisplay, mGreenBits) == 0x18);
static_assert(offsetof(Sexy::NativeDisplay, mBlueBits) == 0x1C);
static_assert(offsetof(Sexy::NativeDisplay, mRedShift) == 0x20);
static_assert(offsetof(Sexy::NativeDisplay, mGreenShift) == 0x24);
static_assert(offsetof(Sexy::NativeDisplay, mBlueShift) == 0x28);

static_assert(sizeof(Sexy::DDInterface) == 0xD50);
static_assert(offsetof(Sexy::DDInterface, mApp) == 0x2C);
static_assert(offsetof(Sexy::DDInterface, mD3DInterface) == 0x30);
static_assert(offsetof(Sexy::DDInterface, mD3DTester) == 0x34);
static_assert(offsetof(Sexy::DDInterface, mIs3D) == 0x38);
static_assert(offsetof(Sexy::DDInterface, mCritSect) == 0x3C);
static_assert(offsetof(Sexy::DDInterface, mInRedraw) == 0x54);
static_assert(offsetof(Sexy::DDInterface, mDD) == 0x58);
static_assert(offsetof(Sexy::DDInterface, mDD7) == 0x5C);
static_assert(offsetof(Sexy::DDInterface, mPrimarySurface) == 0x60);
static_assert(offsetof(Sexy::DDInterface, mSecondarySurface) == 0x64);
static_assert(offsetof(Sexy::DDInterface, mDrawSurface) == 0x68);
static_assert(offsetof(Sexy::DDInterface, mWindowScaleBuffers) == 0x6C);
static_assert(offsetof(Sexy::DDInterface, mWidth) == 0x7C);
static_assert(offsetof(Sexy::DDInterface, mHeight) == 0x80);
static_assert(offsetof(Sexy::DDInterface, mAspect) == 0x84);
static_assert(offsetof(Sexy::DDInterface, mDesktopWidth) == 0x8C);
static_assert(offsetof(Sexy::DDInterface, mDesktopHeight) == 0x90);
static_assert(offsetof(Sexy::DDInterface, mDesktopAspect) == 0x94);
static_assert(offsetof(Sexy::DDInterface, mIsWidescreen) == 0x9C);
static_assert(offsetof(Sexy::DDInterface, mDisplayWidth) == 0xA0);
static_assert(offsetof(Sexy::DDInterface, mDisplayHeight) == 0xA4);
static_assert(offsetof(Sexy::DDInterface, mDisplayAspect) == 0xA8);
static_assert(offsetof(Sexy::DDInterface, mPresentationRect) == 0xB0);
static_assert(offsetof(Sexy::DDInterface, mFullscreenBits) == 0xC0);
static_assert(offsetof(Sexy::DDInterface, mRefreshRate) == 0xC4);
static_assert(offsetof(Sexy::DDInterface, mMillisecondsPerFrame) == 0xC8);
static_assert(offsetof(Sexy::DDInterface, mScanLineFailCount) == 0xCC);
static_assert(offsetof(Sexy::DDInterface, mRedAddTable) == 0xD0);
static_assert(offsetof(Sexy::DDInterface, mGreenAddTable) == 0xD4);
static_assert(offsetof(Sexy::DDInterface, mBlueAddTable) == 0xD8);
static_assert(offsetof(Sexy::DDInterface, mRedConvTable) == 0xDC);
static_assert(offsetof(Sexy::DDInterface, mGreenConvTable) == 0x4DC);
static_assert(offsetof(Sexy::DDInterface, mBlueConvTable) == 0x8DC);
static_assert(offsetof(Sexy::DDInterface, mInitialized) == 0xCDC);
static_assert(offsetof(Sexy::DDInterface, mHWnd) == 0xCE0);
static_assert(offsetof(Sexy::DDInterface, mIsWindowed) == 0xCE4);
static_assert(offsetof(Sexy::DDInterface, mScreenImage) == 0xCE8);
static_assert(offsetof(Sexy::DDInterface, mSecondarySurfaceImage) == 0xCEC);
static_assert(offsetof(Sexy::DDInterface, mDDImageSet) == 0xCF0);
static_assert(offsetof(Sexy::DDInterface, mVideoOnlyDraw) == 0xCFC);
static_assert(offsetof(Sexy::DDInterface, mInitCount) == 0xD00);
static_assert(offsetof(Sexy::DDInterface, mCursorWidth) == 0xD04);
static_assert(offsetof(Sexy::DDInterface, mCursorHeight) == 0xD08);
static_assert(offsetof(Sexy::DDInterface, mNextCursorX) == 0xD0C);
static_assert(offsetof(Sexy::DDInterface, mNextCursorY) == 0xD10);
static_assert(offsetof(Sexy::DDInterface, mCursorX) == 0xD14);
static_assert(offsetof(Sexy::DDInterface, mCursorY) == 0xD18);
static_assert(offsetof(Sexy::DDInterface, mCursorImage) == 0xD1C);
static_assert(offsetof(Sexy::DDInterface, mHasOldCursorArea) == 0xD20);
static_assert(offsetof(Sexy::DDInterface, mOldCursorArea) == 0xD24);
static_assert(offsetof(Sexy::DDInterface, mNewCursorArea) == 0xD28);
static_assert(offsetof(Sexy::DDInterface, mOldCursorAreaImage) == 0xD2C);
static_assert(offsetof(Sexy::DDInterface, mNewCursorAreaImage) == 0xD30);
static_assert(offsetof(Sexy::DDInterface, mErrorString) == 0xD34);

static_assert(sizeof(NewOptionsDialog) == 0x180);
static_assert(offsetof(NewOptionsDialog, mApp) == 0x158);
static_assert(offsetof(NewOptionsDialog, mMusicVolumeSlider) == 0x15C);
static_assert(offsetof(NewOptionsDialog, mSfxVolumeSlider) == 0x160);
static_assert(offsetof(NewOptionsDialog, mFullscreenCheckbox) == 0x164);
static_assert(offsetof(NewOptionsDialog, mHardwareAccelerationCheckbox) == 0x168);
static_assert(offsetof(NewOptionsDialog, mAlmanacButton) == 0x16C);
static_assert(offsetof(NewOptionsDialog, mBackToMainButton) == 0x170);
static_assert(offsetof(NewOptionsDialog, mRestartButton) == 0x174);
static_assert(offsetof(NewOptionsDialog, mBackToGameButton) == 0x178);
static_assert(offsetof(NewOptionsDialog, mFromGameSelector) == 0x17C);

static_assert(sizeof(NewUserDialog) == 0x178);
static_assert(offsetof(NewUserDialog, mApp) == 0x170);
static_assert(offsetof(NewUserDialog, mNameEditWidget) == 0x174);

static_assert(sizeof(PFILE) == 0xC);
static_assert(offsetof(PFILE, mRecord) == 0x0);
static_assert(offsetof(PFILE, mPos) == 0x4);
static_assert(offsetof(PFILE, mFP) == 0x8);

static_assert(sizeof(PFindData) == 0x3C);
static_assert(offsetof(PFindData, mWHandle) == 0x0);
static_assert(offsetof(PFindData, mLastFind) == 0x4);
static_assert(offsetof(PFindData, mFindCriteria) == 0x20);

static_assert(sizeof(PakCollection) == 0xC);
static_assert(offsetof(PakCollection, mFileHandle) == 0x0);
static_assert(offsetof(PakCollection, mMappingHandle) == 0x4);
static_assert(offsetof(PakCollection, mDataPtr) == 0x8);

static_assert(sizeof(PakInterfaceBase) == 0x4);

static_assert(sizeof(PakRecord) == 0x30);
static_assert(offsetof(PakRecord, mCollection) == 0x0);
static_assert(offsetof(PakRecord, mFileName) == 0x4);
static_assert(offsetof(PakRecord, mFileTime) == 0x20);
static_assert(offsetof(PakRecord, mStartPos) == 0x28);
static_assert(offsetof(PakRecord, mSize) == 0x2C);

static_assert(sizeof(ParticleField) == 0x14);
static_assert(offsetof(ParticleField, mFieldType) == 0x0);
static_assert(offsetof(ParticleField, mX) == 0x4);
static_assert(offsetof(ParticleField, mY) == 0xC);

static_assert(sizeof(ParticleParams) == 0x8);
static_assert(offsetof(ParticleParams, mParticleEffect) == 0x0);
static_assert(offsetof(ParticleParams, mParticleFileName) == 0x4);

static_assert(sizeof(ParticleRenderParams) == 0x2C);
static_assert(offsetof(ParticleRenderParams, mRedIsSet) == 0x0);
static_assert(offsetof(ParticleRenderParams, mGreenIsSet) == 0x1);
static_assert(offsetof(ParticleRenderParams, mBlueIsSet) == 0x2);
static_assert(offsetof(ParticleRenderParams, mAlphaIsSet) == 0x3);
static_assert(offsetof(ParticleRenderParams, mParticleScaleIsSet) == 0x4);
static_assert(offsetof(ParticleRenderParams, mParticleStretchIsSet) == 0x5);
static_assert(offsetof(ParticleRenderParams, mSpinPositionIsSet) == 0x6);
static_assert(offsetof(ParticleRenderParams, mPositionIsSet) == 0x7);
static_assert(offsetof(ParticleRenderParams, mRed) == 0x8);
static_assert(offsetof(ParticleRenderParams, mGreen) == 0xC);
static_assert(offsetof(ParticleRenderParams, mBlue) == 0x10);
static_assert(offsetof(ParticleRenderParams, mAlpha) == 0x14);
static_assert(offsetof(ParticleRenderParams, mParticleScale) == 0x18);
static_assert(offsetof(ParticleRenderParams, mParticleStretch) == 0x1C);
static_assert(offsetof(ParticleRenderParams, mSpinPosition) == 0x20);
static_assert(offsetof(ParticleRenderParams, mPosX) == 0x24);
static_assert(offsetof(ParticleRenderParams, mPosY) == 0x28);

static_assert(sizeof(Sexy::PerfInfo) == 0x30);
static_assert(offsetof(Sexy::PerfInfo, mPerfName) == 0x0);
static_assert(offsetof(Sexy::PerfInfo, mStartTime) == 0x8);
static_assert(offsetof(Sexy::PerfInfo, mDuration) == 0x10);
static_assert(offsetof(Sexy::PerfInfo, mMillisecondDuration) == 0x18);
static_assert(offsetof(Sexy::PerfInfo, mLongestCall) == 0x20);
static_assert(offsetof(Sexy::PerfInfo, mStartCount) == 0x28);
static_assert(offsetof(Sexy::PerfInfo, mCallCount) == 0x2C);

static_assert(sizeof(Sexy::PerfTimer) == 0x18);
static_assert(offsetof(Sexy::PerfTimer, mStart) == 0x0);
static_assert(offsetof(Sexy::PerfTimer, mDuration) == 0x8);
static_assert(offsetof(Sexy::PerfTimer, mRunning) == 0x10);

static_assert(sizeof(CreditScreen) == 0xF8);
static_assert(offsetof(CreditScreen, mCloseButton) == 0x8C);
static_assert(offsetof(CreditScreen, mApp) == 0x90);
static_assert(offsetof(CreditScreen, mCreditsPhase) == 0x94);
static_assert(offsetof(CreditScreen, mCreditsPhaseCounter) == 0x98);
static_assert(offsetof(CreditScreen, mCreditsReanimID) == 0x9C);
static_assert(offsetof(CreditScreen, mFogParticleID) == 0xA0);
static_assert(offsetof(CreditScreen, mBlinkCountdown) == 0xA4);
static_assert(offsetof(CreditScreen, mMainMenuButton) == 0xA8);
static_assert(offsetof(CreditScreen, mReplayButton) == 0xAC);
static_assert(offsetof(CreditScreen, mOverlayWidget) == 0xB0);
static_assert(offsetof(CreditScreen, mDrawBrain) == 0xB4);
static_assert(offsetof(CreditScreen, mBrainPosX) == 0xB8);
static_assert(offsetof(CreditScreen, mBrainPosY) == 0xBC);
static_assert(offsetof(CreditScreen, mUpdateCount) == 0xC0);
static_assert(offsetof(CreditScreen, mDrawCount) == 0xC4);
static_assert(offsetof(CreditScreen, mTimerSinceStart) == 0xC8);
static_assert(offsetof(CreditScreen, mDontSync) == 0xE0);
static_assert(offsetof(CreditScreen, mCreditsPaused) == 0xE1);
static_assert(offsetof(CreditScreen, mOriginalMusicVolume) == 0xE8);
static_assert(offsetof(CreditScreen, mPreloaded) == 0xF0);

static_assert(sizeof(HesitationBuffer) == 0x40030);
static_assert(offsetof(HesitationBuffer, mCurrentPos) == 0x0);
static_assert(offsetof(HesitationBuffer, mTimer) == 0x8);
static_assert(offsetof(HesitationBuffer, mLastTrace) == 0x20);
static_assert(offsetof(HesitationBuffer, mIndent) == 0x24);
static_assert(offsetof(HesitationBuffer, mRecording) == 0x28);
static_assert(offsetof(HesitationBuffer, mText) == 0x29);

static_assert(sizeof(PoolEffect) == 0x10);
static_assert(offsetof(PoolEffect, mCausticGrayscaleImage) == 0x0);
static_assert(offsetof(PoolEffect, mCausticImage) == 0x4);
static_assert(offsetof(PoolEffect, mApp) == 0x8);
static_assert(offsetof(PoolEffect, mPoolCounter) == 0xC);

static_assert(sizeof(PopDRMComm) == 0x60);
static_assert(offsetof(PopDRMComm, mHwnd) == 0x0);
static_assert(offsetof(PopDRMComm, mDRMHwnd) == 0x4);
static_assert(offsetof(PopDRMComm, mFileHandle) == 0x8);
static_assert(offsetof(PopDRMComm, mDataPtr) == 0xC);
static_assert(offsetof(PopDRMComm, mConnected) == 0x10);
static_assert(offsetof(PopDRMComm, mEvent) == 0x14);
static_assert(offsetof(PopDRMComm, mThread) == 0x18);
static_assert(offsetof(PopDRMComm, mThreadID) == 0x1C);
static_assert(offsetof(PopDRMComm, mRequiredThread) == 0x20);
static_assert(offsetof(PopDRMComm, mLockMsg) == 0x24);
static_assert(offsetof(PopDRMComm, mTimingMsg) == 0x28);
static_assert(offsetof(PopDRMComm, mQueryMsg) == 0x2C);
static_assert(offsetof(PopDRMComm, mConnectMsg) == 0x30);
static_assert(offsetof(PopDRMComm, mResponseMsg) == 0x34);
static_assert(offsetof(PopDRMComm, mForceLockMsg) == 0x38);
static_assert(offsetof(PopDRMComm, mBuyGameMsg) == 0x3C);
static_assert(offsetof(PopDRMComm, mShowScreenMsg) == 0x40);
static_assert(offsetof(PopDRMComm, mWaitMsg) == 0x44);
static_assert(offsetof(PopDRMComm, mStringCritSection) == 0x48);

static_assert(sizeof(ProfileMgr) == 0x18);
static_assert(offsetof(ProfileMgr, mProfileMap) == 0x4);
static_assert(offsetof(ProfileMgr, mNextProfileId) == 0x10);
static_assert(offsetof(ProfileMgr, mNextProfileUseSeq) == 0x14);

static_assert(sizeof(Sexy::PropertiesParser) == 0x2C);
static_assert(offsetof(Sexy::PropertiesParser, mApp) == 0x4);
static_assert(offsetof(Sexy::PropertiesParser, mXMLParser) == 0x8);
static_assert(offsetof(Sexy::PropertiesParser, mError) == 0xC);
static_assert(offsetof(Sexy::PropertiesParser, mHasFailed) == 0x28);

static_assert(sizeof(ReanimAtlasImage) == 0x14);
static_assert(offsetof(ReanimAtlasImage, mX) == 0x0);
static_assert(offsetof(ReanimAtlasImage, mY) == 0x4);
static_assert(offsetof(ReanimAtlasImage, mWidth) == 0x8);
static_assert(offsetof(ReanimAtlasImage, mHeight) == 0xC);
static_assert(offsetof(ReanimAtlasImage, mOriginalImage) == 0x10);

static_assert(sizeof(ReanimAtlas) == 0x508);
static_assert(offsetof(ReanimAtlas, mImageArray) == 0x0);
static_assert(offsetof(ReanimAtlas, mImageCount) == 0x500);
static_assert(offsetof(ReanimAtlas, mMemoryImage) == 0x504);

static_assert(sizeof(Sexy::RenderCommand) == 0x38);
static_assert(offsetof(Sexy::RenderCommand, mImage) == 0x0);
static_assert(offsetof(Sexy::RenderCommand, mDest) == 0x4);
static_assert(offsetof(Sexy::RenderCommand, mSrc) == 0xC);
static_assert(offsetof(Sexy::RenderCommand, mMode) == 0x1C);
static_assert(offsetof(Sexy::RenderCommand, mColor) == 0x20);
static_assert(offsetof(Sexy::RenderCommand, mUseAlphaCorrection) == 0x30);
static_assert(offsetof(Sexy::RenderCommand, mNext) == 0x34);

static_assert(sizeof(Sexy::ResourceManager) == 0xCC);
static_assert(offsetof(Sexy::ResourceManager, mLoadedGroups) == 0x4);
static_assert(offsetof(Sexy::ResourceManager, mImageMap) == 0x10);
static_assert(offsetof(Sexy::ResourceManager, mSoundMap) == 0x1C);
static_assert(offsetof(Sexy::ResourceManager, mFontMap) == 0x28);
static_assert(offsetof(Sexy::ResourceManager, mXMLParser) == 0x34);
static_assert(offsetof(Sexy::ResourceManager, mError) == 0x38);
static_assert(offsetof(Sexy::ResourceManager, mHasFailed) == 0x54);
static_assert(offsetof(Sexy::ResourceManager, mApp) == 0x58);
static_assert(offsetof(Sexy::ResourceManager, mCurResGroup) == 0x5C);
static_assert(offsetof(Sexy::ResourceManager, mDefaultPath) == 0x78);
static_assert(offsetof(Sexy::ResourceManager, mDefaultIdPrefix) == 0x94);
static_assert(offsetof(Sexy::ResourceManager, mAllowMissingProgramResources) == 0xB0);
static_assert(offsetof(Sexy::ResourceManager, mAllowAlreadyDefinedResources) == 0xB1);
static_assert(offsetof(Sexy::ResourceManager, mHadAlreadyDefinedError) == 0xB2);
static_assert(offsetof(Sexy::ResourceManager, mResGroupMap) == 0xB4);
static_assert(offsetof(Sexy::ResourceManager, mCurResGroupList) == 0xC0);
static_assert(offsetof(Sexy::ResourceManager, mCurResGroupListItr) == 0xC4);

static_assert(sizeof(Sexy::ResourceManagerException) == 0x28);
static_assert(offsetof(Sexy::ResourceManagerException, what) == 0xC);

static_assert(sizeof(Sexy::SEHCatcher) == 0x1);

static_assert(sizeof(Sexy::SWDiffuse) == 0x10);
static_assert(offsetof(Sexy::SWDiffuse, a) == 0x0);
static_assert(offsetof(Sexy::SWDiffuse, r) == 0x4);
static_assert(offsetof(Sexy::SWDiffuse, g) == 0x8);
static_assert(offsetof(Sexy::SWDiffuse, b) == 0xC);

static_assert(sizeof(Sexy::SWHelper) == 0x1);

static_assert(sizeof(Sexy::SWTextureInfo) == 0x1C);
static_assert(offsetof(Sexy::SWTextureInfo, pTexture) == 0x0);
static_assert(offsetof(Sexy::SWTextureInfo, vShift) == 0x4);
static_assert(offsetof(Sexy::SWTextureInfo, uMask) == 0x8);
static_assert(offsetof(Sexy::SWTextureInfo, vMask) == 0xC);
static_assert(offsetof(Sexy::SWTextureInfo, pitch) == 0x10);
static_assert(offsetof(Sexy::SWTextureInfo, endpos) == 0x14);
static_assert(offsetof(Sexy::SWTextureInfo, height) == 0x18);

static_assert(sizeof(Sexy::SWVertex) == 0x20);
static_assert(offsetof(Sexy::SWVertex, x) == 0x0);
static_assert(offsetof(Sexy::SWVertex, y) == 0x4);
static_assert(offsetof(Sexy::SWVertex, a) == 0x8);
static_assert(offsetof(Sexy::SWVertex, r) == 0xC);
static_assert(offsetof(Sexy::SWVertex, g) == 0x10);
static_assert(offsetof(Sexy::SWVertex, b) == 0x14);
static_assert(offsetof(Sexy::SWVertex, u) == 0x18);
static_assert(offsetof(Sexy::SWVertex, v) == 0x1C);

static_assert(sizeof(Sexy::ScrollbarWidget) == 0xF8);
static_assert(offsetof(Sexy::ScrollbarWidget, mUpButton) == 0x8C);
static_assert(offsetof(Sexy::ScrollbarWidget, mDownButton) == 0x90);
static_assert(offsetof(Sexy::ScrollbarWidget, mInvisIfNoScroll) == 0x94);
static_assert(offsetof(Sexy::ScrollbarWidget, mId) == 0x98);
static_assert(offsetof(Sexy::ScrollbarWidget, mValue) == 0xA0);
static_assert(offsetof(Sexy::ScrollbarWidget, mMaxValue) == 0xA8);
static_assert(offsetof(Sexy::ScrollbarWidget, mPageSize) == 0xB0);
static_assert(offsetof(Sexy::ScrollbarWidget, mHorizontal) == 0xB8);
static_assert(offsetof(Sexy::ScrollbarWidget, mButtonLength) == 0xBC);
static_assert(offsetof(Sexy::ScrollbarWidget, mPressedOnThumb) == 0xC0);
static_assert(offsetof(Sexy::ScrollbarWidget, mMouseDownThumbPos) == 0xC4);
static_assert(offsetof(Sexy::ScrollbarWidget, mMouseDownX) == 0xC8);
static_assert(offsetof(Sexy::ScrollbarWidget, mMouseDownY) == 0xCC);
static_assert(offsetof(Sexy::ScrollbarWidget, mUpdateMode) == 0xD0);
static_assert(offsetof(Sexy::ScrollbarWidget, mUpdateAcc) == 0xD4);
static_assert(offsetof(Sexy::ScrollbarWidget, mButtonAcc) == 0xD8);
static_assert(offsetof(Sexy::ScrollbarWidget, mLastMouseX) == 0xDC);
static_assert(offsetof(Sexy::ScrollbarWidget, mLastMouseY) == 0xE0);
static_assert(offsetof(Sexy::ScrollbarWidget, mScrollListener) == 0xE4);
static_assert(offsetof(Sexy::ScrollbarWidget, mThumbImage) == 0xE8);
static_assert(offsetof(Sexy::ScrollbarWidget, mBarImage) == 0xEC);
static_assert(offsetof(Sexy::ScrollbarWidget, mPagingImage) == 0xF0);

static_assert(sizeof(Sexy::SexyAutoPerf) == 0x8);
static_assert(offsetof(Sexy::SexyAutoPerf, mName) == 0x0);
static_assert(offsetof(Sexy::SexyAutoPerf, mIsStarted) == 0x4);

static_assert(sizeof(Sexy::SexyCacheData) == 0x10);
static_assert(offsetof(Sexy::SexyCacheData, mVersion) == 0x0);
static_assert(offsetof(Sexy::SexyCacheData, mHWnd) == 0x4);
static_assert(offsetof(Sexy::SexyCacheData, mCachedItemCount) == 0x8);
static_assert(offsetof(Sexy::SexyCacheData, mCacheSize) == 0xC);

static_assert(sizeof(Sexy::SexyCache) == 0x38);
static_assert(offsetof(Sexy::SexyCache, mCritSect) == 0x0);
static_assert(offsetof(Sexy::SexyCache, mSexyCacheData) == 0x18);
static_assert(offsetof(Sexy::SexyCache, mSexyCacheMessage) == 0x28);
static_assert(offsetof(Sexy::SexyCache, mAllocDataMap) == 0x2C);

static_assert(sizeof(Sexy::SexyCacheReq) == 0x304);
static_assert(offsetof(Sexy::SexyCacheReq, mFilePath) == 0x0);
static_assert(offsetof(Sexy::SexyCacheReq, mCacheName) == 0x100);
static_assert(offsetof(Sexy::SexyCacheReq, mUnknown) == 0x200);
static_assert(offsetof(Sexy::SexyCacheReq, mDataSize) == 0x300);

static_assert(sizeof(Sexy::SexyPerf) == 0x1);

static_assert(sizeof(Sexy::SingleDataElement) == 0x28);
static_assert(offsetof(Sexy::SingleDataElement, mString) == 0x8);
static_assert(offsetof(Sexy::SingleDataElement, mValue) == 0x24);

static_assert(sizeof(Sexy::SoundInstance) == 0x4);

static_assert(sizeof(Sexy::DSoundInstance) == 0x38);
static_assert(offsetof(Sexy::DSoundInstance, mSoundManagerP) == 0x4);
static_assert(offsetof(Sexy::DSoundInstance, mSourceSoundBuffer) == 0x8);
static_assert(offsetof(Sexy::DSoundInstance, mSoundBuffer) == 0xC);
static_assert(offsetof(Sexy::DSoundInstance, mAutoRelease) == 0x10);
static_assert(offsetof(Sexy::DSoundInstance, mHasPlayed) == 0x11);
static_assert(offsetof(Sexy::DSoundInstance, mReleased) == 0x12);
static_assert(offsetof(Sexy::DSoundInstance, mBasePan) == 0x14);
static_assert(offsetof(Sexy::DSoundInstance, mBaseVolume) == 0x18);
static_assert(offsetof(Sexy::DSoundInstance, mPan) == 0x20);
static_assert(offsetof(Sexy::DSoundInstance, mVolume) == 0x28);
static_assert(offsetof(Sexy::DSoundInstance, mDefaultFrequency) == 0x30);

static_assert(sizeof(Sexy::SoundManager) == 0x4);

static_assert(sizeof(Sexy::DSoundManager) == 0x30A0);
static_assert(offsetof(Sexy::DSoundManager, mSourceSounds) == 0x4);
static_assert(offsetof(Sexy::DSoundManager, mSourceFileNames) == 0x404);
static_assert(offsetof(Sexy::DSoundManager, mPrimaryBuffer) == 0x2004);
static_assert(offsetof(Sexy::DSoundManager, mSourceDataSizes) == 0x2008);
static_assert(offsetof(Sexy::DSoundManager, mBaseVolumes) == 0x2408);
static_assert(offsetof(Sexy::DSoundManager, mBasePans) == 0x2C08);
static_assert(offsetof(Sexy::DSoundManager, mPlayingSounds) == 0x3008);
static_assert(offsetof(Sexy::DSoundManager, mMasterVolume) == 0x3088);
static_assert(offsetof(Sexy::DSoundManager, mLastReleaseTick) == 0x3090);
static_assert(offsetof(Sexy::DSoundManager, mDirectSound) == 0x3094);
static_assert(offsetof(Sexy::DSoundManager, mHaveFMod) == 0x3098);

static_assert(sizeof(Sexy::SoundRes) == 0x80);
static_assert(offsetof(Sexy::SoundRes, mSoundId) == 0x6C);
static_assert(offsetof(Sexy::SoundRes, mVolume) == 0x70);
static_assert(offsetof(Sexy::SoundRes, mPanning) == 0x78);

static_assert(sizeof(SpecialGridPlacement) == 0x10);
static_assert(offsetof(SpecialGridPlacement, mPixelX) == 0x0);
static_assert(offsetof(SpecialGridPlacement, mPixelY) == 0x4);
static_assert(offsetof(SpecialGridPlacement, mGridX) == 0x8);
static_assert(offsetof(SpecialGridPlacement, mGridY) == 0xC);

static_assert(sizeof(StackWalkMiniStack) == 0x34);
static_assert(offsetof(StackWalkMiniStack, mFrameCount) == 0x0);
static_assert(offsetof(StackWalkMiniStack, mFrame) == 0x4);

static_assert(sizeof(StoreScreen) == 0x230);
static_assert(offsetof(StoreScreen, mApp) == 0x150);
static_assert(offsetof(StoreScreen, mBackButton) == 0x154);
static_assert(offsetof(StoreScreen, mPrevButton) == 0x158);
static_assert(offsetof(StoreScreen, mNextButton) == 0x15C);
static_assert(offsetof(StoreScreen, mOverlayWidget) == 0x160);
static_assert(offsetof(StoreScreen, mStoreTime) == 0x164);
static_assert(offsetof(StoreScreen, mBubbleText) == 0x168);
static_assert(offsetof(StoreScreen, mBubbleCountDown) == 0x184);
static_assert(offsetof(StoreScreen, mBubbleClickToContinue) == 0x188);
static_assert(offsetof(StoreScreen, mAmbientSpeechCountDown) == 0x18C);
static_assert(offsetof(StoreScreen, mPreviousAmbientSpeechIndex) == 0x190);
static_assert(offsetof(StoreScreen, mPage) == 0x194);
static_assert(offsetof(StoreScreen, mMouseOverItem) == 0x198);
static_assert(offsetof(StoreScreen, mHatchTimer) == 0x19C);
static_assert(offsetof(StoreScreen, mHatchOpen) == 0x1A0);
static_assert(offsetof(StoreScreen, mShakeX) == 0x1A4);
static_assert(offsetof(StoreScreen, mShakeY) == 0x1A8);
static_assert(offsetof(StoreScreen, mStartDialog) == 0x1AC);
static_assert(offsetof(StoreScreen, mEasyBuyingCheat) == 0x1B0);
static_assert(offsetof(StoreScreen, mWaitForDialog) == 0x1B1);
static_assert(offsetof(StoreScreen, mPottedPlantSpecs) == 0x1B8);
static_assert(offsetof(StoreScreen, mCoins) == 0x210);
static_assert(offsetof(StoreScreen, mDrawnOnce) == 0x22C);
static_assert(offsetof(StoreScreen, mGoToTreeNow) == 0x22D);

static_assert(sizeof(StoreScreenOverlay) == 0x8C);
static_assert(offsetof(StoreScreenOverlay, mParent) == 0x88);

static_assert(sizeof(Sexy::StringEqualNoCase) == 0x1);

static_assert(sizeof(Sexy::StringGreaterNoCase) == 0x1);

static_assert(sizeof(Sexy::StringLessNoCase) == 0x1);

static_assert(sizeof(Sexy::SysFont) == 0x20);
static_assert(offsetof(Sexy::SysFont, mHFont) == 0x14);
static_assert(offsetof(Sexy::SysFont, mApp) == 0x18);
static_assert(offsetof(Sexy::SysFont, mDrawShadow) == 0x1C);
static_assert(offsetof(Sexy::SysFont, mSimulateBold) == 0x1D);

static_assert(sizeof(Sexy::TestException) == 0x1C);
static_assert(offsetof(Sexy::TestException, mMsg) == 0x0);

static_assert(sizeof(Sexy::TextureData) == 0x44);
static_assert(offsetof(Sexy::TextureData, mTextures) == 0x0);
static_assert(offsetof(Sexy::TextureData, mPalette) == 0x10);
static_assert(offsetof(Sexy::TextureData, mWidth) == 0x14);
static_assert(offsetof(Sexy::TextureData, mHeight) == 0x18);
static_assert(offsetof(Sexy::TextureData, mTexVecWidth) == 0x1C);
static_assert(offsetof(Sexy::TextureData, mTexVecHeight) == 0x20);
static_assert(offsetof(Sexy::TextureData, mTexPieceWidth) == 0x24);
static_assert(offsetof(Sexy::TextureData, mTexPieceHeight) == 0x28);
static_assert(offsetof(Sexy::TextureData, mBitsChangedCount) == 0x2C);
static_assert(offsetof(Sexy::TextureData, mTexMemSize) == 0x30);
static_assert(offsetof(Sexy::TextureData, mMaxTotalU) == 0x34);
static_assert(offsetof(Sexy::TextureData, mMaxTotalV) == 0x38);
static_assert(offsetof(Sexy::TextureData, mPixelFormat) == 0x3C);
static_assert(offsetof(Sexy::TextureData, mImageFlags) == 0x40);

static_assert(sizeof(Sexy::TextureDataPiece) == 0xC);
static_assert(offsetof(Sexy::TextureDataPiece, mTexture) == 0x0);
static_assert(offsetof(Sexy::TextureDataPiece, mWidth) == 0x4);
static_assert(offsetof(Sexy::TextureDataPiece, mHeight) == 0x8);

static_assert(sizeof(TitleScreen) == 0xC8);
static_assert(offsetof(TitleScreen, mStartButton) == 0x8C);
static_assert(offsetof(TitleScreen, mCurBarWidth) == 0x90);
static_assert(offsetof(TitleScreen, mTotalBarWidth) == 0x94);
static_assert(offsetof(TitleScreen, mBarVel) == 0x98);
static_assert(offsetof(TitleScreen, mBarStartProgress) == 0x9C);
static_assert(offsetof(TitleScreen, mRegisterClicked) == 0xA0);
static_assert(offsetof(TitleScreen, mLoadingThreadComplete) == 0xA1);
static_assert(offsetof(TitleScreen, mTitleAge) == 0xA4);
static_assert(offsetof(TitleScreen, mQuickLoadKey) == 0xA8);
static_assert(offsetof(TitleScreen, mNeedRegister) == 0xAC);
static_assert(offsetof(TitleScreen, mNeedShowRegisterBox) == 0xAD);
static_assert(offsetof(TitleScreen, mDrawnYet) == 0xAE);
static_assert(offsetof(TitleScreen, mNeedToInit) == 0xAF);
static_assert(offsetof(TitleScreen, mPrevLoadingPercent) == 0xB0);
static_assert(offsetof(TitleScreen, mTitleState) == 0xB4);
static_assert(offsetof(TitleScreen, mTitleStateCounter) == 0xB8);
static_assert(offsetof(TitleScreen, mTitleStateDuration) == 0xBC);
static_assert(offsetof(TitleScreen, mDisplayPartnerLogo) == 0xC0);
static_assert(offsetof(TitleScreen, mLoaderScreenIsLoaded) == 0xC1);
static_assert(offsetof(TitleScreen, mApp) == 0xC4);

static_assert(sizeof(TodDSoundInstance) == 0x38);

static_assert(sizeof(TodHesitationBracket) == 0x104);
static_assert(offsetof(TodHesitationBracket, mMessage) == 0x0);
static_assert(offsetof(TodHesitationBracket, mBracketStartTime) == 0x100);

static_assert(sizeof(TodMemoryAppData) == 0x20);
static_assert(offsetof(TodMemoryAppData, mInitialized) == 0x0);
static_assert(offsetof(TodMemoryAppData, mCriticalSection) == 0x4);
static_assert(offsetof(TodMemoryAppData, mTraceHead) == 0x1C);

static_assert(sizeof(TodMemoryTrace) == 0x40);
static_assert(offsetof(TodMemoryTrace, mNext) == 0x0);
static_assert(offsetof(TodMemoryTrace, mPrev) == 0x4);
static_assert(offsetof(TodMemoryTrace, mMiniStack) == 0x8);
static_assert(offsetof(TodMemoryTrace, mBytes) == 0x3C);

static_assert(sizeof(TodParticle) == 0x9C);
static_assert(offsetof(TodParticle, mParticleEmitter) == 0x0);
static_assert(offsetof(TodParticle, mParticleDuration) == 0x4);
static_assert(offsetof(TodParticle, mParticleAge) == 0x8);
static_assert(offsetof(TodParticle, mParticleTimeValue) == 0xC);
static_assert(offsetof(TodParticle, mParticleLastTimeValue) == 0x10);
static_assert(offsetof(TodParticle, mAnimationTimeValue) == 0x14);
static_assert(offsetof(TodParticle, mVelocity) == 0x18);
static_assert(offsetof(TodParticle, mPosition) == 0x20);
static_assert(offsetof(TodParticle, mImageFrame) == 0x28);
static_assert(offsetof(TodParticle, mSpinPosition) == 0x2C);
static_assert(offsetof(TodParticle, mSpinVelocity) == 0x30);
static_assert(offsetof(TodParticle, mCrossFadeParticleID) == 0x34);
static_assert(offsetof(TodParticle, mCrossFadeDuration) == 0x38);
static_assert(offsetof(TodParticle, mParticleInterp) == 0x3C);
static_assert(offsetof(TodParticle, mParticleFieldInterp) == 0x7C);

static_assert(sizeof(TodResourceManager) == 0xCC);

static_assert(sizeof(TodWeightedArray) == 0x8);
static_assert(offsetof(TodWeightedArray, mItem) == 0x0);
static_assert(offsetof(TodWeightedArray, mWeight) == 0x4);

static_assert(sizeof(TodsHackyUnprotectedPerfTimer) == 0x18);

static_assert(sizeof(TrailDefinition) == 0x38);
static_assert(offsetof(TrailDefinition, mImage) == 0x0);
static_assert(offsetof(TrailDefinition, mMaxPoints) == 0x4);
static_assert(offsetof(TrailDefinition, mMinPointDistance) == 0x8);
static_assert(offsetof(TrailDefinition, mTrailFlags) == 0xC);
static_assert(offsetof(TrailDefinition, mTrailDuration) == 0x10);
static_assert(offsetof(TrailDefinition, mWidthOverLength) == 0x18);
static_assert(offsetof(TrailDefinition, mWidthOverTime) == 0x20);
static_assert(offsetof(TrailDefinition, mAlphaOverLength) == 0x28);
static_assert(offsetof(TrailDefinition, mAlphaOverTime) == 0x30);

static_assert(sizeof(TrailHolder) == 0x1C);
static_assert(offsetof(TrailHolder, mTrails) == 0x0);

static_assert(sizeof(TrailParams) == 0x8);
static_assert(offsetof(TrailParams, mTrailType) == 0x0);
static_assert(offsetof(TrailParams, mTrailFileName) == 0x4);

static_assert(sizeof(TrailPoint) == 0x8);
static_assert(offsetof(TrailPoint, aPos) == 0x0);

static_assert(sizeof(Trail) == 0xE8);
static_assert(offsetof(Trail, mTrailPoints) == 0x0);
static_assert(offsetof(Trail, mNumTrailPoints) == 0xA0);
static_assert(offsetof(Trail, mDead) == 0xA4);
static_assert(offsetof(Trail, mRenderOrder) == 0xA8);
static_assert(offsetof(Trail, mTrailAge) == 0xAC);
static_assert(offsetof(Trail, mTrailDuration) == 0xB0);
static_assert(offsetof(Trail, mDefinition) == 0xB4);
static_assert(offsetof(Trail, mTrailHolder) == 0xB8);
static_assert(offsetof(Trail, mTrailInterp) == 0xBC);
static_assert(offsetof(Trail, mTrailCenter) == 0xCC);
static_assert(offsetof(Trail, mIsAttachment) == 0xD4);
static_assert(offsetof(Trail, mColorOverride) == 0xD8);

static_assert(sizeof(TypingCheck) == 0x38);
static_assert(offsetof(TypingCheck, mPhrase) == 0x0);
static_assert(offsetof(TypingCheck, mRecentTyping) == 0x1C);

static_assert(sizeof(UserDialog) == 0x184);
static_assert(offsetof(UserDialog, mUserList) == 0x174);
static_assert(offsetof(UserDialog, mRenameButton) == 0x178);
static_assert(offsetof(UserDialog, mDeleteButton) == 0x17C);
static_assert(offsetof(UserDialog, mNumUsers) == 0x180);

static_assert(sizeof(Sexy::WStringLessNoCase) == 0x1);

static_assert(sizeof(Sexy::WidthCheck) == 0x8);
static_assert(offsetof(Sexy::WidthCheck, mFont) == 0x0);
static_assert(offsetof(Sexy::WidthCheck, mWidth) == 0x4);

static_assert(sizeof(Sexy::WinInetHTTPTransfer) == 0x1A4);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mSpecifiedBaseURL) == 0x4);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mSpecifiedRelURL) == 0x20);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mURL) == 0x3C);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mProto) == 0x58);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mUserName) == 0x74);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mUserPass) == 0x90);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mHost) == 0xAC);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mPort) == 0xC8);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mPath) == 0xCC);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mAction) == 0xE8);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mUserAgent) == 0x104);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mPostContentType) == 0x120);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mPostData) == 0x13C);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mFP) == 0x158);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mUsingFile) == 0x15C);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mContent) == 0x160);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mContentLength) == 0x17C);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mCurContentLength) == 0x180);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mTransferPending) == 0x184);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mThreadRunning) == 0x185);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mExiting) == 0x186);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mAborted) == 0x187);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mResult) == 0x188);
static_assert(offsetof(Sexy::WinInetHTTPTransfer, mFileCritSection) == 0x18C);

static_assert(sizeof(Sexy::BetaSupport) == 0x250);
static_assert(offsetof(Sexy::BetaSupport, mApp) == 0x4);
static_assert(offsetof(Sexy::BetaSupport, mDialogFont) == 0x8);
static_assert(offsetof(Sexy::BetaSupport, mItalicsFont) == 0xC);
static_assert(offsetof(Sexy::BetaSupport, mBoldFont) == 0x10);
static_assert(offsetof(Sexy::BetaSupport, mPeriodCount) == 0x14);
static_assert(offsetof(Sexy::BetaSupport, mHWnd) == 0x18);
static_assert(offsetof(Sexy::BetaSupport, mTextHWnd) == 0x1C);
static_assert(offsetof(Sexy::BetaSupport, mNameHWnd) == 0x20);
static_assert(offsetof(Sexy::BetaSupport, mPasswordHWnd) == 0x24);
static_assert(offsetof(Sexy::BetaSupport, mWinInetHTTPTransfer) == 0x28);
static_assert(offsetof(Sexy::BetaSupport, mAborted) == 0x1CC);
static_assert(offsetof(Sexy::BetaSupport, mDialogClosed) == 0x1CD);
static_assert(offsetof(Sexy::BetaSupport, mBetaCommentURL) == 0x1D0);
static_assert(offsetof(Sexy::BetaSupport, mDemoUploadFile) == 0x1EC);
static_assert(offsetof(Sexy::BetaSupport, mName) == 0x208);
static_assert(offsetof(Sexy::BetaSupport, mPassword) == 0x224);
static_assert(offsetof(Sexy::BetaSupport, mValidated) == 0x240);
static_assert(offsetof(Sexy::BetaSupport, mDataLogs) == 0x244);

static_assert(sizeof(Sexy::XMLElement) == 0xA4);
static_assert(offsetof(Sexy::XMLElement, mType) == 0x0);
static_assert(offsetof(Sexy::XMLElement, mSection) == 0x4);
static_assert(offsetof(Sexy::XMLElement, mValue) == 0x20);
static_assert(offsetof(Sexy::XMLElement, mValueEncoded) == 0x3C);
static_assert(offsetof(Sexy::XMLElement, mInstruction) == 0x58);
static_assert(offsetof(Sexy::XMLElement, mAttributes) == 0x74);
static_assert(offsetof(Sexy::XMLElement, mAttributesEncoded) == 0x80);
static_assert(offsetof(Sexy::XMLElement, mAttributeIteratorList) == 0x8C);
static_assert(offsetof(Sexy::XMLElement, mAttributeEncodedIteratorList) == 0x98);

static_assert(sizeof(Sexy::XMLParam) == 0x38);
static_assert(offsetof(Sexy::XMLParam, mKey) == 0x0);
static_assert(offsetof(Sexy::XMLParam, mValue) == 0x1C);

static_assert(sizeof(Sexy::XMLParser) == 0x7C);
static_assert(offsetof(Sexy::XMLParser, mFileName) == 0x20);
static_assert(offsetof(Sexy::XMLParser, mErrorText) == 0x3C);
static_assert(offsetof(Sexy::XMLParser, mLineNum) == 0x58);
static_assert(offsetof(Sexy::XMLParser, mHasFailed) == 0x5C);
static_assert(offsetof(Sexy::XMLParser, mAllowComments) == 0x5D);
static_assert(offsetof(Sexy::XMLParser, mSection) == 0x60);

static_assert(sizeof(Sexy::XYZStruct) == 0x14);
static_assert(offsetof(Sexy::XYZStruct, mX) == 0x0);
static_assert(offsetof(Sexy::XYZStruct, mY) == 0x4);
static_assert(offsetof(Sexy::XYZStruct, mU) == 0x8);
static_assert(offsetof(Sexy::XYZStruct, mV) == 0xC);
static_assert(offsetof(Sexy::XYZStruct, mDiffuse) == 0x10);

static_assert(sizeof(ZenGarden) == 0xC);
static_assert(offsetof(ZenGarden, mApp) == 0x0);
static_assert(offsetof(ZenGarden, mBoard) == 0x4);
static_assert(offsetof(ZenGarden, mGardenType) == 0x8);

static_assert(sizeof(ImageLib::Image) == 0x10);
