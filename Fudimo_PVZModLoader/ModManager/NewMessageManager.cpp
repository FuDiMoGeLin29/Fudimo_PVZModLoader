#include "../PVZ/PVZ.h"
#include "NewMessageManager.h"
#include "HookInstaller.h"

namespace NewMessageManager
{
	static std::vector<MessageStyle> gBases;
	static MessageStyle Base(MessageStyle type)
	{
		return gStyles.Find(type) ? gBases[type - FIRST_STYLE] : type;
	}

	MessageStyle Register(INewMessageStyle* style, ModInformation* mod)
	{
		if (!mod || !style || style->GetVTableVersion() != 1) return MESSAGE_STYLE_OFF;
		ModResourceFiles::Scope scope(*mod);
		auto base = style->GetBaseStyle();
		if (base <= MESSAGE_STYLE_OFF || base >= FIRST_STYLE) return MESSAGE_STYLE_OFF;
		int type = gStyles.Register(mod, style);
		if (type < 0) return MESSAGE_STYLE_OFF;
		gBases.push_back(base);
		return (MessageStyle)type;
	}

	AdviceType Register(INewAdvice* advice, ModInformation* mod)
	{
		return (AdviceType)gAdvice.Register(mod, advice);
	}

	bool* Displayed(Board* b, int type)
	{
		if (!b || type < 0) return nullptr;
		if (type < NUM_ADVICE_TYPES) return &b->mHelpDisplayed[type];
		return gBoard == b && gAdvice.Find(type) ? &gDisplayed[type] : nullptr;
	}

	static void __stdcall LimitText(HookAsm::Register& r)
	{
		// SetLabel 已经翻译了字符串。1051 的两个目标缓冲区都只有 128 字节。
		auto text = (std_string_PVZ*)(r.esp + 12);
		if (text->_Mysize < sizeof(MessageWidget::mLabel)) return;
		auto p = const_cast<char*>(text->c_str());
		size_t n = 0;
		while (n < sizeof(MessageWidget::mLabel) - 1)
		{
			size_t len = IsDBCSLeadByteEx(CP_ACP, (BYTE)p[n]) ? 2 : 1;
			if (n + len >= sizeof(MessageWidget::mLabel)) break;
			n += len;
		}
		p[n] = 0;
		text->_Mysize = (unsigned)n;
	}

	bool Init()
	{
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		if (gStyles.Empty() && gAdvice.Empty()) return true;
		hooks.Add(0x459035, LimitText);
		// DisplayAdviceAgain 原本直接写入 Board + 0x55A8 + EBX。
		hooks.Add(0x40CA10, [](R& r) {
			if ((unsigned)r.ebx < NUM_ADVICE_TYPES) return;
			auto b = (Board*)r.edi;
			auto shown = Displayed(b, r.ebx);
			if (shown || r.ebx == ADVICE_NONE)
			{
				if (shown) *shown = true;
				b->mAdvice->SetLabel(*(std_string_PVZ*)r.edx, (MessageStyle)r.ecx);
				b->mHelpIndex = (AdviceType)r.ebx;
			}
			r.eip = Asm_Ret(0);
		});
		if (gStyles.Empty()) return hooks.Finish();
		// mMessageStyle 和排队的 mMessageStyleNext 保存真实类型，原版选择持续时间和布局时才映射。
		hooks.Add(0x4590D6, [](R& r) {
			if (r.ebx < FIRST_STYLE) return;
			r.ebx = Base((MessageStyle)r.ebx);
			r.eflags = (r.eflags & ~0x40) | (r.ebx == MESSAGE_STYLE_HINT_LONG ? 0x40 : 0);
		}, OriginalCodeLocation_Front);
		hooks.Add(0x45919A, [](R& r) {
			auto widget = (MessageWidget*)r.esi;
			if (auto e = gStyles.Find(widget->mMessageStyle))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				e->mObject->Initialize(widget);
			}
		});
		hooks.Add(0x4594B0, [](R& r) {
			auto widget = (MessageWidget*)r.ecx;
			if (widget->mDuration <= 0 || !widget->mApp->mBoard || widget->mApp->mBoard->mPaused) return;
			if (auto e = gStyles.Find(widget->mMessageStyle))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				e->mObject->Update(widget);
			}
		});
		hooks.Add(0x459990, [](R& r) {
			auto widget = (MessageWidget*)r.eax;
			if (auto e = gStyles.Find(widget->mMessageStyle))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				if (auto font = e->mObject->GetFont(widget))
				{
					r.eax = (int)font;
					r.eip = Asm_Ret(0);
					return;
				}
				r.eax = Base(widget->mMessageStyle);
				r.eip = 0x459996;
			}
		});
		hooks.Add(0x4599E0, [](R& r) {
			auto widget = *(MessageWidget**)(r.esp + 4);
			if (widget->mDuration <= 0) return;
			if (auto e = gStyles.Find(widget->mMessageStyle))
			{
				auto g = *(Sexy::Graphics**)(r.esp + 8);
				ModResourceFiles::Scope scope(*e->mMod);
				g->PushState();
				bool drawn = e->mObject->Draw(widget, g);
				g->PopState();
				if (drawn) r.eip = Asm_Ret(8);
			}
		});
		hooks.Add(0x459A82, [](R& r) { r.eax = Base((MessageStyle)r.eax); }, OriginalCodeLocation_Front);
		hooks.Add(0x459E9F, [](R& r) {
			if (Base(((MessageWidget*)r.eax)->mMessageStyle) == MESSAGE_STYLE_HOUSE_NAME) r.eflags |= 0x40;
		}, OriginalCodeLocation_Front);
		return hooks.Finish();
	}
}

bool Board::DisplayAdvice(AdviceType type, bool again)
{
	auto e = NewMessageManager::gAdvice.Find(type);
	auto shown = NewMessageManager::Displayed(this, type);
	if (!e || !shown || !mAdvice || (*shown && !again)) return false;
	ModResourceFiles::Scope scope(*e->mMod);
	auto text = e->mObject->GetText(this);
	if (!text || !*text) return false;
	std_string_PVZ label(text);
	auto style = e->mObject->GetMessageStyle(this);
	if (style <= MESSAGE_STYLE_OFF || style >= NewMessageManager::gStyles.Size()) return false;
	*shown = true;
	mHelpIndex = type;
	mAdvice->SetLabel(label, style);
	return true;
}
