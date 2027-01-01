// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2027, İsmail Yılmaz

#include "Bobcat.h"

#ifndef bmYEAR
#include <build_info.h>
#endif

#define LLOG(x)  // RLOG(x)
#define LDUMP(x) // RDUMP(x)

namespace Upp {

struct FontListDisplayCls : Display
{
	virtual void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const
	{
		AttrText txt = q;
		txt.font = Font().FaceName(q).Height(Draw::GetStdFontSize().cy);
		StdDisplay().Paint(w, r, txt, ink, paper, style);
	}
};

struct StdBackgroundDisplayCls : Display
{
	virtual void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const
	{
		w.DrawRect(r, SColorPaper);
	}
};

struct NormalImageDisplayCls : Display
{
	virtual void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const
	{
		w.DrawImage(0, 0, q);
	}
};

struct TiledImageDisplayCls : Display
{
	virtual void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const
	{
		DrawTiles(w, r, q);
	}
};

struct TerminalTitleDisplayCls : Display
{
	virtual void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const
	{
		AttrText txt = q;
		bool centered = GetTextSize(txt.text, txt.font).cx < r.Width();
		StdDisplay().Paint(w, r, txt.Align(centered ? ALIGN_CENTER : ALIGN_LEFT), ink, RGBAZero(), style);
	}
};

struct QuickTextDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		if(auto ctx = GetContext(); ctx)
			if(Terminal *t = ctx->GetActiveTerminal(); t) {
				const auto& ti = q.To<QuickText::Item>();
				StdDisplay().Paint(w, r, AttrText(ti).SetFont(t->GetFont()), ink, paper, style);
			}
	}
};

struct QuickTextSetupListDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		const auto& ti = q.To<QuickText::Item>();
		StdDisplay().Paint(w, r, AttrText(ti), ink, paper, style);
	}
};

struct FinderSetupListDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		AttrText txt(q);
		StdDisplay().Paint(w, r, txt.SetImage(Images::Pattern()), ink, paper, style);
	}
};

struct LinkifierSetupListDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		AttrText txt(q);
		StdDisplay().Paint(w, r, txt.SetImage(Images::Link()), ink, paper, style);
	}
};

struct DefaultSearchProviderDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		const auto& ti = q.To<WebSearch::Provider>();
		StdDisplay().Paint(w, r, AttrText(ti).Bold(true), ink, paper, style);
	}
};

struct NormalSearchProviderDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		const auto& ti = q.To<WebSearch::Provider>();
		StdDisplay().Paint(w, r, AttrText(ti).Bold(false), ink, paper, style);
	}
};

struct ProfileNameDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		auto ctx = GetContext();
		const Image& img = ctx && ctx->settings.defaultprofile == q ? Images::DefaultTerminal() : Images::Terminal();
		bool current = ctx && ctx->GetActiveProfile() == q;
		StdDisplay().Paint(w, r, AttrText(q).SetImage(img).Bold(current), ink, paper, style);
	}
};

struct FontProfileDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		Font f = q.To<Font>();
		AttrText txt(Format("%s (%d)", f.GetFaceName(), f.GetHeight()).ToWString());
		txt.font = f.Height(StdFont().GetHeight());
		StdDisplay().Paint(w, r, txt, ink, paper, style);
	}
};

struct DefaulPaletteNameDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		StdDisplay().Paint(w, r, AttrText(q).SetImage(Images::ColorSwatch()).Bold(), ink, paper, style);
	}
};

struct NormalPaletteNameDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		StdDisplay().Paint(w, r, AttrText(q).SetImage(Images::ColorSwatch()), ink, paper, style);
	}
};

struct NormalPaletteSampleDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const final
	{
		const Palette& p = q.To<Palette>();
		ink   = p.table[TerminalCtrl::COLOR_INK];
		paper = p.table[TerminalCtrl::COLOR_PAPER];
		StdCenterDisplay().Paint(w, r, AttrText("AaZz09...").SetFont(Monospace()), ink, paper, style);
	}
};

const Display& StdBackgroundDisplay()         { return Single<StdBackgroundDisplayCls>(); }
const Display& NormalImageDisplay()           { return Single<NormalImageDisplayCls>(); }
const Display& TiledImageDisplay()            { return Single<TiledImageDisplayCls>(); }
const Display& FontListDisplay()              { return Single<FontListDisplayCls>(); }
const Display& TerminalTitleDisplay()         { return Single<TerminalTitleDisplayCls>(); }
const Display& FinderSetupListDisplay()       { return Single<FinderSetupListDisplayCls>(); }
const Display& LinkifierSetupListDisplay()    { return Single<LinkifierSetupListDisplayCls>(); }
const Display& QuickTextDisplay()             { return Single<QuickTextDisplayCls>(); }
const Display& QuickTextSetupListDisplay()    { return Single<QuickTextSetupListDisplayCls>(); }
const Display& DefaultSearchProviderDisplay() { return Single<DefaultSearchProviderDisplayCls>(); }
const Display& NormalSearchProviderDisplay()  { return Single<NormalSearchProviderDisplayCls>(); }
const Display& ProfileNameDisplay()           { return Single<ProfileNameDisplayCls>(); }
const Display& FontProfileDisplay()           { return Single<FontProfileDisplayCls>(); }
const Display& GuiFontProfileDisplay()        { return Single<FontProfileDisplayCls>(); }
const Display& DefaultPaletteNameDisplay()    { return Single<DefaulPaletteNameDisplayCls>();  }
const Display& NormalPaletteNameDisplay()     { return Single<NormalPaletteNameDisplayCls>();  }
const Display& NormalPaletteSampleDisplay()   { return Single<NormalPaletteSampleDisplayCls>();}

static int FitMLPrefix(const wchar *s, int len, Font font, int maxcx, bool allowzero = false)
{
	if(len <= 0 || maxcx <= 0)
		return allowzero ? 0 : min(len, 1);

	int lo = allowzero ? 0 : 1;
	int hi = len;
	while(lo < hi) {
		int mid = (lo + hi + 1) / 2;
		if(GetTextSize(s, font, mid).cx <= maxcx)
			lo = mid;
		else
			hi = mid - 1;
	}
	return lo;
}

static bool HasMoreMLContent(const wchar *s)
{
	if(!s)
		return false;
	while(*s) {
		if(*s > ' ')
			return true;
		s++;
	}
	return false;
}

static void FitMLEllipsis(const wchar *p, int rem, int full, Font font, int cx,
                          const char *el, int ew, int& len, int& lw, bool& useel)
{
	if(*el && full + ew <= cx) {
		len = rem;
		lw = full + ew;
		useel = true;
		return;
	}
	if(!*el || ew >= cx) {
		len = FitMLPrefix(p, rem, font, cx);
		lw = GetTextSize(p, font, len).cx;
		useel = false;
		return;
	}
	len = FitMLPrefix(p, rem, font, cx - ew, true);
	while(len > 0 && p[len - 1] <= ' ')
		len--;
	lw = (len > 0 ? GetTextSize(p, font, len).cx : 0) + ew;
	useel = true;
}

template <class Fn>
static void WalkMLLines(const wchar *s, Font font, int cx, int maxlines, Fn&& fn)
{
	if(!s || !*s || cx <= 0 || maxlines <= 0)
		return;

	int cnt = 0;
	while(*s) {
		const wchar *pend = s;
		while(*pend && *pend != '\n')
			pend++;

		const wchar *p = s;
		while(p < pend && *p <= ' ')
			p++;
		const wchar *e = pend;
		while(e > p && *(e - 1) <= ' ')
			e--;

		while(p < e) {
			int rem = (int)(e - p);
			int full = GetTextSize(p, font, rem).cx;
			if(full <= cx) {
				bool trunc = (cnt + 1 == maxlines) && HasMoreMLContent(pend);
				fn(p, rem, full, trunc);
				if(++cnt >= maxlines)
					return;
				break;
			}
			if(cnt + 1 == maxlines) {
				fn(p, rem, full, true);
				return;
			}

			int k = FitMLPrefix(p, rem, font, cx);
			const wchar *lend = p + k;
			const wchar *next = p + k;

			if(k < rem && p[k] > ' ') {
				const wchar *brk = p + k;
				while(brk > p && *(brk - 1) > ' ')
					brk--;
				if(brk > p) {
					lend = brk;
					next = brk;
				}
			}

			while(lend > p && *(lend - 1) <= ' ')
				lend--;
			int len = (int)(lend - p);
			fn(p, len, GetTextSize(p, font, len).cx, false);
			cnt++;

			p = next;
			while(p < e && *p <= ' ')
				p++;
		}

		if(!*pend)
			break;
		s = pend + 1;
	}
}

Size GetMLTextSize(const wchar *text, Font font, int cx, int maxlines, const char *ellipsis)
{
	Size sz(0, 0);
	int cy = font.GetCy();
	const char *el = ellipsis ? ellipsis : "";
	int ew = *el ? GetTextSize(el, font).cx : 0;

	WalkMLLines(text, font, cx, maxlines, [&](const wchar *p, int rem, int lw, bool trunc) {
		if(trunc) {
			int len = 0;
			bool useel = false;
			FitMLEllipsis(p, rem, lw, font, cx, el, ew, len, lw, useel);
		}
		sz.cx = max(sz.cx, lw);
		sz.cy += cy;
	});
	return sz;
}

int GetMLTextHeight(const wchar *text, Font font, int cx, int maxlines, const char *ellipsis)
{
	return GetMLTextSize(text, font, cx, maxlines, ellipsis).cy;
}

void DrawMLText(Draw& draw, int x, int y, int cx, const wchar *text, Font font, Color ink, int align, int maxlines, const char *ellipsis)
{
	int cy = font.GetCy();
	const char *el = ellipsis ? ellipsis : "";
	int ew = *el ? GetTextSize(el, font).cx : 0;

	WalkMLLines(text, font, cx, maxlines, [&](const wchar *p, int rem, int lw, bool trunc) {
		int len = rem;
		bool useel = false;
		if(trunc)
			FitMLEllipsis(p, rem, lw, font, cx, el, ew, len, lw, useel);

		int lx = x;
		if(align == ALIGN_CENTER)
			lx = x + max(0, (cx - lw) / 2);
		else
		if(align == ALIGN_RIGHT)
			lx = x + max(0, cx - lw);

		if(len > 0)
			draw.DrawText(lx, y, p, font, ink, len);
		if(useel)
			draw.DrawText(lx + (lw - ew), y, el, font, ink);
		y += cy;
	});
}

Image PaintProgressIcon(double percentage, Color ink, bool showpercent = false, bool spinner = false, bool hd = false)
{
	auto sCacheKey = [&]() -> String {
			StringBuffer s;
			RawCat(s, percentage);
			RawCat(s, ink.GetRaw());
			RawCat(s, showpercent);
			RawCat(s, spinner);
			RawCat(s, hd);
			return String(s);
	};
	
	auto sCacheValue = [&]() -> Image {
		Size sz(16, 16);
		double x = 8.0, y = 8.0, radius = 6.0, stroke = 2.0;
		if(hd) {
			sz *= 3;
			x *= 3;
			y *= 3,
			radius *= 3;
			stroke *= 2.0;
		}
		
		ImagePainter dp(sz);
		const double start = spinner ? -M_PI / 2 + 2 * M_PI * (percentage / 100.0) : -M_PI / 2;
		const double sweep = spinner ?  M_PI / 2 : 2 * M_PI * (percentage / 100.0);
		
		// Draw background circle.
		dp.Clear(RGBAZero());
		dp.Begin();
		dp.Circle(x, y, radius).Fill(RGBAZero()).Stroke(stroke, SColorShadow());
		dp.End();
		
		// Draw the pie section.
		dp.Begin();
		dp.Move(x, y).Arc(x, y, radius, start, sweep).Fill(ink);
		dp.End();
		
		// Optional: Paint percentage as text
		if(!spinner && showpercent) {
			String txt = Format("%0.f%%", percentage);
			Size   tsz = GetTextSize(txt, StdFont());
			dp.DrawText(x - tsz.cx / 2, y - tsz.cy / 2, txt, StdFont(), InvertColor());
		}
		
		return dp;
	};
	
	return MakeImage(sCacheKey, sCacheValue, true);
}

DisplayInfo::DisplayInfo()
: msgcolor(Null)
, focus(false)
, hover(false)
, dnd(false)
, showmsg(true)
, urgent(false)
, state(CTRL_NORMAL)
, icon(Images::Terminal())

{
}

bool DisplayInfo::IsAlert() const
{
	return !IsNull(msgcolor)
		&& !msg.IsEmpty()
		&& (urgent || msgcolor == SRed() || msgcolor == Yellow());
}

void SetStatusDisplayInfo(Terminal& term, DisplayInfo& info, bool hd)
{
	static int starttime = msecs();
	
	bool blink = (msecs(starttime) / 500) % 2 == 0;

	ProgramInfo pinfo = term.GetProgramInfo();
	info.urgent = pinfo.IsUrgent();
	info.showmsg = true; // Default to solid

	enum {
		MSG_ROOT,
		MSG_FAILURE,
		MSG_ASKING,
		MSG_ERROR,
		MSG_BLOCKED,
		MSG_WORKING,
		MSG_COMPLETED
	};

	static const char* sMsg[] = {
		t_("Privilege escalation!"),
		t_("Failure!"),
		t_("Input required!"),
		t_("Error!"),
		t_("Waiting for input..."),
		t_("Working..."),
		t_("Completed.")
	};

	auto FormatMsg = [&](int key) -> String {
		String m;
		if(!IsNull(pinfo.app))
			m << pinfo.app << ": ";
		m << Nvl(pinfo.msg, sMsg[key]);
		return m;
	};

	bool spinner = false;
	
	auto GetTerminalProgress = [&]() -> int {
		spinner = term.InProgress() && term.progressbar.GetTotal() == 0;
		return term.progressbar.Get();
	};
	
	auto GetProgramProgress = [&]() -> int {
		spinner = IsNull(pinfo.progress);
		return spinner ? ((msecs(starttime) / 10) % 100) : pinfo.progress;
	};

	// Precedence Order: Non-program process alerts take highest precedence
	if(term.IsRoot()) {
		info.msg = sMsg[MSG_ROOT];
		info.msgcolor = SRed();
		info.mimg = hd ? Images::ExclamationHD() : Images::Exclamation();
		info.showmsg = blink;
	}
	else
	if(term.IsFailure()) {
		info.msg = sMsg[MSG_FAILURE];
		info.msgcolor = SRed();
		info.mimg = hd ? Images::ErrorHD() : Images::Error();
		info.showmsg = blink;
	}
	else
	if(term.IsAsking()) {
		info.msg =sMsg[MSG_ASKING];
		info.msgcolor = Yellow();
		info.mimg = hd ? Images::QuestionHD() : Images::Question();
		info.showmsg = blink;
	}
	else
	if(pinfo.IsError()) {
		info.msg = FormatMsg(MSG_ERROR);
		info.msgcolor = SRed();
		info.mimg = hd ? Images::ErrorHD() : Images::Error();
		info.showmsg = blink;
	}
	else
	if(pinfo.IsBlocked()) {
		info.msg = FormatMsg(MSG_BLOCKED);
		info.msgcolor = Yellow();
		info.mimg = hd ? Images::QuestionHD() : Images::Question();
		info.showmsg = blink;
	}
	else
	if(pinfo.IsWorking()) {
		info.msg = FormatMsg(MSG_WORKING);
		info.msgcolor = SCyan();
		int progress = GetProgramProgress();
		info.mimg = PaintProgressIcon(progress, SCyan(), false, spinner, hd);
	}
	else
	if(term.InProgress()) {
		info.msg = sMsg[MSG_WORKING];
		info.msgcolor = SCyan();
		int progress = GetTerminalProgress();
		info.mimg = PaintProgressIcon(progress, SCyan(), false, spinner, hd);
	}
	else
	if(pinfo.IsDone() || term.IsSuccess()) {
		info.msg = FormatMsg(MSG_COMPLETED);
		info.msgcolor = SLtGreen();
		info.mimg = hd ? Images::OkHD() : Images::Ok();
	}
}

Font GetSubUiFont()
{
	int fh = StdFont().GetHeight();
	if(fh <= 0)
		fh = GetStdFontCy();
	return StdFont().Height(max(Zy(8), fh * 85 / 100));
}

Color BlendStatusInk(Color msgcolor, Color ink, Color paper)
{
	bool dark = Grayscale(paper) < 128;
	Color raw = Nvl(msgcolor, ink);
	return dark ? Blend(raw, ink, 48) : Blend(raw, ink, 115);
}

ProgramInfo::ProgramInfo()
: status(State::Idle)
, progress(Null)
{
}

ProgramInfo::ProgramInfo(const String& s)
: progress(Null)
{
	status = decode(s,
		"idle", State::Idle,
		"done", State::Done,
		"working", State::Working,
		"blocked", State::Blocked,
		"error", State::Error,
		State::Idle
	);
}

bool ProgramInfo::IsIdle() const
{
	return status == State::Idle;
}

bool ProgramInfo::IsDone() const
{
	return status == State::Done;
}

bool ProgramInfo::IsWorking() const
{
	return status == State::Working;
}

bool ProgramInfo::IsBlocked() const
{
	return status == State::Blocked;
}

bool ProgramInfo::IsError() const
{
	return status == State::Error;
}

bool ProgramInfo::IsUrgent() const
{
	return IsBlocked() || IsError();
}

bool ProgramInfo::IsAlert() const
{
	return IsUrgent() || IsError() || IsBlocked();
}

StatusStrip::StatusStrip()
: maxico(Zy(14))
, padx(Zx(4))
, gap(Zx(4))
, marginx(Zx(4))
, marginy(Zy(4))
, minheight(Zy(16))
{
}

Size StatusStrip::FitIcon(const Image& img, int maxico)
{
	Size sz = img.GetSize();
	if(IsNull(img) || sz.cx <= 0 || sz.cy <= 0)
		return Size(0, 0);
	return (sz.cx > maxico || sz.cy > maxico) ? GetFitSize(sz, Size(maxico, maxico)) : sz;
}

StatusStrip& StatusStrip::Add(bool on, const Image& img, Color ink, bool slash)
{
	if(!on)
		return *this;
	Size sz = FitIcon(img, maxico);
	if(sz.cx <= 0 || sz.cy <= 0)
		return *this;
	Entry& e = entries.Add();
	e.img = img;
	e.sz = sz;
	e.ink = ink;
	e.slash = slash;
	e.paint = Null;
	return *this;
}

StatusStrip& StatusStrip::Add(bool on, const Event<Draw&, const Rect&>& paint, Size sz)
{
	if(!on || !paint || sz.cx <= 0 || sz.cy <= 0)
		return *this;
	Entry& e = entries.Add();
	e.sz = sz;
	e.ink = Null;
	e.slash = false;
	e.paint = paint;
	return *this;
}

Size StatusStrip::GetSize() const
{
	if(entries.IsEmpty())
		return Size(0, 0);

	int cw = 0;
	int bh = 0;
	for(int i = 0; i < entries.GetCount(); i++) {
		if(i > 0)
			cw += gap;
		cw += entries[i].sz.cx;
		bh = max(bh, entries[i].sz.cy);
	}
	return Size(cw, bh);
}

bool StatusStrip::IsEmpty() const
{
	return entries.IsEmpty();
}

void StatusStrip::Paint(Draw& w, const Rect& r) const
{
	if(entries.IsEmpty() || r.IsEmpty())
		return;

	int x = r.left;
	for(const Entry& e : entries) {
		Rect ir = RectC(x, r.top + (r.Height() - e.sz.cy) / 2, e.sz.cx, e.sz.cy);
		if(e.paint)
			e.paint(w, ir);
		else {
			w.DrawImage(ir, IsNull(e.ink) ? e.img : Colorize(e.img, e.ink));
			if(e.slash)
				w.DrawLine(ir.left, ir.top, ir.right - 1, ir.bottom - 1, max(1, Zx(1)), SColorText());
		}
		x += e.sz.cx + gap;
	}
}

void StatusStrip::PaintPill(Draw& w, const Rect& pbox, bool frame) const
{
	Size cs = GetSize();
	if(cs.cx <= 0 || cs.cy <= 0)
		return;

	int bw = cs.cx + padx * 2;
	int bh = max(minheight, cs.cy + Zy(2));
	Rect sr = RectC(pbox.right - marginx - bw, pbox.bottom - marginy - bh, bw, bh);
	if(sr.left < pbox.left || sr.top < pbox.top)
		return;

	w.DrawRect(sr, SColorFace());
	if(frame)
		DrawFrame(w, sr, SColorShadow(), SColorShadow());
	Paint(w, sr.Deflated(padx, 0));
}

void StatusStrip::Build(StatusStrip& strip, Terminal& term)
{
	strip.Add(term.IsSplitterPane(), Images::Splitter());
	strip.Add(!term.bell, Images::BellOff(), SColorDisabled(), true);
	strip.Add(term.IsReadOnly(), Images::Lock());
	strip.Add(term.remoteworkingdir.GetCount(), Images::Network());
}

void StatusStrip::DrawStrip(Draw& w, const Rect r, Terminal& term, bool frame)
{
	StatusStrip strip;
	StatusStrip::Build(strip, term);
	strip.PaintPill(w, r, frame);
}

static void DrawSplitGlyph(Draw& w, const Rect& gr)
{
	DrawFrame(w, gr, SColorText(), SColorText());
	w.DrawRect(gr.left + gr.Width() / 2, gr.top + 1, 1, max(0, gr.Height() - 2), SColorText());
}

void SetSearchStatusText(FrameLR<DisplayCtrl>& status, const String& txt)
{
	int cx = GetTextSize(txt, GetStdFont()).cx;
	if(!txt.IsEmpty()) cx += Zx(8);
	status.Width(cx) <<= AttrText(txt).Bold().Ink(SColorDisabled);
}

int ExclamationYesNo(const char *qtf)
{
	return Prompt(callback(LaunchWebBrowser), BEEP_EXCLAMATION,
				Ctrl::GetAppName(), CtrlImg::exclamation(), qtf, false,
				t_("&Yes"), t_("&No"), nullptr, 0,
				YesButtonImage(), NoButtonImage(), Null);
}

Font SelectFont(Font f, dword type)
{
	WithFontSelectorLayout<TopWindow> dlg;
	CtrlLayoutOKCancel(dlg, t_("Select Font"));

	FrameLeft<DisplayCtrl> icon;
	FrameRight<DisplayCtrl> status;
	
	icon.SetDisplay(CenteredImageDisplay());
	status.SetDisplay(StdRightDisplay());
	icon <<= Images::Find();
	dlg.search.NullText(t_("Search font..."));
	dlg.search.AddFrame(icon);
	dlg.search.AddFrame(status);

	int initsize = clamp(IsNull(f) ? StdFont().GetHeight() : f.GetHeight(), 6, 128);

	auto GetFontHeight = [&] {
		int h = ~dlg.fontsize;
		return clamp(IsNull(h) ? initsize : h, 6, 128);
	};

	dlg.font.SetDisplay(FontListDisplay());
	dlg.font.ItemHeight(Draw::GetStdFontCy() + Zy(8));
	dlg.font.WhenSel = [&]
	{
		Font font;
		String face = ~dlg.font;
		if(!IsNull(face))
			font.FaceName(face);
		dlg.preview.SetFont(font.Height(GetFontHeight()));
	};
	dlg.font.WhenLeftDouble = [&]
	{
		if(dlg.font.IsCursor())
			dlg.AcceptBreak(IDOK);
	};

	dlg.fontsize <<= initsize;
	dlg.fontsize << [&]
	{
		dlg.slider <<= GetFontHeight();
		dlg.font.WhenSel();
	};
	dlg.slider.MinMax(6, 128).Step(1) <<= initsize;
	dlg.slider << [&]
	{
		dlg.fontsize <<= ~dlg.slider;
		dlg.font.WhenSel();
	};
	
	Index<String> faces;
	for(int i = 0; i < Font::GetFaceCount(); i++) {
		dword fi = Font::GetFaceInfo(i);
		if(type == 0 || (fi & type))
			faces.FindAdd(Font::GetFaceName(i));
	}
	Vector<String> fontfaces = faces.PickKeys();
	Sort(fontfaces, [](const String& a, const String& b) { return CompareNoCase(a, b) < 0; });

	auto FilterFonts = [&]
	{
		String q = ~dlg.search;
		q = TrimBoth(q);
		return FilterRange(fontfaces, [&](const String& s) {
			return q.IsEmpty() || ToLower(s).Find(ToLower(q)) >= 0;
		});
	};
	
	dlg.search.WhenAction = [&]
	{
		String cur = ~dlg.font;
		if(IsNull(cur))
			cur = f.GetFaceName();
		dlg.font.Clear();
		for(const String& face : FilterFonts())
			dlg.font.Add(face);
		String txt;
		int cnt = dlg.font.GetCount();
		if(cnt > 0)
			txt << cnt << "/" << fontfaces.GetCount();
		SetSearchStatusText(status, !IsNull(~dlg.search) ? txt : "");
		dlg.search.Error(cnt == 0);
		if(int i = dlg.font.Find(cur); i >= 0)
			dlg.font.SetCursor(i);
		else
		if(cnt > 0)
			dlg.font.SetCursor(0);
		else
			dlg.font.WhenSel();
	};
	
	// Init the list.
	dlg.search.WhenAction();
	
	if(dlg.Sizeable().ExecuteOK() && !IsNull(~dlg.font))
		f.FaceName(~dlg.font).Height(GetFontHeight());

	return f;
}

static bool sIsValidCodePoint(dword n)
{
	return n <= 0x10FFFF && (n < 0xD800 || n > 0xDFFF);
}

struct EditCodePoint : EditString {
	Terminal& term;
	EditCodePoint(Terminal& t) : term(t)
	{
	}

	Rect GetCaret() const override
	{
		return Null;
	}
	
	void PopUp()
	{
		Point cp = term.GetCursorPoint();
		if(!Rect(term.GetSize()).Contains(cp))
			return;

		Font f = term.GetFont();
		Size sz = term.GetCellSize();
		Point pt = term.GetScreenView().TopLeft() + cp;
		Color paper = term.GetColor(TerminalCtrl::COLOR_PAPER);
		Color ink   = term.GetColor(TerminalCtrl::COLOR_INK);
		FrameLeft<DisplayCtrl> label;
		FrameRight<DisplayCtrl> preview;
		preview.SetDisplay(StdCenterDisplay());
		label.SetDisplay(StdRightDisplay());
		label.SetData(AttrText("U+").SetFont(f).Ink(SColorDisabled));
		AddFrame(label.Width(sz.cx * 2));
		AddFrame(preview.Width(sz.cx * 3));
		MaxChars(6).SetFont(f).SetFilter([](int c) { return IsXDigit(c) ? ToUpper(c) : 0; });
		WhenEnter = [&] {
			if(GetText().IsEmpty())
				Key(K_ESCAPE, 1);
			else
			if(sIsValidCodePoint(ScanInt(GetText(), nullptr, 16)))
				term.ctx.window.Break();
			else
				BeepExclamation();
		};
		WhenAction = [&] {
			if(GetText().IsEmpty()) {
				preview.SetData(Null);
				return;
			}
			AttrText txt;
			txt.Ink(ink).Paper(paper).SetFont(f);
			dword n = ScanInt(GetText(), nullptr, 16);
			if(n <= 0x1F)
				txt.Text("C0").Ink(SLtRed);
			else
			if(n == 0x7F)
				txt.Text("DEL").Ink(SLtRed);
			else
			if(n >= 0x80 && n <= 0x9F)
				txt.Text("C1").Ink(SLtRed);
			else
			if(n >= 0xD800 && n <= 0xDFFF)
				txt.Text("SUR").Ink(SLtRed);
			else
			if(n > 0x10FFFF)
				txt.Text("INV").Ink(SLtRed);
			else
				txt = WString(n, 1);
			preview.SetData(txt);
		};
		Rect wa = GetWorkArea();
		Rect r  = RectC(pt.x + 2, pt.y - 4, sz.cx * 13, sz.cy + 8);
		if(r.right > wa.right)
			r.OffsetHorz(wa.right - r.right);
		if(r.bottom > wa.bottom)
			r.OffsetVert(wa.bottom - r.bottom);
		SetRect(r);
		Ctrl::PopUp(&term.ctx.window, true, true, false, false);
		EventLoop(&term.ctx.window);
	}
	
	bool Key(dword key, int count) override
	{
		if(key == K_ESCAPE) {
			SetData(Null);
			term.ctx.window.Break();
			return true;
		}
		return EditString::Key(key, count);
	}
	
	void LostFocus() override
	{
		Key(K_ESCAPE, 1);
	}
};

void InsertUnicodeCodePoint(Terminal& t)
{
	// Pop up the unicode codepoint input widget at cursor position.
	if(!t.IsEditable())
		return;

	EditCodePoint q(t);
	q.PopUp();
	if(!IsNull(~q)) {
		dword n = ScanInt(q.GetText(), nullptr, 16);
		if(sIsValidCodePoint(n))
			t.Key(n, 1);
	}
}

bool AnnotationEditor(String& s, const char *title)
{
	WithAnnotationEditorLayout<TopWindow> dlg;
	CtrlLayoutOKCancel(dlg, title);
	dlg.text <<= s.ToWString();
	dlg.text.SetFilter(CharFilterUnicode);
	if(dlg.Sizeable().ExecuteOK()) {
		s = ~dlg.text;
		return true;
	}
	return false;
}

String FormatTitle(const String& fmt, const String& profile, const String& host, const String& user,
															const String& path, const String& title)
{
	String out, grp;
	bool ingroup = false;
	bool hasval  = false;

	for(int i = 0; i < fmt.GetCount(); i++) {
		char c = fmt[i];
		if(c == '%' && i + 1 < fmt.GetCount()) {
			char n = fmt[i + 1];
			if(n == '%') {
				(ingroup ? grp : out).Cat('%');
				i++;
				continue;
			}
			if(n == '[' && !ingroup) {
				ingroup = true;
				hasval  = false;
				grp.Clear();
				i++;
				continue;
			}
			if(n == ']' && ingroup) {
				if(hasval)
					out << grp;
				ingroup = false;
				hasval  = false;
				grp.Clear();
				i++;
				continue;
			}
			if(n == '{') {
				if(int e = fmt.Find('}', i + 2); e >= 0) {
					String k = ToLower(TrimBoth(fmt.Mid(i + 2, e - i - 2)));
					String v;
					if(k == "profile")
						v = profile;
					else
					if(k == "host")
						v = host;
					else
					if(k == "user")
						v = user;
					else
					if(k == "path")
						v = path;
					else
					if(k == "title")
						v = title;
					if(!IsNull(v)) {
						(ingroup ? grp : out) << v;
						hasval = true;
					}
					i = e;
					continue;
				}
			}
		}
		(ingroup ? grp : out).Cat(c);
	}

	if(ingroup && hasval)
		out << grp;

	if(TrimBoth(out).IsEmpty())
		return Nvl(profile, String("Bobcat"));

	return out;
}

bool ParseOsc7Uri(const String& uri, String& host, String& user, String& path)
{
	host.Clear();
	user.Clear();
	path.Clear();

	if(uri.GetCount() < 8) // "file://" + at least "/"
		return false;

	const char *s = ~uri;
	static const char scheme[] = "file://";
	for(int i = 0; i < 7; i++)
		if(ToLower(byte(s[i])) != scheme[i])
			return false;

	auto DecodeOsc7Slice = [](const String& src, int b, int e, String& dst) {
		if(b >= e)
			return;
		int pct = src.Find('%', b);
		if(pct < 0 || pct >= e)
			dst.Cat(~src + b, e - b);
		else
			dst = UrlDecode(~src + b, ~src + e, false);
	};

	// Bound before query/fragment and require '/' inside that slice.
	int end = uri.FindFirstOf("?#", 7);
	if(end < 0)
		end = uri.GetCount();

	int slash = uri.Find('/', 7);
	if(slash < 0 || slash >= end)
		return false;

	// Split authority [user[:pass]@]host[:port] strictly inside [7, slash).
	int hb = 7;
	int he = slash;
	int at = slash - 1;
	while(at >= 7 && s[at] != '@')
		at--;

	if(at >= 7) {
		int col = uri.Find(':', 7);
		int ue = (col >= 0 && col < at) ? col : at;
		DecodeOsc7Slice(uri, 7, ue, user);
		hb = at + 1;
	}

	// Strip optional :port (handling bracketed IPv6 literals).
	if(hb < he && s[hb] == '[') {
		int rb = uri.Find(']', hb + 1);
		if(rb >= 0 && rb < he) {
			hb++;
			he = rb;
		}
	}
	else {
		int col = uri.Find(':', hb);
		if(col >= 0 && col < he)
			he = col;
	}

	if(hb < he)
		host.Cat(s + hb, he - hb);

	DecodeOsc7Slice(uri, slash, end, path);

	// Strip leading '/' before Windows drive letter (e.g. "/C:/Users/...").
	if(path.GetCount() >= 3 && path[0] == '/' && path[2] == ':'
	&& IsAlpha(byte(path[1]))
	&& (path.GetCount() == 3 || findarg(path[3], '/', '\\') >= 0))
		path.Remove(0);

	return !IsNull(path);
}

int AdjustLineOffset(Terminal& term, const Vector<int>& in, Vector<int>& out)
{
	int i = 0, dx = 0;
	auto range = term.GetPageRange();
	if(out = clone(in), i = out[0]; i == range.a) {
		if(auto span = term.GetPage().GetLineSpan(i); i > span.a && i <= span.b) {
			dx = GetLength(term.GetPage(), span.a, i);
			for(int j = 0; j < out.GetCount(); j++)
				out[j] = span.a + j;
		}
	}
	return dx;
}

static const Vector<Tuple<dword, const char*>> mod_keys = {
	{ K_SHIFT,              "K_SHIFT" },
	{ K_ALT,                "K_ALT"   },
	{ K_CTRL,               "K_CTRL"  },
	{ K_CTRL|K_ALT,         "K_CTRL_ALT" },
	{ K_SHIFT|K_CTRL,       "K_SHIFT_CTRL" },
	{ K_SHIFT|K_ALT,        "K_SHIFT_ALT"  },
	{ K_SHIFT|K_CTRL|K_ALT, "K_SHIFT_CTRL_ALT" },
#ifdef PLATFORM_COCOA
	{ K_OPTION,                      "K_OPTION"      },
	{ K_OPTION|K_SHIFT,              "K_SHIFT_OPTION " },
	{ K_OPTION|K_ALT,                "K_ALT_OPTION " },
	{ K_OPTION|K_CTRL,               "K_CTRL_OPTION" },
	{ K_OPTION|K_CTRL|K_ALT,         "K_CTRL_ALT_OPTION " },
	{ K_OPTION|K_SHIFT|K_ALT,        "K_SHIFT_ALT_OPTION " },
	{ K_OPTION|K_ALT,                "K_SHIFT_CTRL_OPTION " },
	{ K_OPTION|K_SHIFT|K_CTRL|K_ALT, "K_SHIFT_CTRL_ALT_OPTION" },
#endif
};

dword GetModifierKey(String s)
{
	for(const auto& t : mod_keys)
		if(t.b == s)
			return t.a;
	return 0;
}

String GetModifierKeyDesc(dword key)
{
#ifdef PLATFORM_COCOA
	key &= (K_SHIFT|K_CTRL|K_ALT|K_OPTION);
#else
	key &= (K_SHIFT|K_CTRL|K_ALT);
#endif
	for(const auto& t : mod_keys)
		if(t.a == key)
			return t.b;
	return String::GetVoid();
}

dword GetAKModifierKey(const KeyInfo& k, int index)
{
	ASSERT(index >= 0 && index < 4);
#ifdef PLATFORM_COCOA
	return k.key[index] & (K_CTRL|K_ALT|K_SHIFT|K_OPTION);
#else
	return k.key[index] & (K_CTRL|K_ALT|K_SHIFT);
#endif
}

String GetVersion()
{
	String ver = Format("%d.%d.%d", 0, 9, 9);

#ifdef bmGIT_REVCOUNT
	return ver + " (r" + bmGIT_REVCOUNT + ")";
#else
	return ver;
#endif
}

String GetBuildInfo()
{
	String h;
	
	h << t_("Version") << ": " << GetVersion();
	h << '\n';

	h << t_("Build flags") << ": ";
	
	if(sizeof(void *) == 8)
		h << "(64 bit)";
	else
		h << "(32 bit)";
	
#ifdef _MSC_VER
	h << " (MSC)";
#endif
#if __GNUC__
#if __clang__
	h << " (CLANG)";
#else
	h << " (GCC)";
#endif
#endif

#if __cplusplus >= 202300
	h << " (C++23)";
#elif __cplusplus >= 202000
	h << " (C++20)";
#elif __cplusplus >= 201700
	h << " (C++17)";
#endif

#if CPU_ARM
	h << " (ARM)";
#endif

#if CPU_SIMD
	h << " (SIMD)";
#endif

#ifdef GUI_GTK
	int i = 0;
	if(auto ctx = GetContext(); ctx)
		i = ctx->window.IsWayland() ? 1 : 0;
	h << Format(" (Gtk - %[1:Wayland;XWayland]s)", i);
#elif defined(GUI_X11)
	h << " (X11)";
#elif  flagWEBGUI
	h << " (Turtle)";
#elif  flagSDLGUI
	h << " (SDL2-GL)";;
#endif
	h << '\n';
#ifdef bmTIME
	h << t_("Compiled") << ": " << bmTIME;
#endif

	h << '\n';
	h << t_("Path") << ": " << GetExeFilePath();

	return ToUtf8(h.ToWString());
}

Vector<Tuple<void (*)(), String, String>> GetAllGuiThemes()
{
	return Vector<Tuple<void (*)(), String, String>> {
		{ ChHostSkin, "host", t_("Host platform") },
		{ ChClassicSkin, "classic", t_("Classic") },
		{ ChStdSkin, "standard", t_("Standard") },
		{ ChGraySkin, "gray", t_("Gray") },
		{ ChDarkSkin, "dark", t_("Dark") },
		{ ChFlatSkin, "flat", t_("Flat") },
		{ ChFlatGraySkin, "flatgray", t_("Flat Gray") },
		{ ChFlatDarkSkin, "flatdark", t_("Flat Dark") }
	};
}

void LoadGuiTheme(const String& s)
{
	for(const auto& q : GetAllGuiThemes()) {
		if(s == q.b) {
			Ctrl::SetSkin(q.a);
			return;
		}
	}
}

void LoadGuiTheme(Bobcat& ctx)
{
	LoadGuiTheme(~ctx.settings.guitheme);
}

void LoadGuiFont(Bobcat& ctx)
{
	SetStdFont(Nvl(ctx.settings.guifont, GetStdFont()));
}

void OpenProfileMenu(Bobcat& ctx)
{
	if(Vector<String> pnames = GetProfileNames(); pnames.GetCount()) {
		Point pt = GetMousePos();
		if(Rect wr = ctx.window.GetScreenView(); !wr.Contains(pt))
			pt = wr.TopLeft();
		MenuBar::Execute([&](Bar& bar) { ctx.TermSubmenu(bar, pnames); }, pt);
	}
}

bool IsWaylandEnabled()
{
#ifdef GUI_GTK
	auto ctx = GetContext();
	return ctx
		&& (ctx->window.IsWayland() || ctx->window.IsXWayland())
		&& FileExists(ConfigFile("USE_WAYLAND"));
#else
	return false;
#endif
}

void EnableWayland(bool enabled)
{
#ifdef GUI_GTK
	if(auto ctx = GetContext(); ctx && IsWaylandEnabled() != enabled) {
		String wlpath = ConfigFile("USE_WAYLAND");
		enabled ? SaveFile(wlpath, Null) : DeleteFile(wlpath);
	}
#endif
}

int GetStdBarHeight()
{
	return max(GetStdFontCy(), Zy(22));
}

bool IsBobcatPrivileged()
{
	// TODO: Remove this when U++ 2025.2 is released.
	
#ifdef PLATFORM_POSIX
	return geteuid() == 0;
#elif PLATFORM_WIN32
	BOOL isAdmin = FALSE;
	PSID pAdminGroup = nullptr;
	SID_IDENTIFIER_AUTHORITY NtAuthority = SECURITY_NT_AUTHORITY;
	if(AllocateAndInitializeSid(
				&NtAuthority,
				2,
				SECURITY_BUILTIN_DOMAIN_RID,
				DOMAIN_ALIAS_RID_ADMINS,
				0, 0, 0, 0, 0, 0,
				&pAdminGroup)) {
		CheckTokenMembership(nullptr, pAdminGroup, &isAdmin);
		FreeSid(pAdminGroup);
	}
	return isAdmin;
#else
	// Unsupported platform. (Assume no elevation.)
	return false;
#endif
}

void CheckPrivileges(const Bobcat& ctx)
{
	if(!ctx.settings.warnifelevated)
		return;
	
	const char *txt = t_(
		"Bobcat is running with elevated privileges.&"
		"This may pose a security risk.&"
		"Do you really want to continue?"
	);

	if(IsBobcatPrivileged() && ExclamationYesNo(txt) == 0)
		throw Exc(t_("User aborted."));
}

MessageCtrl& GetNotificationDaemon()
{
	return Single<MessageCtrl>();
}

static void SyncNotifications()
{
	if(Bobcat *ctx = GetContext(); ctx)
		ctx->SyncNotifications();
}

Ptr<MessageBox> AskYesNo(Ctrl& ctrl, const String& text, const String& yes, const String& no, MessageBox::Type type, const Event<int>& action)
{
	auto& m = GetNotificationDaemon();
	auto& c = m.Create();
	c.MessageType(type);
	c.Placement(m.GetPlacement());
	c.ButtonL(IDYES, yes);
	c.ButtonR(IDNO, no);
	c.UseIcon(false);
	c.Set(ctrl, text, m.IsAnimated(), m.IsAppending(), 0);
	c.WhenAction = action;
	SyncNotifications();
	return &c;
}

Ptr<MessageBox> AskRestartExitError(Ptr<Terminal> t, const Profile& p)
{
	t->KeepAsking();
	const char *txt = t_("Command execution failed.&Profile: %s&Command: %s&Exit code: %d");
	String text = Format(txt, p.name, p.command, t->pty->GetExitCode());
	return AskYesNo(*t, text, t_("Restart"), t_("Exit"), MessageBox::Type::FAILURE, [t](int id) {
		if(t) id == IDYES ? t->ScheduleRestart() : t->ScheduleExit();
	});
}

Ptr<MessageBox> AskRestartExitError(Ptr<Terminal> t)
{
	return AskRestartExitError(t, LoadProfile(t->profilename));
}

Ptr<MessageBox> AskRestartExitOK(Ptr<Terminal> t, const Profile& p)
{
	t->KeepAsking();
	const char *txt = t_("Command exited.&Profile: %s&Command: %s&Exit code: %d");
	String text = Format(txt, p.name, p.command, t->pty->GetExitCode());
	return AskYesNo(*t, text, t_("Restart"), t_("Close"), MessageBox::Type::INFORMATION, [t](int id) {
		if(!t) return;
		if(id == IDYES) {
			t->ScheduleRestart();
			t->Reset();
		}
		else
			t->ScheduleExit();
	});
}

Ptr<MessageBox> AskRestartExitOK(Ptr<Terminal> t)
{
	return AskRestartExitOK(t, LoadProfile(t->profilename));
}

Ptr<MessageBox> Notify(Ctrl& ctrl, const String& text, int timeout)
{
	auto& m = GetNotificationDaemon();
	auto& c = m.Create();
	c.MessageType(MessageBox::Type::INFORMATION);
	c.Placement(m.GetPlacement());
	c.UseIcon(false);
	c.UseCross();
	c.Set(ctrl, text, m.IsAnimated(), m.IsAppending(), timeout);
	SyncNotifications();
	return &c;
}

Ptr<MessageBox> Warning(Ctrl& ctrl, const String& text, int timeout)
{
	auto& m = GetNotificationDaemon();
	auto& c = m.Create();
	c.MessageType(MessageBox::Type::WARNING);
	c.Placement(m.GetPlacement());
	c.UseIcon(false);
	c.UseCross();
	c.Set(ctrl, text, m.IsAnimated(), m.IsAppending(), timeout);
	SyncNotifications();
	return &c;
}

Ptr<MessageBox> Error(Ctrl& ctrl, const Upp::String& text, int timeout)
{
	auto& m = GetNotificationDaemon();
	auto& c = m.Create();
	c.MessageType(MessageBox::Type::FAILURE);
	c.Placement(m.GetPlacement());
	c.UseIcon(false);
	c.UseCross();
	c.Set(ctrl, text, m.IsAnimated(), m.IsAppending(), timeout);
	SyncNotifications();
	return &c;
}

String GetUpTime(Time t)
{
	return Format("%d:%0d:%02d:%02d", t - Date(1, 1, 1), t.hour, t.minute, t.second);
}

String GetDefaultShell()
{
#if defined(PLATFORM_POSIX)
	return Nvl(GetEnv("SHELL"), "/bin/sh");
#elif defined(PLATFORM_WIN32)
	return Nvl(GetEnv("ComSpec"), "cmd.exe");
#endif
}

const Array<CmdArg>& GetCmdArgs()
{
	// TODO: Add more options.
	
	const static Array<CmdArg> sArgs = {
		// General options
		{ CmdArgType::General,     "h", "help",                   "",         t_("Show help.") },
		{ CmdArgType::General,     "v", "version",                "",         t_("Show version information.") },
		{ CmdArgType::General,     "l", "list",                   "",         t_("List available terminal profiles.") },
		{ CmdArgType::General,     "p", "profile",                "PROFILE",  t_("Run with the given terminal PROFILE. (Names are case-sensitive)") },
		{ CmdArgType::General,     "s", "settings",               "",         t_("Open settings window.") },
		{ CmdArgType::General,     "" , "list-palettes",          "",         t_("List available color palettes.") },
		{ CmdArgType::General,     "" , "list-fonts",             "",         t_("List available monospaced fonts.") },
		{ CmdArgType::General,     "" , "list-gui-themes",        "",         t_("List available GUI themes.") },
		{ CmdArgType::General,     "",  "gui-theme",              "THEME",    t_("Set the GUI theme to THEME.") },
		{ CmdArgType::General,     "b", "show-bars",              "",         t_("Show the menu, title, and tab bars.") },
		{ CmdArgType::General,     "B", "hide-bars",              "",         t_("Hide the menu, title, and tab bars.") },
		{ CmdArgType::General,     "",  "show-menubar",           "",         t_("Show the menu bar.") },
		{ CmdArgType::General,     "",  "hide-menubar",           "",         t_("Hide the menu bar.") },
		{ CmdArgType::General,     "",  "show-titlebar",          "",         t_("Show the title bar.") },
		{ CmdArgType::General,     "",  "hide-titlebar",          "",         t_("Hide the title bar.") },
		{ CmdArgType::General,     "",  "show-tabbar",            "",         t_("Show the tab bar.") },
		{ CmdArgType::General,     "",  "hide-tabbar",            "",         t_("Hide the tab bar.") },
		{ CmdArgType::General,     "",  "show-borders",           "",         t_("Show window borders.") },
		{ CmdArgType::General,     "",  "hide-borders",           "",         t_("Hide window borders. (Frameless window mode)") },
		{ CmdArgType::General,     "f", "fullscreen",             "",         t_("Full screen mode.") },
		{ CmdArgType::General,     "m", "maximize",               "",         t_("Maximize the window.") },
		{ CmdArgType::General,     "g", "geometry",               "GEOMETRY", t_("Set the initial window geometry. (E.g. 80x24, 132x24)") },
#ifdef flagSDLGUI
		{ CmdArgType::General,     "",  "screen-size",            "GEOMETRY", t_("Set the sdlgui screen size. (E.g. 1920x1080)") },
#elif  flagWEBGUI
		{ CmdArgType::General,     "",  "url"        ,            "URL",      t_("Set the webgui server URL. (E.g. localhost:8888)") },
#endif

		// Environment options
#ifdef PLATFORM_WIN32
		{ CmdArgType::Environment, "z", "pty-backend",            "PTY",      t_("Set the pseudoconsole backend to be used.") },
#endif
		{ CmdArgType::Environment, "r", "restart",                "",         t_("Restart the command on exit.") },
		{ CmdArgType::Environment, "R", "restart-failed",         "",         t_("Restart the command when it fails.") },
		{ CmdArgType::Environment, "k", "keep",                   "",         t_("Don't close the terminal on exit.") },
		{ CmdArgType::Environment, "K", "dont-keep",              "",         t_("Close the terminal on exit.") },
		{ CmdArgType::Environment, "y", "ask",                    "",         t_("Ask what to do on exit.") },
		{ CmdArgType::Environment, "n", "environment",            "",         t_("Inherit the environment.") },
		{ CmdArgType::Environment, "N", "no-environment",         "",         t_("Don't inherit the environment.") },
		{ CmdArgType::Environment, "d", "working-dir",            "PATH",     t_("Set the working directory to PATH.") },

		// Emulation options
		{ CmdArgType::Emulation,   "q", "vt-style-fkeys",         "",         t_("Use VT-style function keys.") },
		{ CmdArgType::Emulation,   "Q", "pc-style-fkeys",         "",         t_("Use PC-style function keys.") },
		{ CmdArgType::Emulation,   "w", "window-reports",         "",         t_("Enable window reports.") },
		{ CmdArgType::Emulation,   "W", "no-window-reports",      "",         t_("Disable window reports.") },
		{ CmdArgType::Emulation,   "a", "window-actions",         "",         t_("Enable window actions.") },
		{ CmdArgType::Emulation,   "A", "no-window-actions",      "",         t_("Disable window actions.") },
		{ CmdArgType::Emulation,   "c", "clipboard-access",       "",         t_("Enable application clipboard access.") },
		{ CmdArgType::Emulation,   "C", "no-clipboard-access",    "",         t_("Disable application clipboard access.") },
		{ CmdArgType::Emulation,   "",  "hyperlinks",             "",         t_("Enable hyperlink detection. (OSC 8 + Linkifier)") },
		{ CmdArgType::Emulation,   "",  "no-hyperlinks",          "",         t_("Disable hyperlink detection.") },
		{ CmdArgType::Emulation,   "",  "inline-images",          "",         t_("Enable inline images support. (Sixel, iTerm2, Jexer)") },
		{ CmdArgType::Emulation,   "",  "no-inline-images",       "",         t_("Disable inline images support.") },
		{ CmdArgType::Emulation,   "",  "annotations",            "",         t_("Enable rich-text annotations.") },
		{ CmdArgType::Emulation,   "",  "no-annotations",         "",         t_("Disable rich-text annotations.") },

		// Appearance options
		{ CmdArgType::Appearance,  "",  "palette",                "PALETTE",  t_("Set color palette to PALETTE.") },
		{ CmdArgType::Appearance,  "",  "font-family",            "FONT",     t_("Set the font family to be used to FONT.") },
		{ CmdArgType::Appearance,  "",  "font-size",              "SIZE",     t_("Set the font size to SIZE.") },
		{ CmdArgType::Appearance,  "",  "bell",                   "",         t_("Enable notification bell.") },
		{ CmdArgType::Appearance,  "",  "no-bell",                "",         t_("Disable notification bell.") },
	};

	return sArgs;
}

Vector<const CmdArg*> FindCmdArgs(CmdArgType t)
{
	Vector<const CmdArg*> v;
	for(const CmdArg& a : GetCmdArgs())
		if(a.type == t)
			v.Add(&a);
	return v;
}

const char* GetCmdArgTypeName(CmdArgType cat)
{
	switch(cat) {
	case CmdArgType::General:     return t_("General");
	case CmdArgType::Environment: return t_("Environment");
	case CmdArgType::Emulation:   return t_("Emulation");
	case CmdArgType::Appearance:  return t_("Appearance");
	default:  break;
	}
	return t_("Other");
}

static String QuoteArg(const String& s)
{
#ifdef PLATFORM_WIN32
	if(s.IsEmpty())
		return "\"\"";
	if(FindMatch(s, [](int c) { return byte(c) <= ' ' || c == '"'; }) < 0)
		return s;

	String out;
	out.Reserve(s.GetCount() + 4);
	out.Cat('"');
	int bs = 0;
	for(char c : s) {
		if(c == '\\')
			bs++;
		else
		if(c == '"') {
			out.Cat('\\', bs * 2 + 1);
			out.Cat('"');
			bs = 0;
		}
		else {
			if(bs > 0) {
				out.Cat('\\', bs);
				bs = 0;
			}
			out.Cat(c);
		}
	}
	if(bs > 0)
		out.Cat('\\', bs * 2);
	out.Cat('"');
	return out;
#else
	if(s.IsEmpty())
		return "''";
	if(FindMatch(s, [](int c) {
		return byte(c) <= ' ' || findarg(c, '\'', '"', '\\', '$', '`', ';', '&', '|',
		                                 '<', '>', '(', ')', '{', '}', '*', '?', '[',
		                                 ']', '~', '#', '!', '^') >= 0;
	}) < 0)
		return s;

	String out;
	out.Reserve(s.GetCount() + 4);
	out.Cat('\'');
	for(char c : s) {
		if(c == '\'')
			out.Cat("'\\''");
		else
			out.Cat(c);
	}
	out.Cat('\'');
	return out;
#endif
}

static String QuoteArgs(const Vector<String>& args)
{
	Vector<String> out;
	out.Reserve(args.GetCount());
	for(const String& a : args)
		out.Add(QuoteArg(a));
	return Join(out, " ");
}

String CmdArgList::Get(const char *id, const String& defval) const
{
	return options.Get(id, defval);
}

bool CmdArgList::HasOption(const char *id) const
{
	return options.Find(id) >= 0;
}

CmdArgParser::CmdArgParser(const Array<CmdArg>& args)
: args(args)
{
}

bool CmdArgParser::Parse(const Vector<String>& cmdline, CmdArgList& list, String& error)
{
	CmdArgList out;
	Vector<String> cmdargs;
	error.Clear();
	bool cmdsep = false;

	auto Fail = [&](const String& msg) {
		error = msg;
		list.options.Clear();
		list.order.Clear();
		list.command.Clear();
		return false;
	};

	for(int i = 0; i < cmdline.GetCount(); i++) {
		const String& arg = cmdline[i];
		
		// Handle command after "--" or first positional argument
		if(cmdsep) {
			cmdargs.Add(arg);
			continue;
		}
		
		if(arg == "--") {
			cmdsep = true;
			continue;
		}
		
		// Parse options (bare "-" is treated as a positional argument)
		if(arg.GetCount() >= 2 && arg[0] == '-') {
			const CmdArg* opt = Find(arg);
			if(!opt)
				return Fail(Format(t_("Unknown option: %s"), arg));
			
			String value;
			if(*opt->arg) {
				// Option requires a value
				if(i + 1 >= cmdline.GetCount())
					return Fail(Format(t_("Option '%s' requires a value"), arg));
				value = cmdline[++i];
			}
			
			// Store using the long option name; last occurrence wins
			String key = opt->lopt;
			out.options.GetAdd(key) = value;
			if(int oi = FindIndex(out.order, key); oi >= 0)
				out.order.Remove(oi);
			out.order.Add(key);
		}
		else {
			cmdsep = true;
			cmdargs.Add(arg);
		}
	}
	
	if(!cmdargs.IsEmpty())
		out.command = QuoteArgs(cmdargs);

	list = pick(out);
	return true;
}

const CmdArg *CmdArgParser::Find(const String& arg) const
{
	if(arg.GetCount() < 2 || arg[0] != '-')
		return nullptr;
	
	bool islopt = arg[1] == '-';
	
	String s = arg.Mid(islopt ? 2 : 1);
	if(s.IsEmpty())
		return nullptr;

	int id = FindMatch(args, [&](const CmdArg& q) {
		return islopt ? (*q.lopt && s == q.lopt) : (*q.sopt && s == q.sopt);
	});
	return id >= 0 ? &args[id] : nullptr;
}

bool ParseCmdInt(const String& s, int& out)
{
	String t = TrimBoth(s);
	if(t.IsEmpty() || !IsDigit(byte(t[0])))
		return false;
	try {
		CParser p(t);
		p.NoSkipComments().NoSkipSpaces();
		if(!p.IsNumber())
			return false;
		uint32 v = p.ReadNumber(10);
		if(!p.IsEof() || v > uint32(INT_MAX))
			return false;
		out = int(v);
		return true;
	}
	catch(const CParser::Error&) {
		return false;
	}
}

Size ParsePageSize(const String& s)
{
	// Accepted formats: COLxROW or COL:ROW
	auto sDelimFn = [](int c) { return decode(c, 'x', 1, ':', 1, 0); };
	if(Vector<String> v = Split(ToLower(s), sDelimFn, false); v.GetCount() == 2) {
		int cx = 0, cy = 0;
		if(ParseCmdInt(v[0], cx) && ParseCmdInt(v[1], cy) && cx > 0 && cy > 0)
			return { clamp(cx, 10, 300), clamp(cy, 10, 300) };
	}
	return Null;
}

bool SpawnNewProcess(Bobcat& ctx, const String& pname, const String& dir, const String& palette)
{
#ifndef flagVIRTUALGUI
	String exepath = GetExeFilePath();
	Vector<String> args;
	if(!IsNull(pname)) {
		args.Add("--profile");
		args.Add(pname);
	}
	if(!IsNull(dir)) {
		args.Add("--working-dir");
		args.Add(dir);
	}
	if(!IsNull(palette)) {
		args.Add("--palette");
		args.Add(palette);
	}
	#ifdef PLATFORM_POSIX
		return LocalProcess().DoubleFork().Start(exepath, args);
	#elif PLATFORM_WIN32
		Vector<WCHAR> cmd  = ToSystemCharsetW(exepath);
		Vector<WCHAR> wargs = ToSystemCharsetW(QuoteArgs(args));
		return ((int64)(ShellExecuteW(NULL, L"open", cmd, wargs, L".", SW_SHOWDEFAULT)) > 32);
	#endif
#endif
	LLOG("Spawning new Bobcat instances is not supported on virtualgui");
	return false;
}

#ifdef PLATFORM_LINUX

pid_t GetProcessGroupId(APtyProcess& pty)
{
	return tcgetpgrp(static_cast<LinuxPtyProcess&>(pty).GetSocket());
}

void ReadProcessStatus(pid_t pid, const Gate<String&>& fn)
{
	if(FILE *f = fopen(~Format("/proc/%d/status", pid), "r"); f) {
		char line[256] = { 0 };
		while(fgets(line, sizeof(line), f)) {
			String ln(line, min(sizeof(line), strlen(line)));
			if(fn(ln))
				break;
		}
		fclose(f);
	}
}

Tuple<uid_t, uid_t> GetUserIdsFromProcess(pid_t pid)
{
	uid_t ruid = -1, euid = -1;

	ReadProcessStatus(pid, [&](String& line) {
		if(line.TrimStart("Uid:")) {
			if(auto v = Split(line, '\t'); v.GetCount() > 3) {
				ruid = StrInt(v[0]);
				euid = StrInt(v[1]);
				return true;
			}
		}
		return false;
	});
	
	return { ruid, euid };
}

String GetRunningProcessName(APtyProcess& pty)
{
	pid_t pgid = GetProcessGroupId(pty);
	if(pgid <= 0)
		return Null;

	String name;
	ReadProcessStatus(pgid, [&](String& line) {
		if(line.TrimStart("Name:")) {
			name = line;
			return true;
		}
		return false;
	});

	return name;
}

String GetUsernameFromUserId(uid_t uid)
{
	if(passwd *p = getpwuid(uid); p)
		return String(p->pw_name);
	return AsString(uid);
}

bool LinuxPtyProcess::IsRoot()
{
	return isroot;
}

bool LinuxPtyProcess::CheckPrivileges(Terminal& t)
{
	pid_t pgid = GetProcessGroupId(*this);
	if(pgid > 0 && pgid != pgrp) {
		pgrp = pgid;
		bool wasroot = isroot;
		if(auto [r, e] = GetUserIdsFromProcess(pgid); e == 0) {
			ruid = r;
			euid = e;
			isroot = true;
		}
		else
			isroot = false;
		
		if(isroot && !wasroot) {
			String txt = t_("Warning: Privilege escalation!");
			txt << "&"
				<< t_("Process") << ": " << Nvl(GetRunningProcessName(*this), t_("Unknown"))
				<< ", ruid: "  << (int) ruid << " (" << GetUsernameFromUserId(ruid) << ")"
				<< ", euid: " << (int) euid << " (" << GetUsernameFromUserId(euid) << ")";
			notification = Warning(t, txt);
			if(t.bell)
				BeepExclamation();
			t.ctx.tabbar.Sync();
		}
		else
		if(wasroot && !isroot)
			GetNotificationDaemon().Remove(notification);
	}
	return isroot;
}

#endif

}