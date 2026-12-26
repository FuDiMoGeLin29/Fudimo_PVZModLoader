#include "TodStringFile.h"
#include "TodTextLayout.h"
#include "../SexyAppFramework/Font.h"
#include "../SexyAppFramework/MemoryImage.h"
#include "../SexyAppFramework/SexyMatrix.h"
#include <Windows.h>
#include <algorithm>
#include <climits>
#include <cstring>

using namespace Sexy;

namespace
{
	// PVZSDLRender's FreeType font draws into the active SDL target even if
	// Graphics points to a MemoryImage. Only that font needs an SDL target.
	// Resolve the optional SDL3 API from the already loaded patch. A stock
	// game or another Mod's Font must keep using its own virtual DrawString.
	struct TextRenderer
	{
		struct Vertex
		{
			float x, y;
			float r, g, b, a;
			float u, v;
		};

		template<class Function>
		static Function Find(const char* name)
		{
			HMODULE sdl = GetModuleHandleW(L"SDL3.dll");
			return sdl ? reinterpret_cast<Function>(GetProcAddress(sdl, name)) : nullptr;
		}

		using Target = void*;
		using Renderer = void*;
		Target (*GetTarget)(Renderer) = Find<decltype(GetTarget)>("SDL_GetRenderTarget");
		bool (*SetTarget)(Renderer, Target) = Find<decltype(SetTarget)>("SDL_SetRenderTarget");
		Target (*Create)(Renderer, unsigned, int, int, int) = Find<decltype(Create)>("SDL_CreateTexture");
		void (*Destroy)(Target) = Find<decltype(Destroy)>("SDL_DestroyTexture");
		bool (*SetBlend)(Target, unsigned) = Find<decltype(SetBlend)>("SDL_SetTextureBlendMode");
		bool (*Clear)(Renderer) = Find<decltype(Clear)>("SDL_RenderClear");
		bool (*GetColor)(Renderer, float*, float*, float*, float*) = Find<decltype(GetColor)>("SDL_GetRenderDrawColorFloat");
		bool (*SetColor)(Renderer, float, float, float, float) = Find<decltype(SetColor)>("SDL_SetRenderDrawColorFloat");
		bool (*HasClip)(Renderer) = Find<decltype(HasClip)>("SDL_RenderClipEnabled");
		bool (*GetClip)(Renderer, Rect*) = Find<decltype(GetClip)>("SDL_GetRenderClipRect");
		bool (*SetClip)(Renderer, const Rect*) = Find<decltype(SetClip)>("SDL_SetRenderClipRect");
		bool (*Geometry)(Renderer, Target, const Vertex*, int, const int*, int) = Find<decltype(Geometry)>("SDL_RenderGeometry");

		static Renderer ForFont(Font* font)
		{
			HMODULE patch = GetModuleHandleW(L"gdi42.dll");
			if (!patch) return nullptr;
			const void* table;
			std::memcpy(&table, font, sizeof table);
			MEMORY_BASIC_INFORMATION memory = {};
			if (!VirtualQuery(table, &memory, sizeof memory) || memory.AllocationBase != patch) return nullptr;
			auto get = reinterpret_cast<Renderer(*)()>(GetProcAddress(patch, "GetSDLRenderer"));
			return get ? get() : nullptr;
		}

		bool Draw(Renderer renderer, Graphics* g, Font* font, const SexyString& text, const Color& color,
			const SexyMatrix3& matrix, int x, int y, int width, int height) const
		{
			if (!GetTarget || !SetTarget || !Create || !Destroy || !SetBlend || !Clear || !GetColor || !SetColor ||
				!HasClip || !GetClip || !SetClip || !Geometry) return false;

			// SDL3 SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET. Glyphs
			// drawn onto transparent black already contain premultiplied RGB.
			const unsigned argb8888 = 0x16362004u;
			const unsigned blend = g->mDrawMode == Graphics::DRAWMODE_ADDITIVE ? 0x20u : 0x10u;
			Target aTarget = GetTarget(renderer);
			Rect aClip;
			bool clipped = HasClip(renderer);
			float r, green, b, a;
			if ((clipped && !GetClip(renderer, &aClip)) || !GetColor(renderer, &r, &green, &b, &a)) return false;
			Target texture = Create(renderer, argb8888, 2, width, height);
			if (!texture) return false;
			if (!SetBlend(texture, blend) || !SetTarget(renderer, texture))
			{
				Destroy(texture);
				return false;
			}
			bool drawn = SetColor(renderer, 0, 0, 0, 0) && Clear(renderer);
			if (drawn)
			{
				Graphics scratch(*g);
				scratch.mTransX = scratch.mTransY = 0;
				scratch.mScaleX = scratch.mScaleY = 1;
				scratch.mClipRect = Rect(0, 0, width, height);
				scratch.mDrawMode = Graphics::DRAWMODE_NORMAL;
				font->DrawStringFix(&scratch, x, y, text, color, scratch.mClipRect);
			}
			SetTarget(renderer, aTarget);
			SetColor(renderer, r, green, b, a);
			if (drawn)
			{
				auto point = [&](float u, float v) -> Vertex
				{
					float px = u * width - x, py = v * height - y;
					return { matrix.m00 * px + matrix.m01 * py + matrix.m02,
						matrix.m10 * px + matrix.m11 * py + matrix.m12, 1, 1, 1, 1, u, v };
				};
				Vertex vertices[] = { point(0, 0), point(1, 0), point(1, 1), point(0, 1) };
				const int indices[] = { 0, 1, 2, 0, 2, 3 };
				drawn = SetClip(renderer, &g->mClipRect) && Geometry(renderer, texture, vertices, 4, indices, 6);
				SetClip(renderer, clipped ? &aClip : nullptr);
			}
			Destroy(texture);
			return drawn;
		}
	};
}

// TodBltMatrix transforms around the center of a source image. Text matrices
// are anchored on the left end of the baseline.
void TodDrawStringMatrixFix(Graphics* g, Font* theFont, const SexyMatrix3& theMatrix, const SexyString& theString, const Color& theColor)
{
	if (!g || !g->mDestImage || !theFont || g->mClipRect.mWidth <= 0 || g->mClipRect.mHeight <= 0) return;
	SexyString aText = TodStringTranslateFix(theString);
	if (!*aText.c_str()) return;

	theFont = TodText::ResolveFont(theFont);
	int aWidth = theFont->StringWidthFix(aText);
	int aHeight = theFont->GetHeight();
	if (aWidth <= 0 || aHeight <= 0 || aHeight > 4096 || aWidth > INT_MAX - 2 * aHeight) return;
	int aBorder = aHeight / 2;
	int aBaseline = aBorder + theFont->GetAscent();
	int aFullWidth = aWidth + 2 * aBorder;
	int aFullHeight = aHeight + 2 * aBorder;
	auto renderer = TextRenderer::ForFont(theFont);

	// Limit the texture size, not the number of visible glyphs.
	for (int x = 0; x < aFullWidth; )
	{
		int w = (std::min)(aFullWidth - x, 2048);
		if (renderer)
		{
			static const TextRenderer api;
			if (!api.Draw(renderer, g, theFont, aText, theColor, theMatrix, aBorder - x, aBaseline, w, aFullHeight))
			{
				// A renderer without target textures can still draw the full label.
				if (!x) theFont->DrawStringFix(g, (int)(theMatrix.m02 - g->mTransX), (int)(theMatrix.m12 - g->mTransY),
					aText, theColor, g->mClipRect);
				return;
			}
		}
		else
		{
			MemoryImage aImage;
			aImage.Create(w, aFullHeight);
			{
				Graphics aGraphics(&aImage);
				theFont->DrawStringFix(&aGraphics, aBorder - x, aBaseline, aText, theColor, aGraphics.mClipRect);
			}
			float dx = x + w * 0.5f - aBorder;
			float dy = aFullHeight * 0.5f - aBaseline;
			SexyMatrix3 aTransform = theMatrix;
			aTransform.m02 += theMatrix.m00 * dx + theMatrix.m01 * dy;
			aTransform.m12 += theMatrix.m10 * dx + theMatrix.m11 * dy;
			TodBltMatrix(g, &aImage, aTransform, g->mClipRect, Color::White, g->mDrawMode, Rect(0, 0, w, aFullHeight));
		}
		x += w;
	}
}
