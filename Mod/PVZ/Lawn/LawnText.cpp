#include "AwardScreen.h"
#include "GameButton.h"
#include "LawnApp.h"
#include "MessageWidget.h"
#include "Resources.h"
#include "ToolTipWidget.h"
#include "../TodLib/TodStringFile.h"
#include "../TodLib/TodTextLayout.h"

using namespace Sexy;

void DrawStoneButtonFix(Graphics* g, int x, int y, int theWidth, int theHeight,
	bool isDown, bool isHighLighted, const SexyString& theLabel)
{
	if (!g) return;
	Font* font = GetFontById(FONT_DWARVENTODCRAFT18GREENINSET_ID);
	if (!font || (isHighLighted && !GetFontById(FONT_DWARVENTODCRAFT18BRIGHTGREENINSET_ID))) return;

	// Keep 1051's stone tiles, press offset and choice of bright/normal font.
	GraphicsAutoState state(g);
#pragma warning(suppress: 4996)
	DrawStoneButton(g, x, y, theWidth, theHeight, isDown, isHighLighted, "");
	SexyString label = TodStringTranslateFix(theLabel);
	int ascent = font->GetAscent();
	int left = x + isDown + (theWidth - font->StringWidthFix(label)) / 2 + 1;
	int baseline = y + isDown + (theHeight - ascent / 6 - 1 + ascent) / 2 - 4;
	g->DrawStringFix(label, left, baseline);
}

void AwardScreen::DrawBottomFix(Graphics* g, const SexyString& theTitle, const SexyString& theAward, const SexyString& theMessage)
{
	if (!g) return;
	if (auto background = GetImageById(IMAGE_AWARDSCREEN_BACK_ID))
		g->DrawImage(background, 0, 0);
	TodDrawStringFix(g, theTitle, 400, 58, GetFontById(FONT_DWARVENTODCRAFT24_ID), Color(213, 159, 43), DS_ALIGN_CENTER);
	TodDrawStringFix(g, theAward, 400, 326, GetFontById(FONT_DWARVENTODCRAFT18YELLOW_ID), Color::White, DS_ALIGN_CENTER);
	TodDrawStringWarppedFix(g, theMessage, Rect(285, 360, 230, 90), FONT_BRIANNETOD16, Color(40, 50, 90), DS_ALIGN_CENTER_VERTICAL_MIDDLE);
}

namespace
{
	// Size and draw the very same lines. The title and warning can also be
	// wider than the screen, so wrap them before deriving the body width.
	void LayoutToolTip(ToolTipWidget& tip, Graphics* g)
	{
		Font* title = TodText::ResolveFont(GetFontById(FONT_TINYBOLD_ID));
		Font* body = TodText::ResolveFont(GetFontById(FONT_PICO129_ID));
		if (!title || !body) return;
		int left = (std::max)(0, tip.mMinLeft);
		int bottom = (std::min)(600, tip.mMaxBottom);
		int limit = 800 - left - 10;
		if (limit <= 0 || bottom <= 0) return;

		struct Row
		{
			Font* font;
			Color color;
			SexyString text;
			int width;
		};
		std::vector<Row> rows;
		int width = 0, height = 4;
		auto append = [&](Font* font, const Color& color, const SexyString& text, int wrap)
		{
			auto lines = TodText::Wrap(text.c_str(), wrap,
				[&](const std::string& s) { return font->StringWidthFix(s.c_str()); });
			for (const auto& s : lines)
			{
				int w = font->StringWidthFix(s.c_str());
				rows.push_back({ font, color, s.c_str(), w });
				width = (std::max)(width, w);
				height += font->GetHeight() + 2;
			}
		};
		append(title, Color::Black, tip.mTitle, limit);
		bool flash = tip.mWarningFlashCounter > 0 && tip.mWarningFlashCounter % 20 < 10;
		append(body, flash ? Color::Black : Color(255, 0, 0), tip.mWarningText, limit);
		tip.mGetsLinesWidth = (std::min)(limit, (std::max)(100, width - 30));
		append(body, Color::Black, tip.mLabel, tip.mGetsLinesWidth);
		tip.mWidth = (std::min)(limit, width) + 10;
		tip.mHeight = height;
		if (!g) return;

		int x = tip.mX - (tip.mCenter ? tip.mWidth / 2 : 0);
		int y = tip.mY;
		x = (std::max)(left, (std::min)(x + (int)g->mTransX, 800 - tip.mWidth)) - (int)g->mTransX;
		y = (std::max)(0, (std::min)(y + (int)g->mTransY, bottom - tip.mHeight)) - (int)g->mTransY;
		GraphicsAutoState state(g);
		g->ClipRect(x, y, tip.mWidth, (std::min)(height, bottom));
		g->SetColor(Color(255, 255, 200));
		g->FillRect(x, y, tip.mWidth, height);
		g->SetColor(Color::Black);
		g->DrawRect(x, y, tip.mWidth - 1, height - 1);
		y += 2;
		for (const auto& row : rows)
		{
			int rowX = x + (tip.mWidth - row.width) / 2;
			row.font->DrawStringFix(g, rowX, y + row.font->GetAscent(), row.text, row.color, g->mClipRect);
			y += row.font->GetHeight() + 2;
		}
	}
}

void ToolTipWidget::CalculateSizeFix()
{
	LayoutToolTip(*this, nullptr);
}

void ToolTipWidget::DrawFix(Graphics* g)
{
	if (mVisible && g) LayoutToolTip(*this, g);
}

void MessageWidget::DrawReanimatedTextFix(Graphics* g, Font* theFont, const Color& theColor, float thePosY)
{
	if (!g || !theFont || !mApp || mReanimType == REANIM_NONE) return;
	std::string label(mLabel, strnlen(mLabel, sizeof mLabel));
	const UINT cp = GetACP();

	// 1051 indexes animations by byte. Retain the existing IDs and timing,
	// taking a complete character and its first animation at each step.
	for (size_t start = 0; start < label.size(); )
	{
		size_t end = label.find_first_of("\r\n", start);
		if (end == std::string::npos) end = label.size();
		float origin = -0.5f * theFont->StringWidthFix(label.substr(start, end - start).c_str());
		for (size_t i = start; i < end; )
		{
			size_t j = TodText::Next(label, i, cp);
			auto anim = mApp->ReanimationTryToGet(mTextReanimID[i]);
			if (!anim || !anim->mDefinition || anim->mDefinition->mTrackCount <= 2) return;
			ReanimatorTransform transform;
			anim->GetCurrentTransform(2, &transform);
			int alpha = (int)(theColor.mAlpha * transform.mAlpha + 0.5f);
			if (alpha <= 0) return;
			Color color = theColor;
			color.mAlpha = (std::min)(alpha, 255);
			float x = origin + theFont->StringWidthFix(label.substr(start, i - start).c_str());
			if (mReanimType == REANIM_TEXT_FADE_ON && mDisplayTime - mDuration < mSlideOffTime)
				x *= 2.0f - anim->mAnimTime;
			transform.mTransX += x;
			transform.mTransY += anim->mOverlayMatrix.m12 + thePosY - 300.0f;
			SexyMatrix3 matrix;
			Reanimation::MatrixFromTransform(transform, matrix);
			TodDrawStringMatrixFix(g, theFont, matrix, label.substr(i, j - i).c_str(), color);
			i = j;
		}
		start = end + 1;
	}
}
