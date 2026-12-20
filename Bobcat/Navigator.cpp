// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2026, İsmail Yılmaz

#include "Bobcat.h"

#define LLOG(x)  // RLOG(x)
#define LDUMP(x) // RDUMP(x)

namespace Upp {

#define KEYGROUPNAME "Navigator"
#define KEYNAMESPACE NavigatorKeys
#define KEYFILE <Bobcat/Navigator.key>
#include <CtrlLib/key_source.h>

using namespace NavigatorKeys;

static Rect GetItemInnerRect(const Rect& view)
{
	return Rect(view.left + 11, view.top + 6, view.right - 6, view.bottom - 6);
}

static Rect GetItemPreviewRect(const Rect& view)
{
	return GetItemInnerRect(view).Deflated(1);
}

static WString STabElideText(const String& s, const Font& f, int maxcx)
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

static void DrawStatusBadge(Draw& w, const Rect& area, const DisplayInfo& info, const Button::Style& z)
{
	int maxw = max(0, area.Width() - Zx(16));
	int maxh = max(0, area.Height() - Zy(16));
	if(maxw < Zx(28) || maxh < Zy(24))
		return;

	Color face = SColorFace();
	Color text = SColorText();
	bool dark = Grayscale(face) < 128;
	Color rawmc = Nvl(info.msgcolor, text);
	Color msgink = dark ? Blend(rawmc, text, 48) : Blend(rawmc, text, 115);

	bool isprog = info.msgcolor == SCyan();
	Image mimg = IsNull(info.mimg) ? Null : (isprog ? info.mimg : Colorize(info.mimg, msgink));

	int padx = Zx(12);
	int pady = Zy(6);
	int maximg = clamp(min(maxw, maxh) / 3, Zy(16), Zy(32));
	Size imgsz = IsNull(mimg) ? Size(0, 0) : GetFitSize(mimg.GetSize(), Size(maximg, maximg));

	Font f = StdFont().Bold();
	int maxtx = max(0, maxw - padx * 2);
	WString msg = STabElideText(info.msg, f, maxtx);
	Size txtsz = msg.IsEmpty() ? Size(0, 0) : Size(GetTextSize(msg, f).cx, f.GetCy());
	int gap = (imgsz.cy > 0 && txtsz.cy > 0) ? Zy(4) : 0;

	int bw = min(maxw, max(Zx(48), max(imgsz.cx, txtsz.cx) + padx * 2));
	int bh = min(maxh, pady * 2 + imgsz.cy + gap + txtsz.cy);
	Rect badge = area.CenterRect(Size(bw, bh));

	ChPaint(w, badge, z.look[CTRL_NORMAL]);

	int cy = badge.top + max(0, (badge.Height() - imgsz.cy - gap - txtsz.cy) / 2);
	if(imgsz.cy > 0) {
		Rect ir = RectC(badge.left + (badge.Width() - imgsz.cx) / 2, cy, imgsz.cx, imgsz.cy);
		w.DrawImage(ir, mimg);
		cy += imgsz.cy + gap;
	}
	if(txtsz.cy > 0)
		w.DrawText(badge.left + (badge.Width() - txtsz.cx) / 2, cy, msg, f, msgink);
}

Navigator::Item::Item()
: dnd(false)
, pressed(false)
{
	CtrlLayout(*this);
	WhenAction = [this] { if(ctrl) WhenItem(*ctrl); };
	close.Image(Images::Delete());
	close << [this] { if(ctrl) WhenClose(*ctrl); };
	close.Tip(t_("Close terminal"));
	close.Hide();
}

void Navigator::Item::SyncClose()
{
	bool active = ctrl && ctrl->ctx.stack.GetActiveCtrl() == ~ctrl;
	close.Show(active || HasFocus() || HasMouseDeep());
}

void Navigator::Item::GotFocus()
{
	WhenFocus(GetRect());
	SyncClose();
	Refresh();
	if(Navigator *nav = dynamic_cast<Navigator*>(GetParent()); nav)
		nav->Refresh();
}

void Navigator::Item::LostFocus()
{
	SyncClose();
	Refresh();
	if(Navigator *nav = dynamic_cast<Navigator*>(GetParent()); nav)
		nav->Refresh();
}

void Navigator::Item::Paint(Draw& w)
{
	Rect q = GetView();
	Rect inner = GetItemInnerRect(q);
	if(inner.Width() <= 2 || inner.Height() <= 2)
		return;

	const Button::Style& z = Button::StyleNormal();
	bool hot = HasMouseDeep();
	bool focus = HasFocus();
	bool active = ctrl && ctrl->ctx.stack.GetActiveCtrl() == ~ctrl;
	int surfstate = (hot || focus) ? CTRL_HOT : CTRL_NORMAL;

	w.DrawRect(q, SColorFace());
	if(active || focus || hot || dnd)
		ChPaint(w, q, z.look[surfstate]);

	// Inner terminal preview
	Color paper = ctrl ? ctrl->GetColor(TerminalCtrl::COLOR_PAPER) : SColorFace();
	Rect pbox = inner.Deflated(1);
	w.DrawRect(pbox, paper);
	if(!IsNull(img)) {
		Size isz = GetFitSize(img.GetSize(), pbox.GetSize());
		w.DrawImage(pbox.CenterRect(isz), img);
	}
	DrawFrame(w, inner, SColorShadow(), SColorShadow());

	bool hasalert = false;
	DisplayInfo info;
	if(ctrl) {
		if(dnd) {
			ChPaint(w, pbox, Colorize(z.look[CTRL_HOT], SColorHighlight()));
			const Image& ico = Images::DropClipHD();
			Size isz = min(ico.GetSize(), pbox.GetSize());
			w.DrawImage(pbox.CenterRect(isz), ico);
		}
		else {
			SetStatusDisplayInfo(*ctrl, info, true);
			hasalert = !IsNull(info.msgcolor) && !info.msg.IsEmpty()
					&& (info.urgent || info.msgcolor == SRed() || info.msgcolor == Yellow());
			if(info.showmsg && (!info.msg.IsEmpty() || !IsNull(info.mimg)))
				DrawStatusBadge(w, pbox, info, z);
		}
	}

	// Left accent / alert indicator matching TabBar's Chameleon frame
	Color cc = active ? SColorHighlight() : focus ? Blend(SColorShadow(), SColorText(), 128) : SColorShadow();
	Color barc = (hasalert && info.showmsg) ? info.msgcolor : cc;
	w.DrawRect(q.left + 3, q.top + 6, 4, max(0, q.Height() - 12), barc);
}

void Navigator::Item::LeftDown(Point pt, dword keyflags)
{
	pressed = true;
}

void Navigator::Item::LeftUp(Point pt, dword keyflags)
{
	bool click = pressed && Rect(GetSize()).Contains(pt);
	pressed = false;
	if(click)
		Action();
}

void Navigator::Item::MouseEnter(Point pt, dword keyflags)
{
	SyncClose();
	Refresh();
	if(Navigator *nav = dynamic_cast<Navigator*>(GetParent()); nav)
		nav->Refresh();
}

void Navigator::Item::MouseLeave()
{
	dnd = false;
	pressed = false;
	Ptr<Item> self = this;
	PostCallback([self] {
		if(self) {
			self->SyncClose();
			self->Refresh();
			if(Navigator *nav = dynamic_cast<Navigator*>(self->GetParent()); nav)
				nav->Refresh();
		}
	});
}

void Navigator::Item::DragAndDrop(Point pt, PasteClip& d)
{
	if(ctrl) {
		ctrl->DragAndDrop(pt, d);
		dnd = d.IsAccepted();
		Refresh();
	}
}

void Navigator::Item::CancelMode()
{
	dnd = false;
	pressed = false;
	SyncClose();
	Refresh();
}

void Navigator::Item::DragLeave()
{
	CancelMode();
}

Navigator::Navigator(Bobcat& ctx_)
: ctx(ctx_)
, swapanim(false)
{
	Hide();
	SetFrame(NullFrame());
	CtrlLayout(bar);
	icon.SetDisplay(StdCenterDisplay());
	status.SetDisplay(StdRightDisplay());
	icon <<= Images::Find();
	bar.search.AddFrame(icon);
	bar.search.AddFrame(status);
	bar.search.WantFocus();
	bar.newterm.Image(Images::Add());
	bar.newterm.Tip(t_("Open new terminal"));
	bar.close.Image(Images::Delete()).Tip(t_("Close navigator"));
	bar.profiles.Image(Images::ChevronDown());
	bar.profiles.Tip(t_("Open new terminal from..."));
	bar.newterm << [this] { ctx.NewTerminalFromActiveProfile(); };
	bar.profiles << [this] { OpenProfileMenu(ctx); };
	bar.search << [this] { Search(); };
	bar.close << [this] { WhenClose(); };
	AddFrame(bar.Height(GetStdBarHeight()));
	AddFrame(sb);
	sb.AutoHide();
	sb.WhenScroll = [this] { SyncItemLayout(); Refresh(); };

	WhenBar   = [this](Bar& menu) { ctx.TermMenu(menu); };
	WhenClose = [this]()          { ctx.ToggleNavigator(); };
	WhenGotoItem = [this](Ctrl& c) {
		Ptr<Navigator> self = this;
		Ptr<Ctrl> target = &c;
		PostCallback([self, target] {
			if(self && self->IsShown() && target) {
				self->ctx.ToggleNavigator();
				self->ctx.stack.Goto(*target);
			}
		});
	};
	WhenRemoveItem = [this](Ctrl& c) { ctx.RemoveTerminal(AsTerminal(c)); };

	ctx.window.Add(SizePos());
}

Navigator::~Navigator()
{
	KillTimeCallback(TIMEID_SYNC);
	KillTimeCallback(TIMEID_BLINK);
	Ctrl::Hide();
	items.Clear();
}

Navigator& Navigator::Show(bool ok)
{
	if(!ok) {
		KillTimeCallback(TIMEID_SYNC);
		KillTimeCallback(TIMEID_BLINK);
		Ctrl::Hide();
		items.Clear();
		lastactive = nullptr;
		bar.search.Clear();
		SetSearchResults(0);
		bar.search.Error(false);
		sb.Set(0);
		return *this;
	}

	Ctrl::Show();
	Sync();
	return *this;
}

Navigator& Navigator::Hide()
{
	return Show(false);
}

void Navigator::Search()
{
	int n = SyncItemLayout();
	SetSearchResults(n);
	bar.search.Error(!n && !IsNull(~bar.search));
	Refresh();
}

void Navigator::SetSearchResults(int n)
{
	String txt;
	int total = ctx.stack.GetCount();
	if(!IsNull(~bar.search) && n > 0)
		txt << n << "/" << total;
	SetSearchStatusText(status, txt);
}

bool Navigator::FilterItem(const Item& item)
{
	if(item.ctrl) {
		WString q = ~bar.search;
		if(IsNull(q))
			return true;
		WString s = ~*item.ctrl;
		return ToLower(s).Find(ToLower(q)) >= 0;
	}
	return true;
}

int Navigator::SyncItemLayout()
{
	for(auto& m : items)
		m.Hide();

	WString q = ToLower(WString(~bar.search));
	auto v = FilterRange(items, [&](const Item& item) {
		if(!item.ctrl || IsNull(q))
			return true;
		WString s = ~*item.ctrl;
		return ToLower(s).Find(q) >= 0;
	});
	int cnt = v.GetCount();
	Size viewsize = GetSize();
	if(!cnt) {
		sb.SetTotal(0);
		sb.SetPage(max(0, viewsize.cy));
		return 0;
	}
	if(viewsize.cx <= 0 || viewsize.cy <= 0)
		return cnt;

	constexpr int maxcol = 4;
	int mincsz = Zx(200);
	int fcy = GetStdFontSize().cy;
	int labelgap = Zy(4);
	int labelcy = fcy + Zy(2);
	int pad = Zx(16);
	int vpad = Zy(16);
	Point margins = { Zx(16), max(fcy * 2, labelgap + labelcy + Zy(10)) };

	Size refsize = ctx.stack.GetSize();
	if(refsize.cx <= 0 || refsize.cy <= 0)
		refsize = viewsize;

	Size padbox = Size(100, 100) - GetItemPreviewRect(RectC(0, 0, 100, 100)).GetSize();
	Size psize = GetRatioSize(refsize, max(Zx(120), mincsz - padbox.cx), 0);
	psize.cy = clamp(psize.cy, Zy(76), psize.cx);
	Size cellsize = psize + padbox;

	Size gridsize;
	gridsize.cx = min(max(1, (viewsize.cx - pad * 2 + margins.x) / (cellsize.cx + margins.x)), min(maxcol, cnt));
	gridsize.cy = (cnt + gridsize.cx - 1) / gridsize.cx;

	Size totalsize = gridsize * cellsize + (gridsize - 1) * margins;
	int gridh = totalsize.cy + labelgap + labelcy;

	Point offset;
	offset.x = max(Zx(8), (viewsize.cx - totalsize.cx) / 2);
	offset.y = max(vpad, (viewsize.cy - gridh) / 2);

	sb.SetTotal(gridh + vpad * 2);
	sb.SetPage(viewsize.cy);

	int row = 0, col = 0;
	for(Item& m : v) {
		Point p = offset + Point(col, row) * (cellsize + margins);
		m.SetRect(Rect(p, m.AddFrameSize(cellsize)).OffsetedVert(-sb));
		m.Show();
		if(++col >= gridsize.cx) {
			col = 0;
			row++;
		}
	}

	return cnt;
}

void Navigator::Sync()
{
	if(!IsShown())
		return;

	auto ScheduledSync = [this]
	{
		if(!IsVisible())
			return;
		int cnt = ctx.stack.GetCount();
		if(!cnt) {
			items.Clear();
			SetSearchResults(0);
			bar.search.Error(false);
			Refresh();
			return;
		}
		items.SetCount(cnt);
		for(int i = 0; i < cnt; i++) {
			Item& m = items[i];
			m.ctrl = &AsTerminal(ctx.stack[i]);
			if(!m.IsChild())
				Add(m);
			m.WantFocus();
			m.WhenItem = WhenGotoItem;
			m.WhenClose = WhenRemoveItem;
			m.WhenFocus = [this](Rect r) {
				Size sz = GetSize();
				int labelcy = GetStdFontSize().cy + Zy(6);
				int target = sb;
				if(r.top < 0)
					target = max(0, (int)sb + r.top - Zy(8));
				else
				if(r.bottom + labelcy > sz.cy)
					target = (int)sb + (r.bottom + labelcy - sz.cy) + Zy(8);
				if(target != (int)sb)
					sb.Set(target);
			};
		}
		int n = SyncItemLayout();
		SetSearchResults(n);
		bar.search.Error(!n && !IsNull(~bar.search));

		auto *active = static_cast<Terminal*>(ctx.stack.GetActiveCtrl());
		bool activechanged = (active != ~lastactive);
		if(activechanged)
			lastactive = active;
		bool hadfocus = GetCursor() >= 0;
		int focusidx = -1;
		for(int i = 0; i < cnt; i++) {
			Item& m = items[i];
			Size csz = max(Size(1, 1), m.ctrl->GetSize());
			Rect pbox = GetItemPreviewRect(m.GetView());
			Size target = GetFitSize(csz, max(Size(1, 1), pbox.GetSize()));
			ImageDraw w(csz);
			m.ctrl->Paint(w);
			m.img = Rescale(w, max(1, target.cx), max(1, target.cy));
			if((activechanged || !hadfocus) && !bar.search.HasFocus() && m.ctrl == active && m.IsVisible())
				focusidx = i;
			m.Refresh();
		}
		if(focusidx >= 0)
			items[focusidx].SetFocus();
		for(Item& m : items)
			m.SyncClose();
		Animate();
		Refresh();
	};

	String nulltxt = t_("Search terminal");
	if(dword key = NavigatorKeys::AK_NAVSEARCH().key[0]; key)
		nulltxt << " (" << GetKeyDesc(key) << ")";
	bar.search.NullText(nulltxt);
	SetTimeCallback(100, ScheduledSync, TIMEID_SYNC);
}

void Navigator::Animate()
{
	if(!IsVisible()) {
		KillTimeCallback(TIMEID_BLINK);
		return;
	}

	auto HasAnim = [](const Item& m) -> bool {
		if(!m.ctrl)
			return false;
		ProgramInfo pinfo = GetProgramInfo(*m.ctrl);
		return !m.ctrl->IsRunning()
			|| m.ctrl->IsRoot()
			|| m.ctrl->IsFailure()
			|| m.ctrl->IsAsking()
			|| m.ctrl->InProgress()
			|| pinfo.IsWorking()
			|| pinfo.IsError()
			|| pinfo.IsBlocked()
			|| pinfo.IsUrgent();
	};

	if(FindMatch(items, HasAnim) >= 0) {
		if(!ExistsTimeCallback(TIMEID_BLINK))
			SetTimeCallback(-30, [this] { Refresh(); }, TIMEID_BLINK);
	}
	else {
		KillTimeCallback(TIMEID_BLINK);
	}

	Refresh();
}

void Navigator::Layout()
{
	if(IsVisible())
		Sync();
}

int Navigator::GetCursor()
{
	return FindMatch(items, [](const Item& m) { return m.HasFocus(); });
}

void Navigator::SwapItem(int i, int ii)
{
	if(items[i].ctrl && items[ii].ctrl)
		ctx.stack.Swap(*items[i].ctrl, *items[ii].ctrl);
}

void Navigator::SwapFirst()
{
	if(int i = GetCursor(); i > 0)
		SwapItem(i, 0);
}

void Navigator::SwapLast()
{
	if(int i = GetCursor(); i >= 0 && i < items.GetCount() - 1)
		SwapItem(i, items.GetCount() - 1);
}

void Navigator::SwapPrev()
{
	if(int i = GetCursor(); i > 0)
		SwapItem(i, i - 1);
}

void Navigator::SwapNext()
{
	if(int i = GetCursor(); i >= 0 && i + 1 < items.GetCount())
		SwapItem(i, i + 1);
}

void Navigator::AnimateSwap(int i, int ii)
{
	int cnt = items.GetCount();
	if(!IsShown() || swapanim || i == ii || i < 0 || ii < 0 || i >= cnt || ii >= cnt)
		return;

	swapanim = true;

	Item& a = items[i];
	Item& b = items[ii];

	Rect ra = a.GetRect();
	Rect rb = b.GetRect();

	constexpr int duration = 120;

	for(int start = msecs();;) {
		int elapsed = msecs(start);
		if(elapsed >= duration) {
			a.SetRect(ra);
			b.SetRect(rb);
			break;
		}
		double t = clamp(elapsed / double(duration), 0.0, 1.0);
		double inv = 1.0 - t;
		double ease = 1.0 - inv * inv * inv;
		Point delta = rb.TopLeft() - ra.TopLeft();
		Point off(fround(delta.x * ease), fround(delta.y * ease));
		a.SetRect(ra.Offseted(off));
		b.SetRect(rb.Offseted(-off));
#ifdef PLATFORM_POSIX
		a.Sync();
		b.Sync();
#else
		a.Refresh();
		b.Refresh();
#endif
		Ctrl::ProcessEvents();
		GuiSleep(0);
	}

	a.SetRect(ra);
	b.SetRect(rb);

	Swap(a.ctrl, b.ctrl);
	Swap(a.img, b.img);

	a.Refresh();
	b.Refresh();
	b.SetFocus();
	Refresh();

	swapanim = false;
}

void Navigator::Paint(Draw& w)
{
	Size sz = GetSize();
	Size fsz = GetStdFontSize();
	Color face = SColorFace();
	Color text = SColorText();
	w.DrawRect(sz, face);

	w.Clip(sz);
	auto *t = static_cast<const Terminal*>(ctx.stack.GetActiveCtrl());
	int count = 0, total = items.GetCount();
	int labelgap = Zy(4);
	int labelcy = fsz.cy + Zy(2);

	for(const Item& m : items) {
		if(m.ctrl && m.IsVisible() && !swapanim) {
			Rect mr = m.GetRect();
			Rect r = RectC(mr.left, mr.bottom + labelgap, mr.Width(), labelcy);
			bool active = (m.ctrl == t && total != 1);
			bool focus = m.HasFocus();
			bool hot = m.HasMouseDeep();
			Font f = StdFont().Bold(active);
			Color ink = active ? text : (hot || focus) ? Blend(text, face, 28) : Blend(text, face, 65);
			WString title = STabElideText(m.ctrl->GetTitle(), f, r.Width());
			int tw = GetTextSize(title, f).cx;
			int tx = tw < r.Width() ? r.left + (r.Width() - tw) / 2 : r.left;
			int ty = r.top + (r.Height() - f.GetCy()) / 2;
			w.DrawText(tx, ty, title, f, ink);
			count++;
		}
	}
	if(total && !count && !swapanim) {
		const String s = t_("No matches found.");
		Font f = StdFont().Bold();
		Size tsz = GetTextSize(s, f);
		Rect r = Rect(sz).CenterRect(tsz);
		w.DrawText(r.left, r.top, s, f, SColorDisabled());
	}

	w.End();
}

void Navigator::RightDown(Point pt, dword keyflags)
{
	MenuBar::Execute([this](Bar& menu) { WhenBar(menu); });
}

void Navigator::MouseWheel(Point pt, int zdelta, dword keyflags)
{
	sb.Wheel(zdelta, 16);
}

bool Navigator::Key(dword key, int count)
{
	if(key == K_ESCAPE) {
		WhenClose();
	}
	else
	if(key == K_RETURN) {
		if(bar.search.HasFocus()) {
			int i = FindMatch(items, [](const Item& m) { return m.ctrl && m.IsVisible(); });
			if(i >= 0)
				items[i].Action();
		}
		else
		if(Ctrl *c = GetFocusCtrl(); c)
			c->Action();
	}
	else
	if(Match(AK_SWAPFIRST, key)) {
		SwapFirst();
	}
	else
	if(Match(AK_SWAPLAST, key)) {
		SwapLast();
	}
	else
	if(Match(AK_SWAPPREV, key)) {
		SwapPrev();
	}
	else
	if(Match(AK_SWAPNEXT, key)) {
		SwapNext();
	}
	else
	if(Match(AK_NAVSEARCH, key)) {
		bar.search.SetFocus();
	}
	else
	if(Match(AK_NAVALIAS, key)) {
		if(int i = GetCursor(); i >= 0 && items[i].ctrl) {
			items[i].ctrl->SetAlias();
			Refresh();
		}
	}
	else
	if(key < K_CHAR_LIM && key != K_TAB) {
		bar.search.SetFocus();
		return !bar.search.Key(key, count);
	}

	return MenuBar::Scan([this](Bar& menu) { WhenBar(menu); }, key);
}

}