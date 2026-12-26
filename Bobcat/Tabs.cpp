// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2026, İsmail Yılmaz

#include "Bobcat.h"

#define LLOG(x)  // RLOG(x)
#define LDUMP(x) // RDUMP(x)

namespace Upp {

static int GetTabHeight()
{
	return GetStdFontCy() * 2 + Zy(12);
}

static Rect GetTabCloseRect(const Rect& r)
{
	Size csz = max(Size(Zx(16), Zy(16)), Images::Delete().GetSize());
	return Rect(r.right - Zx(8) - csz.cx, r.top, r.right - Zx(8), r.bottom).CenterRect(csz);
}

static void DrawTabSurface(Draw& w, const Rect& r, const DisplayInfo& info, const Button::Style& z, Color& ink)
{
	int state = info.hover ? CTRL_HOT : CTRL_NORMAL;
	if(info.focus || info.hover) {
		ChPaint(w, r, z.look[state]);
		ink = Nvl(z.textcolor[state], ink);
	}
}

static void DrawTabAccent(Draw& w, const Rect& r, const DisplayInfo& info)
{
	Color cc = info.focus ? SColorHighlight() : SColorShadow();
	Color barc = (info.IsAlert() && info.showmsg) ? info.msgcolor : cc;
	w.DrawRect(r.left + Zx(3), r.top + Zy(6), Zx(4), max(0, r.Height() - Zy(12)), barc);
}

static void DrawTabClose(Draw& w, const Rect& r, const DisplayInfo& info, const Button::Style& z)
{
	if(!info.hover)
		return;

	Rect cr = GetTabCloseRect(r);
	if(info.state != CTRL_NORMAL)
		ChPaint(w, cr, z.look[info.state]);
	const Image& cimg = Images::Delete();
	w.DrawImage(cr.CenterRect(cimg.GetSize()), cimg);
}

static void DrawTabContent(Draw& w, const Rect& r, const DisplayInfo& info, Color ink, Color paper)
{
	int rightedge = info.hover ? GetTabCloseRect(r).left - Zx(8) : r.right - Zx(8);
	int tx = r.left + Zx(15);
	Size isz = IsNull(info.icon) ? Size(0, 0) : info.icon.GetSize();
	int iconcol = max(isz.cx, Zy(16));
	int textx = tx + iconcol + Zx(4);
	int maxtx = max(0, rightedge - textx);

	Font tfont = StdFont().Bold(info.focus);
	int th = max(GetStdFontCy(), isz.cy);
	int ty = r.top + (r.Height() - th) / 2;

	Font sfont;
	int sy = 0;
	Color msgink = Null;
	bool hasstatus = !info.msg.IsEmpty() || !IsNull(info.mimg) || info.IsAlert();
	bool drawstatus = hasstatus && info.showmsg && (!info.msg.IsEmpty() || !IsNull(info.mimg));
	if(hasstatus) {
		sfont = GetSubUiFont();
		int sh = sfont.GetCy();
		int gap = Zy(2);
		ty = r.top + (r.Height() - th - sh - gap) / 2;
		sy = ty + th + gap;

		if(drawstatus) {
			msgink = BlendStatusInk(info.msgcolor, ink, paper);
			if(!IsNull(info.mimg)) {
				Size mraw = info.mimg.GetSize();
				int maxm = min(iconcol, sh);
				if(mraw.cx > 0 && mraw.cy > 0 && maxm > 0) {
					Size msz = (mraw.cx > maxm || mraw.cy > maxm)
					         ? GetFitSize(mraw, Size(maxm, maxm))
					         : mraw;
					bool isprog = info.msgcolor == SCyan();
					Image mimg = isprog ? info.mimg : Colorize(info.mimg, msgink);
					w.DrawImage(RectC(tx, sy, iconcol, sh).CenterRect(msz), mimg);
				}
			}
		}
	}

	if(isz.cx > 0 && isz.cy > 0)
		w.DrawImage(RectC(tx, ty, iconcol, th).CenterRect(isz), info.icon);

	Color titleink = info.focus ? ink : info.hover ? Blend(ink, paper, 28) : Blend(ink, paper, 76);
	if(maxtx > 0) {
		w.Clip(RectC(textx, r.top, maxtx, r.Height()));
		if(drawstatus && !info.msg.IsEmpty())
			DrawTextEllipsis(w, textx, sy, maxtx, info.msg, "...", sfont, msgink);
		if(!info.title.IsEmpty())
			DrawTextEllipsis(w, textx, ty + (th - tfont.GetCy()) / 2, maxtx, info.title, "...", tfont, titleink);
		w.End();
	}
}

static void PaintTab(Draw& w, const Rect& r, const DisplayInfo& info, Color ink, Color paper,
					bool lifted = false, bool ghost = false)
{
	if(r.IsEmpty())
		return;

	const Button::Style& z = Button::StyleNormal();
	if(info.dnd) {
		ChPaint(w, r, Colorize(z.look[CTRL_HOT], SColorHighlight()));
		const Image& dico = Images::DropClipHD();
		Size dsz = dico.GetSize();
		if(dsz.cx > r.Width() || dsz.cy > r.Height())
			dsz = GetFitSize(dsz, r.GetSize());
		w.DrawImage(r.CenterRect(dsz), dico);
		return;
	}

	Color surfink = ink;
	if(lifted)
		w.DrawRect(r, Blend(paper, SColorShadow(), 45));
	else
	if(ghost) {
		ChPaint(w, r, z.look[CTRL_HOT]);
		surfink = Nvl(z.textcolor[CTRL_HOT], ink);
	}
	else {
		DrawTabSurface(w, r, info, z, surfink);
		DrawTabClose(w, r, info, z);
	}
	DrawTabAccent(w, r, info);
	DrawTabContent(w, r, info, surfink, paper);
}

TabBar::TabBar(Bobcat& ctx_)
: ctx(ctx_)
, pos(-1, -1)
, cursor(-1)
, tabcy(GetTabHeight())
, tabswidth(Zx(200))
, closetab(-1)
, clicktab(-1)
, dragdst(-1)
, dragins(-1)
, animinterval(0)
, blinking(false)
, dnd(false)
, dragswap(false)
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
	int sc = sb;
	int activedrag = dragctrl ? ctx.stack.Find(*dragctrl) : -1;
	int insseam = (activedrag >= 0 && !dragswap && dragins >= 0 && dragins <= count) ? dragins : -1;
	int swapdst = (activedrag >= 0 && dragswap) ? dragdst : -1;

	w.Clip(sz);
	for(int i = 0; i < count; i++) {
		int y = i * tabcy - sc;
		if(y > sz.cy)
			break;
		if(y + tabcy < 0)
			continue;

		Rect rect = RectC(0, y, sz.cx, tabcy);
		if(!w.IsPainting(rect))
			continue;

		Terminal& term = AsTerminal(ctx.stack[i]);
		bool lifted = (activedrag == i);
		bool isdst = (swapdst == i);

		DisplayInfo info;
		info.title   = term.GetTitle();
		info.focus   = (i == q);
		info.hover   = (activedrag < 0 && i == cursor);
		info.dnd     = (dnd && info.hover);
		info.showmsg = true;
		info.icon    = Images::Terminal();

		SetStatusDisplayInfo(term, info, false);

		if(info.hover && !dnd) {
			bool pressedbtn = (closetab == i);
			bool hot = GetCloseRect(i).Contains(pos);
			info.state = pressedbtn ? CTRL_PRESSED : hot ? CTRL_HOT : CTRL_NORMAL;
		}

		PaintTab(w, rect, info, SColorText(), face, lifted);

		if(isdst)
			DrawFatFrame(w, rect, SColorHighlight(), max(2, Zx(2)));

		int next = i + 1;
		bool showsep = next < count && next != insseam
					&& findarg(i, q, cursor, activedrag, swapdst) < 0
					&& findarg(next, q, cursor, activedrag, swapdst) < 0;
		if(showsep) {
			Color sepc = Blend(face, SColorShadow(), 110);
			w.DrawRect(Zx(4), y + tabcy - 1, max(0, sz.cx - Zx(8)), 1, sepc);
		}
	}

	if(insseam >= 0) {
		int x = Zx(4);
		int lw = max(0, sz.cx - Zx(8));
		int y = clamp(insseam * tabcy - sc - 1, 2, max(2, sz.cy - 4));
		if(lw > 0 && sz.cy >= 6)
			DrawHorzDrop(w, x, y, lw);
	}
	w.End();
}

void TabBar::Animate()
{
	if(!IsVisible()) {
		KillTimeCallback(TIMEID_BLINK);
		animinterval = 0;
		return;
	}

	int interval = 0;
	for(int i = 0; i < ctx.stack.GetCount(); i++) {
		int iv = AsTerminal(ctx.stack[i]).GetStatusAnimationInterval();
		if(iv > 0)
			interval = interval ? min(interval, iv) : iv;
		if(interval == 40)
			break;
	}

	if(interval > 0) {
		if(!ExistsTimeCallback(TIMEID_BLINK) || animinterval != interval) {
			KillTimeCallback(TIMEID_BLINK);
			animinterval = interval;
			SetTimeCallback(-interval, [this] { OnBlink(); }, TIMEID_BLINK);
		}
	}
	else {
		KillTimeCallback(TIMEID_BLINK);
		animinterval = 0;
	}

	Refresh();
}

void TabBar::OnBlink()
{
	if(!IsVisible()) {
		KillTimeCallback(TIMEID_BLINK);
		animinterval = 0;
		return;
	}
	if(dragctrl)
		return;

	Size sz = GetSize();
	int count = ctx.stack.GetCount();
	int interval = 0;

	for(int i = 0, sc = sb; i < count; i++) {
		int iv = AsTerminal(ctx.stack[i]).GetStatusAnimationInterval();
		if(!iv)
			continue;
		interval = interval ? min(interval, iv) : iv;
		int y = i * tabcy - sc;
		if(y <= sz.cy && y + tabcy >= 0)
			Refresh(RectC(0, y, sz.cx, tabcy));
	}

	if(interval != animinterval)
		Animate();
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

bool TabBar::ComputeDrop(Point p, int src, bool swap, int& dst, int& ins) const
{
	dst = -1;
	ins = -1;

	int count = ctx.stack.GetCount();
	if(count < 2 || src < 0 || src >= count)
		return false;

	int yabs = p.y + (int)sb;
	int hover = yabs / tabcy;
	bool after = false;
	if(yabs < 0) {
		if(swap)
			return false;
		hover = 0;
	}
	else
	if(hover >= count) {
		if(swap)
			return false;
		hover = count - 1;
		after = true;
	}
	else
		after = (yabs - hover * tabcy) >= tabcy / 2;

	if(swap) {
		if(hover == src)
			return false;
		dst = hover;
		return true;
	}

	int seam = hover + (after ? 1 : 0);
	int target = src < seam ? seam - 1 : seam;
	if(target == src || target < 0 || target >= count)
		return false;

	dst = target;
	ins = seam;
	return true;
}

Image TabBar::MakeDragSample(int id)
{
	int gw = max(0, GetSize().cx - Zx(4));
	if(id < 0 || id >= ctx.stack.GetCount() || gw <= 0 || tabcy <= 0)
		return Null;

	Terminal& term = AsTerminal(ctx.stack[id]);
	Color face = SColorFace();

	DisplayInfo info;
	info.title   = term.GetTitle();
	info.focus   = true;
	info.hover   = false;
	info.dnd     = false;
	info.showmsg = true;
	info.icon    = Images::Terminal();
	SetStatusDisplayInfo(term, info, false);

	Size gsz(gw, tabcy);
	ImageDraw iw(gsz);
	iw.DrawRect(gsz, face);
	PaintTab(iw, Rect(gsz), info, SColorText(), face, false, true);
	iw.Alpha().DrawRect(gsz, GrayColor(215));
	return iw;
}

void TabBar::SyncSb()
{
	int count = ctx.stack.GetCount();
	int page = GetSize().cy;
	sb.SetTotal(count * tabcy);
	sb.SetPage(page);

	int q = ctx.stack.GetCursor();
	if(q >= 0 && q < count)
		sb.ScrollInto(q * tabcy, tabcy);
}

int TabBar::GetTab(Point p) const
{
	if(!Rect(GetSize()).Contains(p))
		return -1;
	int i = (p.y + (int)sb) / tabcy;
	return i >= 0 && i < ctx.stack.GetCount() ? i : -1;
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

	clicktab = -1;
	closetab = -1;
	int h = GetTab(p);
	if(h >= 0) {
		if(h == cursor && GetCloseRect(h).Contains(p)) {
			closetab = h;
			Refresh();
			return;
		}
		clicktab = h;
	}
}

void TabBar::LeftUp(Point p, dword keyflags)
{
	if(closetab >= 0) {
		if(GetCloseRect(closetab).Contains(p))
			WhenClose(closetab);
		closetab = -1;
		Refresh();
	}
	if(clicktab >= 0) {
		int h = clicktab;
		clicktab = -1;
		if(h < ctx.stack.GetCount() && GetTab(p) == h && ctx.stack[h].IsEnabled()) {
			ctx.stack.Goto(h);
			SyncSb();
		}
	}
}

void TabBar::LeftDrag(Point p, dword keyflags)
{
	if(!IsEditable() || dragctrl || closetab >= 0 || clicktab < 0 || ctx.stack.GetCount() < 2) {
		clicktab = -1;
		return;
	}

	int id = clicktab;
	clicktab = -1;
	if(id >= ctx.stack.GetCount())
		return;

	dragctrl = &ctx.stack[id];
	cursor = -1;
	Refresh();

	DoDragAndDrop(InternalClip(*this, "bobcat-tab"), MakeDragSample(id), DND_MOVE | DND_COPY);

	dragctrl = nullptr;
	dragdst = -1;
	dragins = -1;
	dragswap = false;
	closetab = -1;
	clicktab = -1;
	Refresh();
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
	clicktab = -1;
	closetab = -1;
	int h = GetTab(p);
	if(h >= 0 && ctx.stack[h].IsEnabled()) {
		ctx.stack.Goto(h);
		SyncSb();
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
	if(IsDragAndDropSource() && dragctrl) {
		int src = ctx.stack.Find(*dragctrl);
		bool swap = GetCtrl();
		int dst = -1;
		int ins = -1;
		if(src >= 0 && ComputeDrop(p, src, swap, dst, ins)) {
			if(AcceptInternal<TabBar>(d, "bobcat-tab")) {
				Ptr<TabBar> self = this;
				Ptr<Ctrl> moved = dragctrl;
				Ptr<Ctrl> target = &ctx.stack[dst];
				PostCallback([self, moved, target, swap] {
					if(!self || !moved || !target)
						return;
					int s = self->ctx.stack.Find(*moved);
					int t = self->ctx.stack.Find(*target);
					if(s < 0 || t < 0 || s == t)
						return;
					if(swap)
						self->ctx.stack.Swap(s, t);
					else {
						int step = s < t ? 1 : -1;
						for(int i = s; i != t; i += step)
							self->ctx.stack.Swap(i, i + step);
					}
					self->SyncSb();
					self->Refresh();
				});
				return;
			}
			if(dragdst != dst || dragins != ins || dragswap != swap) {
				dragdst = dst;
				dragins = ins;
				dragswap = swap;
				Refresh();
			}
		}
		else
		if(dragdst >= 0 || dragins >= 0 || dragswap) {
			dragdst = -1;
			dragins = -1;
			dragswap = false;
			Refresh();
		}
		return;
	}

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

void TabBar::DragRepeat(Point p)
{
	if(!IsDragAndDropSource() || !dragctrl)
		return;

	int zone = Zy(16);
	int dy = 0;
	if(p.y < zone)
		dy = -max(Zy(4), tabcy / 3);
	else
	if(p.y > GetSize().cy - zone)
		dy = max(Zy(4), tabcy / 3);

	bool changed = false;
	if(dy) {
		int oldsb = sb;
		sb.Set(oldsb + dy);
		changed = (int) sb != oldsb;
	}

	bool swap = GetCtrl();
	if(swap != dragswap) {
		dragswap = swap;
		changed = true;
	}

	if(changed) {
		int src = ctx.stack.Find(*dragctrl);
		if(src >= 0)
			ComputeDrop(p, src, dragswap, dragdst, dragins);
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
	clicktab = -1;
	dragdst = -1;
	dragins = -1;
	dragswap = false;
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
	if(i < 0 || i >= ctx.stack.GetCount())
		return;
	Ptr<TabBar> self = this;
	Ptr<Ctrl> target = &ctx.stack[i];
	PostCallback([self, target] {
		if(self && target && self->ctx.stack.Find(*target) >= 0)
			self->ctx.RemoveTerminal(AsTerminal(*target));
	});
}

void TabBar::OnBar(int i, Bar& bar)
{
	if(i >= 0 && i < ctx.stack.GetCount())
		AsTerminal(ctx.stack[i]).ContextMenu(bar);
	else
		ctx.TermMenu(bar);
}

}