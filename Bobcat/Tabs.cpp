// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2026, İsmail Yılmaz

#include "Bobcat.h"

#define LLOG(x)  // RLOG(x)
#define LDUMP(x) // RDUMP(x)

namespace Upp {

static int GetTabHeight()
{
	return GetStdFontCy() * 2 + 12;
}

static Font GetTabSubFont()
{
	int fh = StdFont().GetHeight();
	if(fh <= 0)
		fh = GetStdFontCy();
	return StdFont().Height(max(8, fh * 85 / 100));
}

static Rect GetTabCloseRect(const Rect& r)
{
	return RectC(r.right - 24, r.top + (r.Height() - 16) / 2, 16, 16);
}

static WString sNavElideText(const String& s, const Font& f, int maxcx)
{
	// TODO: Move to Utils.cpp
	if(maxcx <= 0 || s.IsEmpty())
		return WString();

	WString ws = s.ToWString();
	if(GetTextSize(ws, f).cx <= maxcx)
		return ws;

	const WString ell(wchar(0x2026), 1);
	if(GetTextSize(ell, f).cx >= maxcx)
		return ell;

	int lo = 0, hi = ws.GetCount();
	while(lo < hi) {
		int mid = (lo + hi + 1) / 2;
		if(GetTextSize(ws.Left(mid) + ell, f).cx <= maxcx)
			lo = mid;
		else
			hi = mid - 1;
	}
	return lo > 0 ? ws.Left(lo) + ell : ell;
}

TabBar::TabBar(Bobcat& ctx_)
: ctx(ctx_)
, pos(-1, -1)
, cursor(-1)
, tabcy(GetTabHeight())
, tabswidth(200)
, closetab(-1)
, pressed(false)
, dnd(false)
{
	sframe.Left(SizePos(), tabswidth).Hide();
	sb.WhenScroll = [this] { Refresh(); };
	AddFrame(sb.AutoHide());
	WhenClose = THISFN(OnClose);
	WhenBar = THISFN(OnBar);
	ctx.view.AddFrame(sframe);
}

void TabBar::Paint(Draw& w)
{
	Size sz = GetSize();
	Color face = SColorFace();
	w.DrawRect(sz, face);

	int q = ctx.stack.GetCursor();
	int count = ctx.stack.GetCount();

	w.Clip(sz);
	for(int i = 0, sc = sb; i < count; i++) {
		Terminal& term = AsTerminal(ctx.stack[i]);
		int y = i * tabcy - sc;

		if(y > sz.cy)
			break;

		if(y + tabcy < 0)
			continue;

		Rect rect = RectC(0, y, sz.cx, tabcy);

		DisplayInfo info;
		info.title   = term.GetTitle();
		info.focus   = (i == q);
		info.hover   = (i == cursor);
		info.dnd     = (dnd && info.hover);
		info.showmsg = true;
		info.icon    = Images::Terminal();

		SetStatusDisplayInfo(term, info, false);

		if((info.hover || info.focus) && !dnd) {
			bool pressedbtn = (closetab == i);
			bool hot = info.hover && GetCloseRect(i).Contains(pos);
			info.state = pressedbtn ? CTRL_PRESSED : hot ? CTRL_HOT : CTRL_NORMAL;
		}

		StdTabDisplay().Paint(w, rect, RawToValue(info), SColorText, face, 0);

		bool showsep = (i + 1 < count)
					&& (i != q) && (i + 1 != q)
					&& (i != cursor) && (i + 1 != cursor);
		if(showsep) {
			Color sepc = Blend(face, SColorShadow(), 110);
			w.DrawRect(4, y + tabcy - 1, max(0, sz.cx - 8), 1, sepc);
		}
	}
	w.End();
}

void TabBar::Animate()
{
	if(!IsVisible()) {
		KillTimeCallback(TIMEID_BLINK);
		return;
	}

	auto HasAnim = [&](const Ctrl& c) -> bool {
		Terminal& t = AsTerminal(const_cast<Ctrl&>(c));
		ProgramInfo pinfo = GetProgramInfo(t);
		return !t.IsRunning()
			 || t.IsRoot()
			 || t.IsFailure()
			 || t.IsAsking()
			 || t.InProgress()
			 || pinfo.IsWorking()
			 || pinfo.IsError()
			 || pinfo.IsBlocked()
			 || pinfo.IsUrgent();
	};

	if(FindMatch(ctx.stack, HasAnim) >= 0) {
		if(!ExistsTimeCallback(TIMEID_BLINK))
			SetTimeCallback(-30, [this] { Refresh(); }, TIMEID_BLINK);
	}
	else {
		KillTimeCallback(TIMEID_BLINK);
	}

	Refresh();
}

void TabBar::Layout()
{
	Sync();
}

void TabBar::State(int reason)
{
	ParentCtrl::State(reason);
	if(reason == SHOW)
		Animate();
}

Rect TabBar::GetCloseRect(int i) const
{
	return GetTabCloseRect(RectC(0, i * tabcy - sb, GetSize().cx, tabcy));
}

void TabBar::SyncSb()
{
	int count = ctx.stack.GetCount();
	int page = GetSize().cy;
	sb.SetTotal(count * tabcy);
	sb.SetPage(page);

	int q = ctx.stack.GetCursor();
	if(q >= 0 && q < count) {
		int y = q * tabcy;
		if(y < (int)sb)
			sb = y;
		else
		if(y + tabcy > (int)sb + page)
			sb = min(y, y + tabcy - page);
	}
}

int TabBar::GetTab(Point p) const
{
	Size sz = GetSize();
	if(p.x >= 0 && p.x < sz.cx && p.y + (int)sb >= 0) {
		int i = (p.y + (int)sb) / tabcy;
		if(i >= 0 && i < ctx.stack.GetCount())
			return i;
	}
	return -1;
}

void TabBar::SyncHot()
{
	int h = GetTab(pos);
	if(h != cursor) {
		cursor = h;
		Refresh();
	}

	if(IsReadOnly())
		cursor = -1;
}

void TabBar::LeftDown(Point p, dword keyflags)
{
	if(!IsEditable())
		return;

	int h = GetTab(p);
	if(h >= 0) {
		if((h == cursor || h == ctx.stack.GetCursor()) && GetCloseRect(h).Contains(p)) {
			closetab = h;
			Refresh();
			return;
		}
		if(ctx.stack[h].IsEnabled()) {
			ctx.stack.Goto(h);
			SyncSb();
		}
	}
	pressed = true;
}

void TabBar::LeftUp(Point p, dword keyflags)
{
	if(closetab >= 0) {
		if(GetCloseRect(closetab).Contains(p))
			WhenClose(closetab);
		closetab = -1;
		Refresh();
	}
	pressed = false;
}

void TabBar::MouseMove(Point p, dword keyflags)
{
	pos = p;
	SyncHot();
}

void TabBar::MouseWheel(Point p, int zdelta, dword keyflags)
{
	sb.Wheel(zdelta, 16);
}

void TabBar::RightDown(Point p, dword keyflags)
{
	int h = GetTab(p);
	if(h >= 0) {
		if(ctx.stack[h].IsEnabled()) {
			ctx.stack.Goto(h);
			SyncSb();
		}
	}
	MenuBar::Execute([this, h](Bar& menu) { WhenBar(h, menu); });
}

void TabBar::MiddleDown(Point p, dword keyflags)
{
//    int h = GetTab(p);
//    if(h >= 0)
//        WhenClose(h);
}

void TabBar::DragAndDrop(Point p, PasteClip& d)
{
	int h = GetTab(p);
	if(h >= 0) {
		cursor = h;
		Ctrl& ctrl = ctx.stack[h];
		ctrl.DragAndDrop(p, d);
		dnd = d.IsAccepted();
		Refresh();
	}
	else {
		cursor = -1;
		dnd = false;
		Refresh();
	}
}

void TabBar::DragLeave()
{
	CancelMode();
}

void TabBar::CancelMode()
{
	cursor = -1;
	closetab = -1;
	pressed = false;
	dnd = false;
	Refresh();
}

void TabBar::MouseLeave()
{
	CancelMode();
}

void TabBar::Sync()
{
	tabcy = GetTabHeight();

	auto type = decode(
		ctx.settings.tabsalignment, "right",
		SplitterFrame::RIGHT,
		SplitterFrame::LEFT
	);

	if(sframe.GetType() != type)
		sframe.Set(SizePos(), tabswidth, type);

	sframe.Show(ctx.settings.showtabs);

	SyncSb();
	Animate();
}

void TabBar::OnClose(int i)
{
	ctx.RemoveTerminal(AsTerminal(ctx.stack[i]));
}

void TabBar::OnBar(int i, Bar& bar)
{
	if(i >= 0 && i < ctx.stack.GetCount())
		AsTerminal(ctx.stack[i]).ContextMenu(bar);
	else
		ctx.TermMenu(bar);
}

struct StdTabDisplayCls : Display
{
	void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const override
	{
		const DisplayInfo& info = q.To<DisplayInfo>();
		if(r.IsEmpty())
			return;

		const Button::Style& z = Button::StyleNormal();
		Color accent = SColorHighlight();

		if(info.dnd) {
			ChPaint(w, r, Colorize(z.look[CTRL_HOT], accent));
			const Image& dico = Images::DropClipHD();
			w.DrawImage(r.CenterRect(min(dico.GetSize(), r.GetSize())), dico);
			return;
		}

		// Tab surface
		int surfstate = info.hover ? CTRL_HOT : CTRL_NORMAL;
		Color surfink = ink;
		if(info.focus || info.hover) {
			ChPaint(w, r, z.look[surfstate]);
			surfink = Nvl(z.textcolor[surfstate], ink);
		}

		// Left accent / alert indicator
		bool hasalert = !IsNull(info.msgcolor) && !info.msg.IsEmpty()
					 && (info.urgent || info.msgcolor == SRed() || info.msgcolor == Yellow());
		Color cc = info.focus ? accent : SColorShadow();
		Color barc = (hasalert && info.showmsg) ? info.msgcolor : cc;
		w.DrawRect(r.left + 3, r.top + 6, 4, max(0, r.Height() - 12), barc);

		// Close button
		bool showclose = info.hover || info.focus;
		int rightedge = showclose ? r.right - 32 : r.right - 8;

		if(showclose) {
			Rect cr = GetTabCloseRect(r);
			if(info.state != CTRL_NORMAL)
				ChPaint(w, cr, z.look[info.state]);
			const Image& cimg = Images::Delete();
			Point cp = cr.CenterPoint() - cimg.GetSize() / 2;
			w.DrawImage(cp.x, cp.y, info.hover ? cimg : DisabledImage(cimg));
		}

		// Title & status geometry
		int tx = r.left + 15;
		int icx = IsNull(info.icon) ? 0 : info.icon.GetSize().cx;
		int icy = IsNull(info.icon) ? 0 : info.icon.GetSize().cy;
		int mcx = IsNull(info.mimg) ? 0 : info.mimg.GetSize().cx;
		int mcy = IsNull(info.mimg) ? 0 : info.mimg.GetSize().cy;
		int iconcol = max(icx, info.msg.IsEmpty() ? 0 : mcx);
		int textx = tx + (iconcol > 0 ? iconcol + 4 : 0);
		int maxtx = max(0, rightedge - textx);

		Font tfont = StdFont().Bold(info.focus);
		int th = max(tfont.GetCy(), icy);
		int ty = r.top + (r.Height() - th) / 2;

		if(!info.msg.IsEmpty()) {
			Font sfont = GetTabSubFont();
			int sh = max(sfont.GetCy(), mcy);
			int gap = 2;
			ty = r.top + (r.Height() - th - sh - gap) / 2;

			if(info.showmsg) {
				bool dark = Grayscale(paper) < 128;
				Color rawmc = Nvl(info.msgcolor, surfink);
				Color msgink = dark ? Blend(rawmc, surfink, 48) : Blend(rawmc, surfink, 115);

				int sy = ty + th + gap;
				if(mcx > 0) {
					bool isprog = info.msgcolor == SCyan();
					Image mimg = isprog ? info.mimg : Colorize(info.mimg, msgink);
					w.DrawImage(tx + (iconcol - mcx) / 2, sy + (sh - mcy) / 2, mimg);
				}
				WString msg = sNavElideText(info.msg, sfont, maxtx);
				w.DrawText(textx, sy + (sh - sfont.GetCy()) / 2, msg, sfont, msgink);
			}
		}

		if(icx > 0)
			w.DrawImage(tx + (iconcol - icx) / 2, ty + (th - icy) / 2, info.icon);

		Color titleink = info.focus ? surfink : info.hover ? Blend(surfink, paper, 28) : Blend(ink, paper, 76);
		WString title = sNavElideText(info.title, tfont, maxtx);
		w.DrawText(textx, ty + (th - tfont.GetCy()) / 2, title, tfont, titleink);
	}
};

const Display& StdTabDisplay()
{
	return Single<StdTabDisplayCls>();
}

}