#pragma once

// 「起伏的草坪」「层峦草坪」中按 F6 取放标尺。左键切换读数，右键或 Esc 放下。
namespace CursorExample
{
	CursorType gRuler = CURSOR_TYPE_INVALID;
	Sexy::Font* gTitleFont = nullptr;
	Sexy::Font* gValueFont = nullptr;

	class Ruler : public INewCursor
	{
		bool mDetails = false;

	public:
		const char* GetTypeId() override { return "GridRuler"; }
		void OnPickedUp(CursorObject*) override { mDetails = false; }

		bool MouseDown(const CursorContext& c, int) override
		{
			if (c.mOnLawn) mDetails = !mDetails;
			return true;
		}

		void DrawPreview(const CursorContext& c, Sexy::Graphics* g) override
		{
			// 预览原点已经是格子左上角。把上下两边按坡面分段，框架负责镜头缩放。
			const auto& tile = c.mCell;
			g->SetColor(Sexy::Color(255, 232, 100, 190));
			for (int x = 0; x < tile.mWidth; x += 4)
			{
				int w = (std::min)(4, tile.mWidth - x);
				int y = (tile.mRightY - tile.mY) * x / tile.mWidth;
				g->FillRect(x, y, w, 3);
				g->FillRect(x, y + tile.mHeight - 3, w, 3);
			}
			g->FillRect(0, 0, 3, tile.mHeight);
			g->FillRect(tile.mWidth - 3, tile.mRightY - tile.mY, 3, tile.mHeight);
		}

		void Draw(const CursorContext& c, Sexy::Graphics* g) override
		{
			// 工具本体按固定像素绘制，滚轮缩放地图时保持文字清晰。
			g->SetColor(Sexy::Color(33, 44, 23));
			g->FillRect(-10, -2, 21, 5);
			g->FillRect(-2, -10, 5, 21);
			g->SetColor(Sexy::Color(255, 241, 119));
			g->FillRect(-9, -1, 19, 3);
			g->FillRect(-1, -9, 3, 19);
			if (!c.mOnLawn) return;
			auto font = mDetails ? gValueFont : gTitleFont;
			if (!font) font = gValueFont ? gValueFont : gTitleFont;
			if (!font) return;

			auto b = c.mBoard;
			const int col = c.mCell.mCol, row = c.mCell.mRow;
			char text[96];
			if (mDetails)
			{
				// 通过 Board 的原成员名读取扩展格。带联动逻辑的元素先转成实际类型再传给可变参数。
				GridSquareType ground = b->mGridSquareType[col][row];
				int look = b->mGridCelLook[col][row];
				int dx = b->mGridCelOffset[col][row][0], dy = b->mGridCelOffset[col][row][1];
				int fog = b->mGridCelFog[col][row];
				sprintf_s(text, "G%d  L%d  (%d,%d)  F%d", (int)ground, look, dx, dy, fog);
			}
			else sprintf_s(text, "C%d   R%d", col + 1, row + 1);

			std_string_PVZ label(text);
			int width = font->StringWidthFix(label) + 16;
			int height = font->GetHeight() + 10;
			int x = c.mX + width + 15 < 800 ? 13 : -width - 13;
			int y = c.mY + height + 15 < 600 ? 13 : -height - 13;
			g->SetColor(Sexy::Color(30, 46, 23, 225));
			g->FillRect(x, y, width, height);
			g->SetFont(font);
			g->SetColor(Sexy::Color(255, 242, 174));
			g->DrawStringFix(label, x + 8, y + 5 + font->GetAscent());
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		static Ruler tool;
		gRuler = registry->RegisterNewCursor(&tool);
		SysFontSettings settings;
		settings.mPointSize = 11;
		settings.mBold = true;
		return gRuler != CURSOR_TYPE_INVALID &&
			registry->RegisterNewFont("FONT_FUDIMO_RULER", gTitleFont) &&
			registry->RegisterNewSysFont("Arial", gValueFont, settings);
	}
}
