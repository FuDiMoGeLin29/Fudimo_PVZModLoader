#include "../PVZ/PVZ.h"
#include "../PVZ/Lawn/PoolEffect.h"
#include "../ModInterface/INewBackground.h"
#include "../PatchFunction.h"
#include "AlmanacDemo.h"
#include "AlmanacDemoAudio.h"
#include "ModAudio.h"
#include "AlmanacDemoPlan.h"
#include "ExtendedState.h"
#include "FudimoIExtraClass.h"
#include "ModManager.h"
#include "ModResourceManager.h"
#include "MiniGameManager.h"
#include "NewZombieManager.h"
#include "HookInstaller.h"
#include "GameCalls.h"
#include <memory>
#include <utility>
#include <set>
#include "AlmanacDemoObjects.inl"
#include "AlmanacDemoWorld.inl"

namespace AlmanacDemo
{
	namespace
	{
		using Sexy::Color;
		using Sexy::Graphics;
		struct Box
		{
			int x, y, w, h;
			bool Hit(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
		};

		constexpr Box guideButton{ 488, 561, 156, 33 }, panel{ 11, 77, 440, 478 };
		constexpr Box listPrev{ 34, 509, 94, 30 }, listNext{ 332, 509, 94, 30 };
		constexpr Box actions[] = {
			{ 99, 565, 89, 31 }, { 190, 565, 86, 31 }, { 278, 565, 86, 31 },
			{ 366, 565, 89, 31 }, { 457, 565, 79, 31 }, { 538, 565, 163, 31 }
		};
		constexpr Box picker{ 106, 536, 498, 26 }, apply{ 607, 536, 87, 26 };
		constexpr int visible = 8;
		constexpr Box scrollUp{ picker.x + picker.w - 24, picker.y - 31 * visible, 24, 27 };
		constexpr Box scrollDown{ scrollUp.x, picker.y - 28, 24, 27 };
		enum Action { Previous, Pause, Replay, Next, Contents, Back };
		enum class Mode { Cards, Guide, Play };
		struct View
		{
			AlmanacDialog* owner = nullptr;
			int page = 0, type = -1, active = 0, pending = 0, first = 0;
			int mouseX = -1, mouseY = -1, slide = 0;
			bool paused = false, open = false;
			Mode mode = Mode::Cards;
			std::string description;
			std::vector<Scene> scenes;
			World* world = nullptr;

			int Count() const { return (int)scenes.size(); }
			bool Multi() const { return Count() > 1; }
			int SlideX() const
			{
				int remaining = 16 - slide;
				return mode == Mode::Guide ? -456 * remaining * remaining / 256 : 0;
			}
			bool Hot(Box r) const { return r.Hit(mouseX - (r.x < panel.w ? SlideX() : 0), mouseY); }
			int Rows() const { return (std::min)(visible, Count() - first); }
			Box Row(int i) const
			{
				if (mode == Mode::Guide) return { 32, 112 + i * 49, 398, 44 };
				return { picker.x, picker.y - 31 * (Rows() - i), picker.w - (Count() > visible ? 25 : 0), 30 };
			}
			int AtRow(int x, int y) const
			{
				for (int i = 0; i < Rows(); ++i)
					if (Row(i).Hit(x - SlideX(), y)) return first + i;
				return -1;
			}
			bool Enabled(int i) const
			{
				if (i == Previous) return active > 0;
				if (i == Next) return active + 1 < Count();
				if (i == Pause) return world && !world->failed;
				return true;
			}
			int AtAction(int x, int y) const
			{
				for (int i = 0; i < (int)std::size(actions); ++i)
					if (actions[i].Hit(x, y) && Enabled(i)) return i;
				return -1;
			}
			void Scroll(int step)
			{
				first = std::clamp(first + step, 0, (std::max)(0, Count() - visible));
				if (mode == Mode::Guide) pending = std::clamp(pending, first, first + Rows() - 1);
			}
			void Reveal(int index)
			{
				first = std::clamp(index - visible / 2, 0, (std::max)(0, Count() - visible));
			}
			void Leave(Mode to)
			{
				delete std::exchange(world, nullptr);
				mode = to;
				open = paused = false;
				pending = active;
				Reveal(active);
				slide = 0;
			}
			void Run(int index)
			{
				if ((unsigned)index >= scenes.size()) return;
				Leave(Mode::Play);
				active = pending = index;
				world = new World(owner->mApp, scenes[active]);
			}
			void Act(int i)
			{
				if (!Enabled(i)) return;
				open = false;
				switch (i)
				{
				case Previous: Run(active - 1); break;
				case Pause: paused = !paused; break;
				case Replay: Run(active); break;
				case Next: Run(active + 1); break;
				case Contents: Leave(Mode::Guide); break;
				case Back: Leave(Mode::Cards); break;
				}
			}
			void TogglePicker()
			{
				if (!Multi()) return;
				open = !open;
				Reveal(pending);
			}
		} v;

		bool ready = false;
		bool Current(AlmanacDialog* d)
		{
			if (!ready || !d || d != v.owner || d->mOpenPage != v.page) return false;
			return v.page == ALMANAC_PAGE_PLANTS ? (int)d->mSelectedSeed == v.type :
				v.page == ALMANAC_PAGE_ZOMBIES && (int)d->mSelectedZombie == v.type;
		}

		void Refresh(AlmanacDialog* d)
		{
			if (Current(d)) return;
			Reset();
			if (!ready || !d || !d->mApp || !d->mApp->mPlayerInfo) return;
			bool zombie = d->mOpenPage == ALMANAC_PAGE_ZOMBIES;
			if (!zombie && d->mOpenPage != ALMANAC_PAGE_PLANTS) return;
			v.owner = d;
			v.page = d->mOpenPage;
			v.type = zombie ? (int)d->mSelectedZombie : (int)d->mSelectedSeed;
			if (v.type < 0) return;
			if (zombie && v.type < NUM_ZOMBIE_TYPES && !d->ZombieHasDescription(d->mSelectedZombie)) return;
			if (!zombie && v.type <= SEED_IMITATER && !d->mApp->SeedTypeAvailable(d->mSelectedSeed)) return;
			v.scenes = Configure(zombie, v.type);
			for (auto& s : v.scenes)
			{
				if (s.name.empty()) s.name = "状态 " + std::to_string(s.index + 1);
				else if (v.description.empty()) v.description = s.name;
			}
		}

		bool IsGuide(int x, int y)
		{
			return v.mode == Mode::Guide && x < 460 && y >= panel.y && y < 565;
		}

		bool Hover()
		{
			if (v.mode == Mode::Play)
			{
				if (v.open && (v.AtRow(v.mouseX, v.mouseY) >= 0 || (v.Count() > visible &&
					((v.first > 0 && v.Hot(scrollUp)) || (v.first + visible < v.Count() && v.Hot(scrollDown)))))) return true;
				return v.AtAction(v.mouseX, v.mouseY) >= 0 || (v.Multi() && (v.Hot(picker) || v.Hot(apply)));
			}
			if (v.Hot(guideButton)) return true;
			if (v.mode != Mode::Guide) return false;
			return v.AtRow(v.mouseX, v.mouseY) >= 0 || (v.first > 0 && v.Hot(listPrev)) ||
				(v.first + visible < v.Count() && v.Hot(listNext));
		}

		using MouseFn = void(__fastcall*)(AlmanacDialog*, void*, int, int, int);
		using InputFn = void(__fastcall*)(AlmanacDialog*, void*, int);
		MouseFn down;
		InputFn key, wheel;
		void __fastcall MouseDown(AlmanacDialog* d, void*, int x, int y, int clicks)
		{
			if (Current(d) && !v.scenes.empty() &&
				(v.mode == Mode::Play || IsGuide(x, y) || guideButton.Hit(x, y))) return;
			down(d, nullptr, x, y, clicks);
		}

		void __fastcall Wheel(AlmanacDialog* d, void*, int delta)
		{
			if (!Current(d) || v.mode == Mode::Cards) { wheel(d, nullptr, delta); return; }
			if (delta && (v.open || v.mode == Mode::Guide)) v.Scroll(delta > 0 ? -1 : 1);
		}

		void __fastcall KeyDown(AlmanacDialog* d, void*, int code)
		{
			if (!Current(d) || v.mode == Mode::Cards) { key(d, nullptr, code); return; }
			if (code == VK_ESCAPE)
			{
				if (v.open) { v.open = false; v.pending = v.active; }
				else v.Act(Back);
				return;
			}
			if (code == VK_UP || code == VK_DOWN)
			{
				v.pending = std::clamp(v.pending + (code == VK_UP ? -1 : 1), 0, v.Count() - 1);
				if (v.mode == Mode::Play && v.Multi()) v.open = true;
				v.Reveal(v.pending);
			}
			else if (code == VK_RETURN) v.Run(v.pending);
			else if (v.mode == Mode::Play)
			{
				if (code == VK_SPACE) v.Act(Pause);
				else if (code == 'R') v.Act(Replay);
				else if (code == VK_LEFT) v.Act(Previous);
				else if (code == VK_RIGHT) v.Act(Next);
			}
		}

		void Fill(Graphics* g, Box r, Color color)
		{
			g->SetColor(color);
			g->FillRect(r.x, r.y, r.w, r.h);
		}

		void Line(Graphics* g, Box r, Color color)
		{
			g->SetColor(color);
			g->DrawRect(r.x, r.y, r.w - 1, r.h - 1);
		}

		void Text(Graphics* g, Box r, const std::string& text, Color color, bool left = false)
		{
			g->PushState();
			g->ClipRect(r.x, r.y, r.w, r.h);
			std_string_PVZ str(text.c_str());
			TodDrawStringFix(g, str, r.x + (left ? 4 : r.w / 2), r.y + r.h / 2 + 6,
				Sexy::FONT_BRIANNETOD12, color, left ? DS_ALIGN_LEFT : DS_ALIGN_CENTER);
			g->PopState();
		}

		const Color cream(255, 237, 182), cocoa(72, 31, 16);
		void Button(Graphics* g, Box r, const char* text, Color color, bool enabled = true)
		{
			bool hot = enabled && v.Hot(r);
			Fill(g, r, enabled ? color : Color(49, 49, 61));
			if (hot) Fill(g, r, Color(255, 214, 110, 52));
			Line(g, r, hot ? Color(255, 224, 119) : Color(152, 145, 126));
			Fill(g, { r.x + 1, r.y + 1, r.w - 2, 1 }, Color(255, 255, 255, 42));
			Fill(g, { r.x + 1, r.y + r.h - 2, r.w - 2, 1 }, Color(0, 0, 0, 58));
			Text(g, r, text, enabled ? cream : Color(140, 142, 149));
		}

		std::string Caption(int index)
		{
			return std::to_string(index + 1) + "/" + std::to_string(v.Count()) + "   " + v.scenes[index].name;
		}

		void DrawGuide(Graphics* g)
		{
			g->PushState();
			g->Translate(v.SlideX(), 0);
			Fill(g, panel, cocoa);
			Fill(g, { 14, 80, 434, 472 }, Color(158, 77, 36));
			Line(g, { 15, 81, 432, 470 }, Color(215, 139, 72));
			Fill(g, { 21, 87, 420, 457 }, Color(96, 43, 18));
			Line(g, { 22, 88, 418, 455 }, Color(56, 23, 9));
			Text(g, { 32, 88, 398, 23 }, v.page == ALMANAC_PAGE_PLANTS ?
				"植物特性演示" : "僵尸特性演示", Color(255, 211, 126));
			for (int i = 0; i < v.Rows(); ++i)
			{
				int n = v.first + i;
				auto r = v.Row(i);
				bool hot = v.Hot(r);
				Fill(g, { r.x, r.y + 3, r.w, r.h }, Color(45, 17, 7));
				Fill(g, r, hot ? Color(179, 94, 44) : Color(139, 66, 29));
				Line(g, r, hot || n == v.pending ? Color(246, 176, 77) : Color(181, 98, 46));
				Box badge{ r.x + 8, r.y + 6, 36, 32 };
				Fill(g, badge, Color(87, 46, 22));
				Line(g, badge, Color(209, 152, 71));
				Text(g, badge, std::to_string(n + 1), cream);
				Text(g, { r.x + 50, r.y, r.w - 56, r.h }, v.scenes[n].name, cream, true);
			}
			if (v.Count() > visible)
			{
				Button(g, listPrev, "上一页", cocoa, v.first > 0);
				Button(g, listNext, "下一页", cocoa, v.first + visible < v.Count());
				Text(g, { 129, 509, 202, 30 }, std::to_string(v.first + 1) + " - " +
					std::to_string(v.first + v.Rows()) + " / " + std::to_string(v.Count()), cream);
			}
			g->PopState();
		}

		void DrawIndicators(Graphics* g, World& w)
		{
			int x, y;
			w.Anchor(x, y);
			if (w.range)
			{
				float zoom = w.s.layout.Enabled() ? w.s.layout.GetZoom() : 1.0f;
				int radius = (int)(w.range * zoom);
				int cy = y + (int)(40 * zoom);
				for (int dy = (std::max)(-radius, -cy); dy <= (std::min)(radius, 599 - cy); ++dy)
				{
					int dx = (int)std::sqrt((float)(radius * radius - dy * dy));
					int inner = std::abs(dy) >= radius - 2 ? 0 :
						(int)std::sqrt((float)((radius - 2) * (radius - 2) - dy * dy));
					Fill(g, { x - dx, cy + dy, dx * 2 + 1, 1 }, Color(255, 55, 32, 52));
					Fill(g, { x - dx, cy + dy, dx - inner + 1, 1 }, Color(241, 59, 29, 164));
					Fill(g, { x + inner, cy + dy, dx - inner + 1, 1 }, Color(241, 59, 29, 164));
				}
			}
			if (!w.hint.empty())
			{
				int h = w.detail.empty() && !w.icon ? 37 : 61;
				int top = std::clamp(y - h - 14, 5, 474);
				int left = std::clamp(x - 50, 6, 571);
				Fill(g, { left, top + 3, 220, h }, Color(38, 25, 29, 115));
				Fill(g, { left, top, 220, h }, Color(255, 253, 245));
				Line(g, { left, top, 220, h }, Color(64, 53, 37));
				if (top + h < y)
				{
					int tip = std::clamp(x - left, 10, 200);
					for (int i = 0; i < 9; ++i)
						Fill(g, { left + tip - 1, top + h - 1 + i, 15 - i, 1 }, Color(255, 253, 245));
				}
				int pad = w.icon ? 52 : 0;
				if (w.icon)
				{
					int width = w.icon->GetWidth(), height = w.icon->GetHeight();
					if (width > 0 && height > 0)
					{
						float k = 42.f / (std::max)(width, height);
						int iw = (std::max)(1, (int)(k * width)), ih = (std::max)(1, (int)(k * height));
						g->DrawImage(w.icon, left + 30 - iw / 2, top + h / 2 - ih / 2, iw, ih);
					}
				}
				Text(g, { left + 3 + pad, top + (w.detail.empty() ? h / 2 - 14 : 4), 214 - pad, 28 }, w.hint, cocoa);
				if (!w.detail.empty()) Text(g, { left + 3 + pad, top + 28, 214 - pad, 27 }, w.detail, Color(42, 91, 143));
			}
			if (w.maximum > 0)
			{
				int left = std::clamp(x - 87, 5, 621);
				int top = std::clamp(y + (w.s.actors.front().kind == ActorKind::Zombie ? 119 : 91), 28, 505);
				Fill(g, { left, top, 174, 22 }, Color(18, 18, 28, 230));
				Line(g, { left, top, 174, 22 }, Color(149, 141, 176));
				int width = (int)(166LL * w.value / w.maximum);
				if (width > 0) Fill(g, { left + 4, top + 4, width, 14 }, Color(71, 120, 33));
				Text(g, { left + 2, top, 170, 22 }, w.label + " " +
					std::to_string(w.value) + "/" + std::to_string(w.maximum), Color(255, 247, 199));
			}
			for (const auto& hit : w.damage)
			{
				int px = hit.x, py = hit.y;
				w.ToScreen(px, py);
				py -= hit.age / 2;
				auto value = std::to_string(hit.value);
				Text(g, { px - 43, py - 11, 90, 26 }, value, Color(20, 12, 11));
				Text(g, { px - 45, py - 13, 90, 26 }, value, Color(255, 249, 213));
			}
		}

		void DrawBar(Graphics* g)
		{
			Fill(g, { 94, 531, 612, 69 }, Color(20, 23, 34, 246));
			Fill(g, { 94, 531, 612, 2 }, Color(110, 115, 131));
			Fill(g, { 94, 531, (int)(612LL * v.world->frame / v.world->s.duration), 2 }, Color(252, 211, 109));
			if (v.Multi())
			{
				Fill(g, picker, Color(45, 49, 67));
				Line(g, picker, v.Hot(picker) || v.open ? cream : Color(129, 134, 156));
				Text(g, { picker.x + 6, picker.y, picker.w - 40, picker.h }, Caption(v.pending), cream, true);
				for (int i = 0; i < 6; ++i)
					Fill(g, { 581 + i, v.open ? 551 - i : 546 + i, 12 - i * 2, 1 }, cream);
				bool changed = v.pending != v.active;
				Button(g, apply, changed ? "确认切换" : "切换", changed ? Color(138, 76, 29) : Color(60, 96, 116));
			}
			else Text(g, { 104, 535, 592, 28 }, Caption(0), cream);
			const char* names[] = { "上一项", v.paused ? "继续" : "暂停", "重播", "下一项", "目录", "返回图鉴" };
			for (int i = 0; i < (int)std::size(actions); ++i)
				Button(g, actions[i], names[i], i == Pause ? Color(57, 105, 49) :
					i == Back ? Color(144, 66, 30) : Color(64, 68, 95), v.Enabled(i));
			if (v.open)
			{
				auto first = v.Row(0);
				Fill(g, { first.x - 2, first.y - 2, picker.w + 4, 31 * v.Rows() + 2 }, Color(16, 18, 28));
				for (int i = 0; i < v.Rows(); ++i)
				{
					auto r = v.Row(i);
					int index = v.first + i;
					Fill(g, r, v.Hot(r) ? Color(108, 90, 57) : v.pending == index ? Color(58, 89, 101) : Color(44, 47, 64));
					Text(g, { r.x + 6, r.y, r.w - (index == v.active ? 83 : 15), r.h }, Caption(index), cream, true);
					if (index == v.active)
						Text(g, { r.x + r.w - 74, r.y, 70, r.h }, "当前", Color(180, 244, 176));
				}
				if (v.Count() > visible)
				{
					for (Box arrow : { scrollUp, scrollDown })
					{
						bool up = arrow.y == scrollUp.y;
						bool enabled = up ? v.first > 0 : v.first + visible < v.Count();
						Fill(g, arrow, v.Hot(arrow) && enabled ? Color(102, 91, 67) : Color(61, 64, 81));
						for (int i = 0; i < 6; ++i)
							Fill(g, { arrow.x + 6 + i, arrow.y + (up ? 16 - i : 10 + i), 12 - 2 * i, 1 },
								enabled ? cream : Color(139, 143, 158));
					}
					int h = scrollDown.y - scrollUp.y - scrollUp.h;
					int bar = (std::max)(12, (int)((long long)h * visible / v.Count()));
					Fill(g, { scrollUp.x + 9, scrollUp.y + scrollUp.h +
						(int)((long long)v.first * (h - bar) / (v.Count() - visible)), 6, bar }, cream);
				}
			}
		}
	}

	bool Init()
	{
		using namespace HookAsm;
		DataArrayHooks::Installer hooks;
		// Skip the ordinary HUD entries before their arguments are pushed.
		for (int addr : { 0x4172B6, 0x4172E0, 0x4172EE })
			hooks.Add(addr, [](Register& r) {
				if (gBoard && gBoard == *(Board**)(r.ebp + 8)) r.eip = 0x41732E;
			});
		hooks.Add(0x413400, [](Register& r) {
			if (gBoard && gBoard == *(Board**)(r.esp + 4)) r.eip = Asm_Ret(8);
		});
		if (!hooks.Finish()) return false;
		down = (MouseFn)ReadMemoryType<uintptr_t>(0x655698);
		key = (InputFn)ReadMemoryType<uintptr_t>(0x655680);
		wheel = (InputFn)ReadMemoryType<uintptr_t>(0x6556AC);
		WriteMemoryType(0x655698, (uintptr_t)&MouseDown);
		WriteMemoryType(0x655680, (uintptr_t)&KeyDown);
		WriteMemoryType(0x6556AC, (uintptr_t)&Wheel);
		ready = true;
		return true;
	}

	const char* Description(bool zombie, int type)
	{
		if (type != v.type || (v.page == ALMANAC_PAGE_ZOMBIES) != zombie) return "";
		return v.description.c_str();
	}

	bool GuideOpen(AlmanacDialog* d) { return Current(d) && v.mode == Mode::Guide; }
	bool Showing(AlmanacDialog* d) { return Current(d) && v.mode == Mode::Play; }

	void Reset()
	{
		delete std::exchange(v.world, nullptr);
		v = {};
	}

	void Update(AlmanacDialog* d)
	{
		Refresh(d);
		if (v.scenes.empty()) return;
		auto app = d->mApp;
		if (app->mWidgetManager)
		{
			v.mouseX = app->mWidgetManager->mLastMouseX - d->mX;
			v.mouseY = app->mWidgetManager->mLastMouseY - d->mY;
		}
		if (v.mode == Mode::Guide && v.slide < 16) ++v.slide;
		if (v.world)
		{
			bool paused = v.paused || v.open || v.world->failed;
			v.world->SetPaused(paused);
			if (!paused)
			{
				v.world->Tick();
				if (v.world->frame >= v.world->s.duration)
				{
					int selected = v.pending;
					v.Run(v.active);
					v.pending = selected;
				}
			}
			d->MarkDirty();
		}
		if (Hover()) app->SetCursor(Sexy::CURSOR_HAND);
		else if (v.world || IsGuide(v.mouseX, v.mouseY)) app->SetCursor(Sexy::CURSOR_POINTER);
	}

	void Draw(AlmanacDialog* d, Graphics* g)
	{
		if (!Current(d) || v.scenes.empty()) return;
		g->PushState();
		if (v.world)
		{
			v.world->Render(g);
			DrawIndicators(g, *v.world);
			if (v.world->failed || v.paused)
			{
				Fill(g, { 238, 18, 324, 35 }, Color(23, 25, 36, 219));
				Text(g, { 238, 18, 324, 35 }, v.world->failed ? "部分对象无法创建，请检查配置" : "已暂停", cream);
			}
			DrawBar(g);
		}
		else
		{
			if (v.mode == Mode::Guide) DrawGuide(g);
			Button(g, guideButton, v.mode == Mode::Guide ? "收起指南" : "相关指南",
				v.page == ALMANAC_PAGE_PLANTS ? Color(128, 63, 26) : Color(51, 75, 59));
		}
		g->PopState();
	}

	bool MouseUp(AlmanacDialog* d, int x, int y, int clicks)
	{
		if (!Current(d) || v.scenes.empty()) return false;
		if (clicks < 0)
		{
			if (v.open) v.open = false;
			else if (v.mode != Mode::Cards) v.Act(Back);
			else return false;
			return true;
		}
		if (v.mode == Mode::Play)
		{
			if (v.open)
			{
				if (v.Count() > visible && x >= scrollUp.x && x < scrollUp.x + scrollUp.w &&
					y >= scrollUp.y && y < picker.y)
				{
					if (scrollUp.Hit(x, y)) v.Scroll(-1);
					else if (scrollDown.Hit(x, y)) v.Scroll(1);
					else v.Scroll(y < v.Row(v.Rows() / 2).y ? -visible : visible);
					return true;
				}
				int index = v.AtRow(x, y);
				if (index >= 0) v.pending = index;
				v.open = false;
				if (index < 0 && !apply.Hit(x, y) && v.AtAction(x, y) < 0) return true;
			}
			if (v.Multi() && picker.Hit(x, y)) v.TogglePicker();
			else if (v.Multi() && apply.Hit(x, y)) v.Run(v.pending);
			else
			{
				int i = v.AtAction(x, y);
				if (i < 0) return true;
				v.Act(i);
			}
		}
		else if (guideButton.Hit(x, y)) v.Leave(v.mode == Mode::Guide ? Mode::Cards : Mode::Guide);
		else if (IsGuide(x, y))
		{
			int index = v.AtRow(x, y);
			if (index >= 0) v.Run(index);
			else if (listPrev.Hit(x - v.SlideX(), y)) v.Scroll(-visible);
			else if (listNext.Hit(x - v.SlideX(), y)) v.Scroll(visible);
			else return true;
		}
		else if (v.mode == Mode::Guide && x >= 196 && x < 460) return true;
		else return false;
		d->mApp->PlaySample(Sexy::SOUND_TAP);
		d->MarkDirty();
		return true;
	}
}
