#pragma once
#include "../PVZForward.h"
#include "Color.h"
#include "Rect.h"
#include "Font.h"
#include "Image.h"
namespace Sexy
{
	class Font;
	class SexyMatrix3;
	class Transform;

	const int MAX_TEMP_SPANS = 8192;

	struct Edge
	{
		double mX;
		double mDX;
		int i;
		double b;
	};

	class Graphics;

	class GraphicsState
	{
	public:
		Image* mDestImage;
		float					mTransX;
		float					mTransY;
		float					mScaleX;
		float					mScaleY;
		float					mScaleOrigX;
		float					mScaleOrigY;
		Rect					mClipRect;
		Color					mColor;
		Font* mFont;
		int						mDrawMode;
		bool					mColorizeImages;
		bool					mFastStretch;
		bool					mWriteColoredString;
		bool					mLinearBlend;
		bool					mIs3D;

	public:
		//void					CopyStateFrom(const GraphicsState* theState);

public:
	void CopyStateFrom(const Sexy::GraphicsState* theState);  // 0x586920
};

	class GraphicsStateList
	{
	public:
		uint8_t data[0x0C];
	};

	class Graphics : public GraphicsState
	{
	public:
		enum
		{
			DRAWMODE_NORMAL,
			DRAWMODE_ADDITIVE
		};

		Edge* mPFActiveEdgeList;
		int						mPFNumActiveEdges;
		static const Point* mPFPoints;
		int						mPFNumVertices;

		GraphicsStateList		mStateStack;
	public:
		Graphics(const Graphics& theGraphics);
		Graphics(Image* theDestImage = nullptr);
		virtual ~Graphics();
		void Translate(int theTransX, int theTransY);
		void SetScale(float theScaleX, float theScaleY, float theOrigX, float theOrigY);
		void SetColorizeImages(bool colorizeImages);
		bool GetColorizeImages();
		void SetColor(const Color& theColor);
		Color& GetColor();
		void SetDrawMode(int theDrawMode);
		int GetDrawMode();
		void DrawImage(Image* theImage, int theX, int theY);
		void DrawImage(Image* theImage, int theX, int theY, const Rect& theSrcRect);
		void DrawImage(Image* theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight);
		void DrawImage(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect);
		void DrawImageMirror(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, bool mirror);
		void DrawImageMirror(Image* theImage, int theX, int theY, bool mirror);
		void DrawImageMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, bool mirror);
		void DrawRect(int theX, int theY, int theWidth, int theHeight);
		void FillRect(int theX, int theY, int theWidth, int theHeight);
		void PushState();
		void PopState();
		void DrawTrianglesTex(Image* theTexture, const TriVertex theVertices[][3], int theNumTriangles);

public:
	Sexy::Graphics* Create();  // 0x586C30
	Sexy::Font* GetFont();  // 0x586CA0
	void SetFont(Sexy::Font* theFont);  // 0x586CB0
	void SetFastStretch(bool fastStretch);  // 0x586D30
	void SetLinearBlend(bool linear);  // 0x586D40
	void FillRect(const Sexy::Rect& theRect);  // 0x586DC0
	void DrawRect(const Sexy::Rect& theRect);  // 0x586EF0
	bool DrawLineClipHelper(double* theStartX, double* theStartY, double* theEndX, double* theEndY);  // 0x586F10
	void DrawLine(int theStartX, int theEndX, int theEndY);  // 0x587080
	[[deprecated("Use StringWidthFix")]]
	int StringWidth(const SexyString& theString);
	[[deprecated("Use DrawStringFix")]]
	void DrawString(const std_string_PVZ& theString, int theX, int theY);  // 0x587120
	void DrawImageF(Sexy::Image* theImage, float theX, float theY);  // 0x587630
	void DrawImageF(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect);  // 0x5876B0
	void ClearClipRect();  // 0x587760
	void SetClipRect(int theX, int theY, int theWidth, int theHeight);  // 0x587790
	void SetClipRect(const Sexy::Rect& theRect);  // 0x587820
	void ClipRect(int theX, int theY, int theWidth, int theHeight);  // 0x587840
	void DrawImageBox(const Sexy::Rect& theDestRect, Sexy::Image* theComponentImage);  // 0x587900
	void DrawImageBox(const Sexy::Rect& theSrcRect, const Sexy::Rect& theDestRect, Sexy::Image* theComponentImage);  // 0x587930
	void DrawImageCel(Sexy::Image* theImageStrip, int theX, int theY, int theCel);  // 0x587E50
	void DrawImageCel(Sexy::Image* theImageStrip, int theX, int theY, int theCelCol, int theCelRow);  // 0x587E80
	[[deprecated("Use WriteStringFix")]]
	int WriteString(const std_string_PVZ& theString, int theX, int theY, int theWidth, int theJustification, bool drawString, int theOffset, int theLength, int theOldColor);  // 0x587EF0
	[[deprecated("Use WriteWordWrappedFix")]]
	int WriteWordWrapped(const Sexy::Rect& theRect, const std_string_PVZ& theLine, int theLineSpacing, int theJustification);  // 0x588310
	[[deprecated("Use DrawStringWordWrappedFix")]]
	int DrawStringWordWrapped(const std_string_PVZ& theLine, int theX, int theY);  // 0x5886B0
	[[deprecated("Use GetWordWrappedHeightFix")]]
	int GetWordWrappedHeight(int theWidth, const std_string_PVZ& theLine, int aLineSpacing);  // 0x588700

	// Justification: -1 left, 0 center, 1 right. Offsets and lengths are in bytes.
	int StringWidthFix(const SexyString& theString);
	void DrawStringFix(const SexyString& theString, int theX, int theY);
	int WriteStringFix(const SexyString& theString, int theX, int theY, int theWidth = -1, int theJustification = -1, bool drawString = true, int theOffset = 0, int theLength = -1, int theOldColor = -1);
	int WriteWordWrappedFix(const Rect& theRect, const SexyString& theLine, int theLineSpacing = -1, int theJustification = -1);
	int DrawStringWordWrappedFix(const SexyString& theLine, int theX, int theY, int theWrapWidth = -1, int theLineSpacing = -1, int theJustification = -1);
	int GetWordWrappedHeightFix(int theWidth, const SexyString& theLine, int theLineSpacing = -1);
};
}

namespace Sexy
{
class GraphicsAutoState
{
public:
	Graphics* mG;	// +0x0

	explicit GraphicsAutoState(Graphics* theG);
	~GraphicsAutoState();
	GraphicsAutoState(const GraphicsAutoState&) = delete;
	GraphicsAutoState& operator=(const GraphicsAutoState&) = delete;
};
}

[[deprecated("Use WriteWordWrappedHelperFix")]]
int WriteWordWrappedHelper(Sexy::Graphics* g, const std_string_PVZ& theString, int theX, int theY, int theWidth, int theJustification, int theOffset, int theLength, int theOldColor, int theMaxChars);  // 0x5882C0
int WriteWordWrappedHelperFix(Sexy::Graphics* g, const SexyString& theString, int theX, int theY, int theWidth, int theJustification, int theOffset, int theLength, int theOldColor, int theMaxChars);
