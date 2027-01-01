// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2027, İsmail Yılmaz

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
	return Rect(view.left + Zx(11), view.top + Zy(6), view.right - Zx(6), view.bottom - Zy(6));
}

static Size GetItemFramePad()
{
	return Size(Zx(11) + Zx(6) + 2, Zy(6) + Zy(6) + 2);
}

static Rect GetItemLabelRect(const Rect& mr)
{
	int titlecy = GetStdFontCy() + Zy(2);
	int subcy = GetSubUiFont().GetCy();
	int labelgap = Zy(4);
	return RectC(mr.left, mr.bottom + labelgap, mr.Width(), titlecy + Zy(1) + subcy);
}

static Rect GetDropCueRect(const Rect& r, Size sz)
{
	int padx = Zx(16);
	int pady = Zy(6);
	return Rect(max(0, r.left - padx), max(0, r.top - pady),
	            min(sz.cx, r.right + padx), min(sz.cy, r.bottom + pady));
}

static int GetQuickJumpId(dword key)
{
	return findarg(key,
			K_ALT_1,
			K_ALT_2,
			K_ALT_3,
			K_ALT_4,
			K_ALT_5,
			K_ALT_6,
			K_ALT_7,
			K_ALT_8,
			K_ALT_9
	);
}

static String GetItemMeta(Terminal& t, const Stacker& stack)
{
	ProgramInfo pinfo = t.GetProgramInfo();
	String app = TrimBoth(pinfo.app);
	String prof = TrimBoth(t.profilename);
	int wsid = stack.FindWorkspace(t);
	String ws = wsid >= 0 ? TrimBoth(stack.GetWorkspaceName(wsid)) : String();

	Index<String> parts;
	if(!IsNull(app))
		parts.FindAdd(app);
	if(!IsNull(prof))
		parts.FindAdd(prof);
	if(!IsNull(ws))
		parts.FindAdd(ws);
	return Join(parts.GetKeys(), " \xc2\xb7 ");
}

static bool MatchesStatus(Terminal& term, const String& token)
{
	if(findarg(token, ":alert", ":urgent") >= 0)
			return term.HasAlert();
	if(token == ":root")
		return term.IsRoot();
	ProgramInfo pi = term.GetProgramInfo();
	if(findarg(token, ":error", ":fail") >= 0)
		return term.IsFailure() || pi.IsError();
	if(findarg(token, ":input", ":ask", ":blocked") >= 0)
		return term.IsAsking() || pi.IsBlocked();
	if(findarg(token, ":working", ":busy", ":progress") >= 0)
		return term.InProgress() || pi.IsWorking();
	if(findarg(token, ":done", ":ok") >= 0)
		return term.IsSuccess() || pi.IsDone();
	return false;
}


static void DrawLabelText(Draw& w, const Rect& r, const String& text, const Font& f, Color ink)
{
	if(text.IsEmpty() || r.Width() <= 0 || r.Height() <= 0)
		return;
	int tw = GetTextSize(text, f).cx;
	int ty = r.top + (r.Height() - f.GetCy()) / 2;
	if(tw <= r.Width())
		w.DrawText(r.left + (r.Width() - tw) / 2, ty, text, f, ink);
	else {
		w.Clip(r);
		DrawTextEllipsis(w, r.left, ty, r.Width(), text, "...", f, ink);
		w.End();
	}
}

static void PaintItemThumb(Draw& w, const Rect& inner, const Terminal *term, const Image& img)
{
	Rect pbox = inner.Deflated(1);
	if(pbox.Width() <= 2 || pbox.Height() <= 2)
		return;
	Color paper = term ? term->GetColor(TerminalCtrl::COLOR_PAPER) : SColorFace();
	w.DrawRect(pbox, paper);
	if(!IsNull(img))
		w.DrawImage(pbox.CenterRect(GetFitSize(img.GetSize(), pbox.GetSize())), img);
	DrawFrame(w, inner, SColorShadow(), SColorShadow());
}

static void PaintItemAccent(Draw& w, const Rect& q, Color barc)
{
	w.DrawRect(q.left + Zx(3), q.top + Zy(6), Zx(4), max(0, q.Height() - Zy(12)), barc);
}

static void DrawStatusBadge(Draw& w, const Rect& area, const DisplayInfo& info, const Button::Style& z)
{
	int maxw = max(0, area.Width() - Zx(16));
	int maxh = max(0, area.Height() - Zy(16));
	if(maxw < Zx(28) || maxh < Zy(24))
		return;

	Color face = SColorFace();
	Color text = SColorText();
	Color msgink = BlendStatusInk(info.msgcolor, text, face);

	bool isprog = info.msgcolor == SCyan();
	Image mimg = IsNull(info.mimg) ? Null : (isprog ? info.mimg : Colorize(info.mimg, msgink));

	int padx = Zx(8);
	int pady = Zy(5);
	int maximg = clamp(min(maxw, maxh) / 3, Zy(16), Zy(32));
	Size imgsz = IsNull(mimg) ? Size(0, 0) : GetFitSize(mimg.GetSize(), Size(maximg, maximg));

	Font f = GetSubUiFont().Bold();
	int linecy = f.GetCy();
	int maxtx = max(0, maxw - padx * 2);
	int basegap = imgsz.cy > 0 ? Zy(3) : 0;
	int availh = max(0, maxh - pady * 2 - imgsz.cy - basegap);
	int maxlines = (linecy > 0 && maxtx >= linecy) ? availh / linecy : 0;

	WString txt = info.msg.ToWString();
	Size txtsz = maxlines > 0 ? GetMLTextSize(txt, f, maxtx, maxlines) : Size(0, 0);
	if(txtsz.cy <= 0 && imgsz.cy <= 0)
		return;

	int gap = (imgsz.cy > 0 && txtsz.cy > 0) ? basegap : 0;
	int bw = min(maxw, max(Zx(48), max(imgsz.cx, txtsz.cx) + padx * 2));
	int bh = min(maxh, pady * 2 + imgsz.cy + gap + txtsz.cy);
	Rect badge = area.CenterRect(Size(bw, bh));

	ChPaint(w, badge, z.look[CTRL_NORMAL]);

	int cy = badge.top + max(0, (badge.Height() - imgsz.cy - gap - txtsz.cy) / 2);
	if(imgsz.cy > 0) {
		w.DrawImage(RectC(badge.left, cy, badge.Width(), imgsz.cy).CenterRect(imgsz), mimg);
		cy += imgsz.cy + gap;
	}
	if(txtsz.cy > 0)
		DrawMLText(w, badge.left + padx, cy, max(0, badge.Width() - padx * 2),
		           txt, f, msgink, ALIGN_CENTER, maxlines);
}

Navigator::Item::Item()
: quickid(-1)
, dnd(false)
, pressed(false)
{
	CtrlLayout(*this);
	WantFocus();
	WhenAction = [this] {
		if(Navigator *nav = GetNavigator(); nav && ctrl)
			nav->WhenGotoItem(*ctrl);
	};
	close.Image(Images::Delete());
	close << [this] {
		if(Navigator *nav = GetNavigator(); nav && ctrl)
			nav->WhenRemoveItem(*ctrl);
	};
	close.Tip(t_("Close terminal"));
	close.Hide();
}

Navigator *Navigator::Item::GetNavigator() const
{
	return static_cast<Navigator*>(GetParent());
}

void Navigator::Item::SyncClose()
{
	if(Navigator *nav = GetNavigator(); nav && nav->dragid >= 0) {
		close.Hide();
		return;
	}
	bool active = ctrl && ctrl->ctx.stack.GetActiveCtrl() == ~ctrl;
	close.Show(active || HasFocus() || HasMouseDeep());
}

Point Navigator::Item::MapDropPoint(Point pt) const
{
	Size csz = ctrl ? ctrl->GetSize() : Size(0, 0);
	if(csz.cx <= 0 || csz.cy <= 0)
		return Point(0, 0);
	Rect pbox = GetItemInnerRect(GetView()).Deflated(1);
	if(pbox.Width() <= 0 || pbox.Height() <= 0)
		return csz / 2;
	return Point(
		clamp((pt.x - pbox.left) * csz.cx / pbox.Width(), 0, csz.cx - 1),
		clamp((pt.y - pbox.top) * csz.cy / pbox.Height(), 0, csz.cy - 1)
	);
}

void Navigator::Item::GotFocus()
{
	Navigator *nav = GetNavigator();
	if(nav && !nav->syncing)
		nav->ScrollToItem(GetRect());
	SyncClose();
	Refresh();
	if(nav && !nav->syncing)
		nav->Refresh(GetItemLabelRect(GetRect()));
}

void Navigator::Item::LostFocus()
{
	SyncClose();
	Refresh();
	if(Navigator *nav = GetNavigator(); nav && !nav->syncing)
		nav->Refresh(GetItemLabelRect(GetRect()));
}

void Navigator::Item::Paint(Draw& w)
{
	Rect q = GetView();
	Rect inner = GetItemInnerRect(q);
	if(inner.Width() <= 2 || inner.Height() <= 2)
		return;

	const Button::Style& z = Button::StyleNormal();
	Navigator *nav = GetNavigator();
	bool dragging = nav && nav->dragid >= 0 && nav->dragid < nav->items.GetCount();
	bool lifted = dragging && !nav->swapanim && nav->dragctrl && ~nav->dragctrl == ~ctrl;
	bool isdst  = dragging && nav->dragswap && nav->dragdst >= 0
			&& nav->dragdst < nav->items.GetCount()
			&& &nav->items[nav->dragdst] == this;
	bool hot = HasMouseDeep();
	bool focus = HasFocus();
	bool active = ctrl && ctrl->ctx.stack.GetActiveCtrl() == ~ctrl;
	Rect pbox = inner.Deflated(1);

	DisplayInfo info;
	if(ctrl && !dnd && !lifted)
		SetStatusDisplayInfo(*ctrl, info, true);

	w.DrawRect(q, lifted ? Blend(SColorFace(), SColorShadow(), 45) : SColorFace());
	if(!lifted && (active || focus || hot || dnd))
		ChPaint(w, q, z.look[(hot || focus) ? CTRL_HOT : CTRL_NORMAL]);

	PaintItemThumb(w, inner, ~ctrl, img);

	if(!lifted && ctrl) {
		if(dnd) {
			ChPaint(w, pbox, Colorize(z.look[CTRL_HOT], SColorHighlight()));
			const Image& ico = Images::DropClipHD();
			Size dsz = ico.GetSize();
			if(dsz.cx > pbox.Width() || dsz.cy > pbox.Height())
				dsz = GetFitSize(dsz, pbox.GetSize());
			w.DrawImage(pbox.CenterRect(dsz), ico);
		}
		else
		if(info.showmsg && (!info.msg.IsEmpty() || !IsNull(info.mimg)))
			DrawStatusBadge(w, pbox, info, z);
	}

	if(!lifted && quickid >= 0 && quickid < 9 && !dnd) {
		bool hl = nav && nav->quickhot;
		String num = AsString(quickid + 1);
		Font f = GetSubUiFont().Bold();
		Size tsz = GetTextSize(num, f);
		int pad = Zx(4);
		int bw = max(tsz.cx + pad * 2, Zy(16));
		int bh = max(tsz.cy + Zy(2), Zy(16));
		Rect qr = RectC(pbox.left + Zx(4), pbox.top + Zy(4), bw, bh);
		if(pbox.Contains(qr)) {
			Color bg = hl ? SColorHighlight() : SColorFace();
			Color fg = hl ? SColorHighlightText() : SColorText();
			Color bd = hl ? Blend(SColorHighlight(), SColorHighlightText(), 64) : SColorShadow();
			w.DrawRect(qr, bg);
			DrawFrame(w, qr, bd, bd);
			Rect tr = qr.CenterRect(tsz);
			w.DrawText(tr.left, tr.top, num, f, fg);
		}
	}

	if(!lifted && ctrl && nav && !dnd)
		StatusStrip::DrawStrip(w, pbox, *ctrl);

	Color cc = active ? SColorHighlight() : focus ? Blend(SColorShadow(), SColorText(), 128) : SColorShadow();
	Color barc = (info.IsAlert() && info.showmsg) ? info.msgcolor : cc;
	PaintItemAccent(w, q, barc);
	if(isdst)
		DrawFatFrame(w, q, SColorHighlight(), max(2, Zx(2)));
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

void Navigator::Item::LeftDrag(Point pt, dword keyflags)
{
	pressed = false;
	if(Navigator *nav = GetNavigator(); nav)
		nav->StartItemDrag(*this);
}

void Navigator::Item::MiddleDown(Point pt, dword keyflags)
{
	if(Navigator *nav = GetNavigator(); nav && ctrl)
		nav->WhenRemoveItem(*ctrl);
}

void Navigator::Item::RightDown(Point pt, dword keyflags)
{
	if(!ctrl)
		return;
	SetFocus();
	Ptr<Terminal> target = ctrl;
	MenuBar::Execute([target](Bar& menu) {
		if(target)
			target->ContextMenu(menu);
	});
}

void Navigator::Item::MouseEnter(Point pt, dword keyflags)
{
	SyncClose();
	Refresh();
	if(Navigator *nav = GetNavigator(); nav)
		nav->Refresh(GetItemLabelRect(GetRect()));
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
			if(Navigator *nav = self->GetNavigator(); nav)
				nav->Refresh(GetItemLabelRect(self->GetRect()));
		}
	});
}

void Navigator::Item::DragAndDrop(Point pt, PasteClip& d)
{
	if(Navigator *nav = GetNavigator(); nav && nav->IsDragAndDropSource() && nav->dragid >= 0) {
		nav->HandleDragOver(pt + (GetScreenView().TopLeft() - nav->GetScreenView().TopLeft()), d);
		return;
	}
	if(ctrl) {
		Ptr<Item> self = this;
		ctrl->DragAndDrop(MapDropPoint(pt), d);
		if(self) {
			self->dnd = d.IsAccepted();
			self->Refresh();
		}
	}
}

void Navigator::Item::DragRepeat(Point pt)
{
	if(Navigator *nav = GetNavigator(); nav && nav->IsDragAndDropSource() && nav->dragid >= 0)
		nav->DragRepeat(pt + (GetScreenView().TopLeft() - nav->GetScreenView().TopLeft()));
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
, animswap(true)
, alertonly(false)
, sorturgent(false)
, quickhot(false)
, dragswap(false)
, syncing(false)
, dragafter(false)
, gridcols(1)
, animinterval(0)
, previewcursor(0)
, dragid(-1)
, dragover(-1)
, dragdst(-1)
, animsrc(-1)
, animdst(-1)
, swapstart(0)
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

	String nulltxt = t_("Search terminal");
	if(dword key = NavigatorKeys::AK_NAVSEARCH().key[0]; key)
		nulltxt << " (" << GetKeyDesc(key) << ")";
	bar.search.NullText(nulltxt);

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
	sb.WhenScroll = [this] {
		if(syncing)
			return;
		SyncItemLayout();
		Animate();
		Refresh();
	};

	WhenBar   = [this](Bar& menu) { ctx.TermMenu(menu); };
	WhenClose = [this]()          { ctx.ToggleNavigator(); };
	WhenGotoItem = [this](Ctrl& c) {
		Ptr<Navigator> self = this;
		Ptr<Ctrl> target = &c;
		PostCallback([self, target] {
			if(self && self->IsShown() && target && self->ctx.stack.Find(*target) >= 0) {
				self->ctx.ToggleNavigator();
				self->ctx.stack.Goto(*target);
			}
		});
	};
	WhenRemoveItem = [this](Ctrl& c) {
		Ptr<Navigator> self = this;
		Ptr<Ctrl> target = &c;
		PostCallback([self, target] {
			if(self && target && self->ctx.stack.Find(*target) >= 0)
				self->ctx.RemoveTerminal(AsTerminal(*target));
		});
	};

	ctx.window.Add(SizePos());
}

Navigator::~Navigator()
{
	StopTimers();
	CancelSwap();
	ClearDropCue();
	Ctrl::Hide();
	TrimItems(0);
}

void Navigator::StopTimers()
{
	KillTimeCallback(TIMEID_SYNC);
	KillTimeCallback(TIMEID_BLINK);
	KillTimeCallback(TIMEID_PREVIEW);
	KillTimeCallback(TIMEID_SWAP);
	animinterval = 0;
}

void Navigator::SetQuickJumpHot(bool on)
{
	if(on == quickhot)
		return;
	quickhot = on;
	for(Item& m : items)
		if(m.quickid >= 0 && IsItemOnScreen(m))
			m.Refresh();
}

Navigator& Navigator::Show(bool ok)
{
	if(!ok) {
		bool prev = syncing;
		syncing = true;
		StopTimers();
		CancelSwap();
		ClearDropCue();
		ResetDrag();
		Ctrl::Hide();
		TrimItems(0);
		lastactive = nullptr;
		previewcursor = 0;
		quickhot = false;
		bar.search.Clear();
		SetSearchStatusText(status, String());
		bar.search.Error(false);
		sb.Set(0);
		syncing = prev;
		return *this;
	}

	quickhot = GetAlt();
	Ctrl::Show();
	SyncItems();
	SyncItemLayout();
	Sync();
	return *this;
}

Navigator& Navigator::Hide()
{
	return Show(false);
}

void Navigator::TrimItems(int cnt)
{
	int oldcnt = items.GetCount();
	if(oldcnt == cnt)
		return;
	bool prev = syncing;
	syncing = true;
	for(int i = cnt; i < oldcnt; i++) {
		Item& m = items[i];
		m.ctrl = nullptr;
		m.Hide();
	}
	for(int i = cnt; i < oldcnt; i++)
		items[i].Remove();
	if(cnt <= 0)
		items.Clear();
	else
		items.SetCount(cnt);
	syncing = prev;
}

void Navigator::SyncItems()
{
	int cnt = ctx.stack.GetCount();
	if(!cnt) {
		CancelSwap();
		ClearDropCue();
		ResetDrag();
		TrimItems(0);
		lastactive = nullptr;
		return;
	}

	int oldcnt = items.GetCount();
	if(oldcnt != cnt) {
		CancelSwap();
		ClearDropCue();
		ResetDrag();
		TrimItems(cnt);
	}

	for(int i = 0; i < cnt; i++) {
		Item& m = items[i];
		Terminal *t = &AsTerminal(ctx.stack[i]);
		if(~m.ctrl != t) {
			m.ctrl = t;
			m.img = Null;
			m.quickid = -1;
			m.CancelMode();
		}
		if(!m.IsChild())
			Add(m);
	}
}

void Navigator::ScrollToItem(const Rect& r)
{
	int labelpad = GetStdFontCy() + GetSubUiFont().GetCy() + Zy(8);
	int top = max(0, (int)sb + r.top - Zy(8));
	int bot = (int)sb + r.bottom + labelpad + Zy(8);
	sb.ScrollInto(top, max(0, bot - top));
}

void Navigator::Search()
{
	int n = SyncItemLayout();
	SetSearchResults(n);
	CaptureVisible(false);
	Animate();
	Refresh();
}

void Navigator::SetSearchResults(int n)
{
	String txt;
	int total = ctx.stack.GetCount();
	bool filtering = !IsNull(~bar.search) || alertonly;
	if(filtering && n > 0)
		txt << n << "/" << total;
	SetSearchStatusText(status, txt);
	bar.search.Error(!n && filtering);
}

Vector<WString> Navigator::GetSearchTokens() const
{
	WString q = ~bar.search;
	return Split(ToLower(q), CharFilterWhitespace, true);
}

bool Navigator::MatchesQuery(const Item& item, const Vector<WString>& tokens, bool *alert) const
{
	if(!item.ctrl)
		return false;

	bool isalert = item.ctrl->HasAlert();
	if(alert)
		*alert = isalert;
	if(alertonly && !isalert)
		return false;

	if(tokens.IsEmpty())
		return true;

	ProgramInfo pinfo = item.ctrl->GetProgramInfo();
	DisplayInfo info;
	SetStatusDisplayInfo(*item.ctrl, info, false);

	int wsid = ctx.stack.FindWorkspace(*item.ctrl);
	String ws = wsid >= 0 ? ctx.stack.GetWorkspaceName(wsid) : String();

	WString hay;
	hay << WString(~*item.ctrl) << '\n'
		<< item.ctrl->GetTitle().ToWString() << '\n'
		<< item.ctrl->profilename.ToWString() << '\n'
		<< ws.ToWString() << '\n'
		<< pinfo.app.ToWString() << '\n'
		<< info.msg.ToWString();
	hay = ToLower(hay);

	return FindMatch(tokens, [&](const WString& tok) {
		return tok[0] == ':' ? !MatchesStatus(*item.ctrl, tok.ToString()) : hay.Find(tok) < 0;
	}) < 0;
}

Vector<int> Navigator::GetVisibleIds() const
{
	Vector<WString> tokens = GetSearchTokens();
	Vector<int> vis, rest;
	for(int i = 0; i < items.GetCount(); i++) {
		bool alert = false;
		if(!MatchesQuery(items[i], tokens, sorturgent ? &alert : nullptr))
			continue;
		if(sorturgent && alert)
			vis.Add(i);
		else
			rest.Add(i);
	}
	if(vis.IsEmpty())
		return rest;
	vis.Append(pick(rest));
	return vis;
}

Navigator::NavGrid Navigator::ComputeGridMetrics(const Vector<int>& vis, Size viewsize) const
{
	constexpr int maxcol = 4;
	int cnt = vis.GetCount();
	int fcy = GetStdFontCy();
	int titlecy = fcy + Zy(2);
	int subcy = GetSubUiFont().GetCy();
	bool hasmeta = FindMatch(vis, [&](int id) {
		return items[id].ctrl && !GetItemMeta(*items[id].ctrl, ctx.stack).IsEmpty();
	}) >= 0;

	NavGrid g;
	g.labelgap = Zy(4);
	g.labelcy = hasmeta ? titlecy + subcy + Zy(1) : titlecy;
	g.margins = Point(Zx(16), max(fcy * 2, g.labelgap + g.labelcy + Zy(10)));

	Size refsize = ctx.stack.GetSize();
	if(refsize.cx <= 0 || refsize.cy <= 0)
		refsize = viewsize;

	Size padbox = GetItemFramePad();
	Size psize = GetRatioSize(refsize, max(Zx(120), Zx(200) - padbox.cx), 0);
	psize.cy = clamp(psize.cy, Zy(76), psize.cx);
	g.cell = psize + padbox;

	int hpad = Zx(16);
	int vpad = Zy(16);
	int maxc = max(1, min(maxcol, cnt));
	int cols = clamp((viewsize.cx - hpad * 2 + g.margins.x) / (g.cell.cx + g.margins.x), 1, maxc);
	int rows = (cnt + cols - 1) / cols;
	g.grid = Size(cols, rows);

	Size totalsize = g.grid * g.cell + (g.grid - 1) * g.margins;
	int gridh = totalsize.cy + g.labelgap + g.labelcy;

	g.offset.x = max(Zx(8), (viewsize.cx - totalsize.cx) / 2);
	g.offset.y = max(vpad, (viewsize.cy - gridh) / 2);
	g.totalh = gridh + vpad * 2;
	return g;
}

int Navigator::SyncItemLayout()
{
	if(swapanim)
		CancelSwap();

	bool prev = syncing;
	syncing = true;

	Vector<int> vis = GetVisibleIds();
	int cnt = vis.GetCount();
	Size viewsize = GetSize();
	if(!cnt) {
		for(Item& m : items) {
			m.quickid = -1;
			if(m.IsShown()) {
				Refresh(GetItemLabelRect(m.GetRect()));
				m.Hide();
			}
		}
		gridcols = 1;
		sb.SetTotal(0);
		sb.SetPage(max(0, viewsize.cy));
		syncing = prev;
		return 0;
	}
	if(viewsize.cx <= 0 || viewsize.cy <= 0) {
		syncing = prev;
		return cnt;
	}

	Vector<byte> keep;
	keep.SetCount(items.GetCount(), 0);
	for(int id : vis)
		keep[id] = 1;
	for(int i = 0; i < items.GetCount(); i++) {
		if(!keep[i]) {
			Item& m = items[i];
			m.quickid = -1;
			if(m.IsShown()) {
				Refresh(GetItemLabelRect(m.GetRect()));
				m.Hide();
			}
		}
	}

	NavGrid g = ComputeGridMetrics(vis, viewsize);
	gridcols = g.grid.cx;
	sb.SetTotal(g.totalh);
	sb.SetPage(viewsize.cy);

	int sc = sb;
	int row = 0, col = 0;
	for(int k = 0; k < cnt; k++) {
		Item& m = items[vis[k]];
		Point p = g.offset + Point(col, row) * (g.cell + g.margins);
		Rect r = Rect(p, m.AddFrameSize(g.cell)).OffsetedVert(-sc);
		int qid = cnt > 1 && k < 9 ? k : -1;
		Rect oldr = m.GetRect();
		bool wasshown = m.IsShown();
		if(oldr != r) {
			if(wasshown)
				Refresh(GetItemLabelRect(oldr));
			m.SetRect(r);
		}
		if(m.quickid != qid) {
			m.quickid = qid;
			m.Refresh();
		}
		if(!wasshown)
			m.Show();
		if(oldr != r || !wasshown)
			Refresh(GetItemLabelRect(r));
		if(++col >= g.grid.cx) {
			col = 0;
			row++;
		}
	}

	syncing = prev;
	return cnt;
}

bool Navigator::IsItemOnScreen(const Item& m) const
{
	return m.ctrl && m.IsVisible() && m.GetRect().Intersects(Rect(GetSize()));
}

bool Navigator::CaptureItem(Item& m, bool force)
{
	if(!m.ctrl || !m.IsVisible())
		return false;

	Rect pbox = GetItemInnerRect(m.GetView()).Deflated(1);
	if(pbox.Width() <= 2 || pbox.Height() <= 2)
		return false;

	Size csz = max(Size(1, 1), m.ctrl->GetSize());
	Size target = GetFitSize(csz, pbox.GetSize());
	if(target.cx <= 0 || target.cy <= 0)
		return false;

	if(!force && !IsNull(m.img) && m.img.GetSize() == target)
		return false;

	ImageDraw w(csz);
	w.DrawRect(csz, m.ctrl->GetColor(TerminalCtrl::COLOR_PAPER));
	m.ctrl->Paint(w);

	Image shot = w;
	m.img = (shot.GetSize() == target) ? pick(shot) : Rescale(shot, target.cx, target.cy);
	return true;
}

void Navigator::CaptureVisible(bool force)
{
	for(Item& m : items)
		if(IsItemOnScreen(m) && CaptureItem(m, force))
			m.Refresh();
}

void Navigator::RunScheduledSync()
{
	if(!IsVisible())
		return;

	SyncItems();
	if(items.IsEmpty()) {
		SetSearchResults(0);
		KillTimeCallback(TIMEID_BLINK);
		KillTimeCallback(TIMEID_PREVIEW);
		animinterval = 0;
		Refresh();
		return;
	}

	int n = SyncItemLayout();
	SetSearchResults(n);

	auto *active = static_cast<Terminal*>(ctx.stack.GetActiveCtrl());
	bool activechanged = (active != ~lastactive);
	if(activechanged)
		lastactive = active;
	bool hadfocus = GetCursor() >= 0;

	CaptureVisible(true);

	if((activechanged || !hadfocus) && !bar.search.HasFocus()) {
		int id = FindMatch(items, [&](const Item& m) {
			return ~m.ctrl == active && m.IsVisible();
		});
		if(id >= 0)
			items[id].SetFocus();
	}

	for(Item& m : items)
		m.SyncClose();
	Animate();
	SyncPreviewTimer();
	Refresh();
}

void Navigator::Sync()
{
	if(!IsShown())
		return;
	SetTimeCallback(30, [this] { RunScheduledSync(); }, TIMEID_SYNC);
}

void Navigator::SyncPreviewTimer()
{
	if(IsVisible() && !items.IsEmpty()) {
		if(!ExistsTimeCallback(TIMEID_PREVIEW))
			SetTimeCallback(-450, [this] { OnPreviewTick(); }, TIMEID_PREVIEW);
	}
	else
		KillTimeCallback(TIMEID_PREVIEW);
}

void Navigator::OnPreviewTick()
{
	if(!IsVisible()) {
		KillTimeCallback(TIMEID_PREVIEW);
		return;
	}

	int cnt = items.GetCount();
	if(!cnt || swapanim || dragid >= 0)
		return;

	for(int step = 0; step < cnt; step++) {
		int id = (previewcursor + step) % cnt;
		Item& m = items[id];
		if(!IsItemOnScreen(m))
			continue;
		previewcursor = (id + 1) % cnt;
		if(CaptureItem(m, true))
			m.Refresh();
		return;
	}
}

void Navigator::Animate(bool refresh)
{
	if(!IsVisible()) {
		KillTimeCallback(TIMEID_BLINK);
		animinterval = 0;
		return;
	}

	int interval = 0;
	for(Item& m : items) {
		if(!IsItemOnScreen(m))
			continue;
		int iv = m.ctrl->GetStatusAnimationInterval();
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

	if(refresh)
		Refresh();
}

void Navigator::OnBlink()
{
	if(!IsVisible()) {
		KillTimeCallback(TIMEID_BLINK);
		animinterval = 0;
		return;
	}
	if(dragid >= 0)
		return;

	int interval = 0;
	for(Item& m : items) {
		if(!IsItemOnScreen(m))
			continue;
		int iv = m.ctrl->GetStatusAnimationInterval();
		if(!iv)
			continue;
		interval = interval ? min(interval, iv) : iv;
		m.Refresh();
	}

	if(interval != animinterval)
		Animate(false);
}

void Navigator::Layout()
{
	if(!IsVisible())
		return;
	if(swapanim)
		CancelSwap();
	if(dragid >= 0) {
		SyncItemLayout();
		return;
	}
	SyncItemLayout();
	SetTimeCallback(100, [this] { RunScheduledSync(); }, TIMEID_SYNC);
}

void Navigator::State(int reason)
{
	ParentCtrl::State(reason);
	if(reason == SHOW) {
		if(IsVisible()) {
			Animate();
			SyncPreviewTimer();
		}
		else {
			StopTimers();
			CancelSwap();
			ClearDropCue();
			if(!IsDragAndDropSource()) {
				dragid = -1;
				dragctrl = nullptr;
			}
			quickhot = false;
		}
	}
	else
	if(reason == DEACTIVATE)
		SetQuickJumpHot(false);
}

int Navigator::GetCursor()
{
	return FindMatch(items, [](const Item& m) { return m.HasFocus(); });
}

int Navigator::FindItemId(const Item& item) const
{
	return FindMatch(items, [&](const Item& m) { return &m == &item; });
}

bool Navigator::ComputeDrop(Point pt, bool swap, int& over, bool& after, int& dst) const
{
	over = -1;
	after = false;
	dst = -1;

	Vector<int> vis = GetVisibleIds();
	int cnt = vis.GetCount();
	if(cnt < 2 || dragid < 0)
		return false;

	int srcpos = FindIndex(vis, dragid);
	if(srcpos < 0)
		return false;

	int hoverpos = FindMatch(vis, [&](int id) {
		return items[id].GetRect().Contains(pt);
	});
	if(hoverpos >= 0)
		after = pt.x >= items[vis[hoverpos]].GetRect().CenterPoint().x;

	if(hoverpos < 0 && !swap) {
		int best = -1;
		for(int k = 0; k < cnt; k++) {
			Rect r = items[vis[k]].GetRect();
			if(pt.y < r.top - Zy(6) || pt.y > r.bottom + Zy(6))
				continue;
			int d = max(0, max(r.left - pt.x, pt.x - r.right));
			if(best < 0 || d < best) {
				best = d;
				hoverpos = k;
				after = pt.x >= r.CenterPoint().x;
			}
		}
	}

	if(hoverpos < 0)
		return false;

	over = vis[hoverpos];
	if(swap) {
		if(over == dragid)
			return false;
		dst = over;
		return true;
	}

	int inspos = hoverpos + (after ? 1 : 0);
	int dstpos = srcpos < inspos ? inspos - 1 : inspos;
	if(dstpos == srcpos || dstpos < 0 || dstpos >= cnt)
		return false;

	dst = vis[dstpos];
	return true;
}

int Navigator::GetSwapCursor(Vector<int>& vis)
{
	if(sorturgent || swapanim)
		return -1;
	vis = GetVisibleIds();
	return vis.GetCount() < 2 ? -1 : FindIndex(vis, GetCursor());
}

void Navigator::SwapItem(int i, int ii)
{
	StartReorder(i, ii, true);
}

void Navigator::SwapFirst()
{
	Vector<int> vis;
	int pos = GetSwapCursor(vis);
	if(pos > 0)
		StartReorder(vis[pos], vis[0], true);
}

void Navigator::SwapLast()
{
	Vector<int> vis;
	int pos = GetSwapCursor(vis);
	if(pos >= 0 && pos < vis.GetCount() - 1)
		StartReorder(vis[pos], vis.Top(), true);
}

void Navigator::SwapPrev()
{
	Vector<int> vis;
	int pos = GetSwapCursor(vis);
	if(pos > 0)
		StartReorder(vis[pos], vis[pos - 1], true);
}

void Navigator::SwapNext()
{
	Vector<int> vis;
	int pos = GetSwapCursor(vis);
	if(pos >= 0 && pos < vis.GetCount() - 1)
		StartReorder(vis[pos], vis[pos + 1], true);
}

void Navigator::AnimateSwap(int i, int ii)
{
	StartReorder(i, ii, true);
}

Image Navigator::MakeDragSample(int id)
{
	if(id < 0 || id >= items.GetCount() || !items[id].ctrl)
		return Null;

	Item& src = items[id];
	Size csz = src.GetRect().GetSize();
	if(csz.cx <= 0 || csz.cy <= 0)
		return Null;

	String title = src.ctrl->GetTitle();
	Font f = StdFont().Bold();
	int labelgap = Zy(4);
	int labelcy = f.GetCy() + Zy(2);
	Size gsz(csz.cx, title.IsEmpty() ? csz.cy : csz.cy + labelgap + labelcy);

	Rect card(csz);
	Rect inner = GetItemInnerRect(card);
	Rect pbox = inner.Deflated(1);

	ImageDraw iw(gsz);
	iw.Alpha().DrawRect(gsz, Black());
	iw.DrawRect(card, SColorFace());

	ChPaint(iw, card, Button::StyleNormal().look[CTRL_HOT]);
	PaintItemThumb(iw, inner, ~src.ctrl, src.img);
	if(pbox.Width() > 2 && pbox.Height() > 2)
		StatusStrip::DrawStrip(iw, pbox, *src.ctrl);
	PaintItemAccent(iw, card, SColorHighlight());
	iw.Alpha().DrawRect(card, GrayColor(215));

	if(!title.IsEmpty()) {
		Rect tr = RectC(0, card.bottom + labelgap, gsz.cx, labelcy);
		int pad = Zx(4);
		int maxtx = max(0, tr.Width() - pad * 2);
		int tw = min(GetTextSize(title, f).cx, maxtx);
		Rect pill = tr.CenterRect(min(tr.Width(), tw + pad * 2), labelcy);
		iw.Alpha().DrawRect(pill, GrayColor(215));
		iw.DrawRect(pill, SColorFace());
		DrawLabelText(iw, RectC(pill.left + pad, pill.top, max(0, pill.Width() - pad * 2), pill.Height()),
		              title, f, SColorText());
	}

	return iw;
}

void Navigator::RefreshDropCue(int prevover, int prevdst)
{
	int cnt = items.GetCount();
	Size sz = GetSize();
	for(int id : { prevover, dragover, prevdst, dragdst }) {
		if(id >= 0 && id < cnt) {
			items[id].Refresh();
			Refresh(GetDropCueRect(items[id].GetRect(), sz));
		}
	}
}

void Navigator::ClearDropCue()
{
	if(dragover < 0 && dragdst < 0 && !dragswap && !dragafter)
		return;
	int prevover = dragover;
	int prevdst = dragdst;
	dragover = -1;
	dragdst = -1;
	dragswap = false;
	dragafter = false;
	RefreshDropCue(prevover, prevdst);
}

void Navigator::ResetDrag()
{
	dragid = -1;
	dragctrl = nullptr;
	dragover = -1;
	dragdst = -1;
	dragswap = false;
	dragafter = false;
}

void Navigator::StartItemDrag(Item& item)
{
	if(sorturgent || swapanim || items.GetCount() < 2 || dragid >= 0 || dragctrl)
		return;
	int id = FindItemId(item);
	if(id < 0 || !item.ctrl)
		return;

	ResetDrag();
	dragid = id;
	dragctrl = item.ctrl;
	for(Item& m : items)
		m.SyncClose();
	item.Refresh();

	Ptr<Navigator> self = this;
	DoDragAndDrop(InternalClip(*this, "bobcat-nav-item"), MakeDragSample(id), DND_MOVE | DND_COPY);
	if(!self)
		return;

	int oldsrc = dragid;
	int oldover = dragover;
	int olddst = dragdst;
	ResetDrag();
	for(Item& m : items)
		m.SyncClose();
	if(oldsrc >= 0 && oldsrc < items.GetCount())
		items[oldsrc].CancelMode();
	RefreshDropCue(oldover, olddst);
}

void Navigator::HandleDragOver(Point pt, PasteClip& d)
{
	int src = dragctrl ? FindMatch(items, [&](const Item& m) { return ~m.ctrl == ~dragctrl; }) : -1;
	if(src < 0) {
		ClearDropCue();
		return;
	}

	dragid = src;
	bool swap = GetCtrl();
	int over = -1;
	bool after = false;
	int dst = -1;
	if(ComputeDrop(pt, swap, over, after, dst)) {
		if(AcceptInternal<Navigator>(d, "bobcat-nav-item")) {
			Ptr<Navigator> self = this;
			Ptr<Terminal> moved = dragctrl;
			Ptr<Terminal> target = items[dst].ctrl;
			PostCallback([self, moved, target, swap] {
				if(!self || !self->IsShown() || self->swapanim || !moved || !target)
					return;
				int s = FindMatch(self->items, [&](const Item& m) { return ~m.ctrl == ~moved; });
				int t = FindMatch(self->items, [&](const Item& m) { return ~m.ctrl == ~target; });
				if(s >= 0 && t >= 0 && s != t)
					self->StartReorder(s, t, swap);
			});
			return;
		}
		if(dragover != over || dragafter != after || dragdst != dst || dragswap != swap) {
			int prevover = dragover;
			int prevdst = dragdst;
			dragover = over;
			dragafter = after;
			dragdst = dst;
			dragswap = swap;
			RefreshDropCue(prevover, prevdst);
		}
		return;
	}
	ClearDropCue();
}

void Navigator::StartReorder(int src, int dst, bool swap)
{
	int cnt = items.GetCount();
	if(!IsShown() || sorturgent || swapanim || src == dst
	|| src < 0 || dst < 0 || src >= cnt || dst >= cnt)
		return;
	if(!items[src].ctrl || !items[dst].ctrl)
		return;

	KillTimeCallback(TIMEID_SYNC);
	KillTimeCallback(TIMEID_SWAP);
	ClearDropCue();

	auto AddSlide = [&](int from, int to) {
		SlideItem& s = animslides.Add();
		s.item = &items[from];
		s.from = items[from].GetRect();
		s.to   = items[to].GetRect();
	};

	animslides.Clear();
	if(swap) {
		AddSlide(src, dst);
		AddSlide(dst, src);
	}
	else {
		Vector<int> vis = GetVisibleIds();
		int srcpos = FindIndex(vis, src);
		int dstpos = FindIndex(vis, dst);
		if(srcpos < 0 || dstpos < 0 || srcpos == dstpos)
			return;
		AddSlide(vis[srcpos], vis[dstpos]);
		int step = srcpos < dstpos ? 1 : -1;
		for(int k = srcpos; k != dstpos; k += step)
			AddSlide(vis[k + step], vis[k]);
	}

	swapanim = true;
	animswap = swap;
	animsrc = src;
	animdst = dst;
	swapstart = msecs();
	SetTimeCallback(16, [this] { StepSwap(); }, TIMEID_SWAP);
	for(const SlideItem& s : animslides)
		if(s.item)
			Refresh(GetItemLabelRect(s.from));
}

void Navigator::StepSwap()
{
	if(!swapanim || animslides.IsEmpty()
	|| FindMatch(animslides, [](const SlideItem& s) { return !s.item; }) >= 0) {
		CancelSwap();
		return;
	}

	constexpr int duration = 120;
	int elapsed = msecs(swapstart);
	if(elapsed >= duration) {
		FinishSwap();
		return;
	}

	double t = clamp(elapsed / double(duration), 0.0, 1.0);
	double inv = 1.0 - t;
	double ease = 1.0 - inv * inv * inv;
	for(SlideItem& s : animslides) {
		Point d = s.to.TopLeft() - s.from.TopLeft();
		s.item->SetRect(s.from.Offseted(fround(d.x * ease), fround(d.y * ease)));
	}
	if(swapanim && !ExistsTimeCallback(TIMEID_SWAP))
		SetTimeCallback(16, [this] { StepSwap(); }, TIMEID_SWAP);
}

void Navigator::FinishSwap()
{
	KillTimeCallback(TIMEID_SWAP);
	KillTimeCallback(TIMEID_SYNC);

	int src = animsrc;
	int dst = animdst;
	Array<SlideItem> slides = pick(animslides);

	ResetDrag();

	for(SlideItem& s : slides)
		if(s.item)
			s.item->SetRect(s.from);

	int cnt = items.GetCount();
	Ptr<Terminal> moved;
	if(cnt == ctx.stack.GetCount() && src >= 0 && dst >= 0 && src != dst && src < cnt && dst < cnt) {
		moved = items[src].ctrl;
		auto DoSwap = [&](int ia, int ib) {
			Item& a = items[ia];
			Item& b = items[ib];
			if(a.ctrl != b.ctrl) {
				Swap(a.ctrl, b.ctrl);
				Swap(a.img, b.img);
				if(a.ctrl && b.ctrl
				&& ctx.stack.Find(*a.ctrl) >= 0 && ctx.stack.Find(*b.ctrl) >= 0)
					ctx.stack.Swap(*a.ctrl, *b.ctrl);
			}
		};
		Vector<int> ids;
		ids.Reserve(slides.GetCount());
		bool ok = true;
		for(const SlideItem& s : slides) {
			int id = s.item ? FindItemId(*s.item) : -1;
			if(id < 0) {
				ok = false;
				break;
			}
			ids.Add(id);
		}
		if(ok) {
			for(int k = 0; k + 1 < ids.GetCount(); k++)
				DoSwap(ids[k], ids[k + 1]);
		}
	}
	KillTimeCallback(TIMEID_SYNC);

	swapanim = false;
	animsrc = -1;
	animdst = -1;

	SyncItemLayout();
	if(items.GetCount() != ctx.stack.GetCount())
		Sync();
	for(Item& m : items) {
		if(FindMatch(slides, [&](const SlideItem& s) { return ~s.item == &m; }) >= 0)
			m.CancelMode();
		else
			m.SyncClose();
	}
	for(const SlideItem& s : slides)
		if(s.item)
			Refresh(GetItemLabelRect(s.from));

	if(!bar.search.HasFocus()) {
		int fid = moved ? FindMatch(items, [&](const Item& m) {
			return ~m.ctrl == ~moved && m.IsVisible();
		}) : -1;
		if(fid >= 0)
			items[fid].SetFocus();
		else {
			Vector<int> vis = GetVisibleIds();
			if(!vis.IsEmpty())
				items[vis[0]].SetFocus();
		}
	}
}

void Navigator::CancelSwap()
{
	KillTimeCallback(TIMEID_SWAP);
	Array<SlideItem> slides = pick(animslides);
	swapanim = false;
	animsrc = -1;
	animdst = -1;
	for(SlideItem& s : slides) {
		if(s.item) {
			s.item->SetRect(s.from);
			Refresh(GetItemLabelRect(s.from));
		}
	}
}

void Navigator::DrawItemLabel(Draw& w, const Item& m, const Terminal *active, int total) const
{
	Color face = SColorFace();
	Color text = SColorText();
	int titlecy = GetStdFontCy() + Zy(2);
	int labelgap = Zy(4);
	Rect mr = m.GetRect();
	Rect tr = RectC(mr.left, mr.bottom + labelgap, mr.Width(), titlecy);

	bool isactive = (m.ctrl == active && total != 1);
	bool focus = m.HasFocus();
	bool hot = m.HasMouseDeep();
	Font f = StdFont().Bold(isactive);
	Color ink = isactive ? text : (hot || focus) ? Blend(text, face, 28) : Blend(text, face, 65);

	if(w.IsPainting(tr))
		DrawLabelText(w, tr, m.ctrl->GetTitle(), f, ink);

	String meta = GetItemMeta(*m.ctrl, ctx.stack);
	if(meta.IsEmpty())
		return;

	Font sfont = GetSubUiFont();
	Rect sr = RectC(mr.left, tr.bottom + Zy(1), mr.Width(), sfont.GetCy());
	if(w.IsPainting(sr))
		DrawLabelText(w, sr, meta, sfont, Blend(text, face, 115));
}

void Navigator::DrawEmptyState(Draw& w, const Size& sz) const
{
	const String s = (alertonly && IsNull(~bar.search))
		? t_("No alerts active.")
		: t_("No matches found.");
	DrawLabelText(w, Rect(sz), s, StdFont().Bold(), SColorDisabled());
}

void Navigator::Paint(Draw& w)
{
	Size sz = GetSize();
	w.DrawRect(sz, SColorFace());
	w.Clip(sz);

	auto IsSliding = [&](const Item& m) {
		return swapanim && FindMatch(animslides, [&](const SlideItem& s) {
			return ~s.item == &m;
		}) >= 0;
	};

	auto *active = static_cast<const Terminal*>(ctx.stack.GetActiveCtrl());
	int total = items.GetCount();
	int count = 0;

	for(const Item& m : items) {
		if(m.ctrl && m.IsVisible()) {
			if(!IsSliding(m))
				DrawItemLabel(w, m, active, total);
			count++;
		}
	}

	if(!count && (total || alertonly || !IsNull(~bar.search)))
		DrawEmptyState(w, sz);

	if(!swapanim && dragid >= 0 && !dragswap && dragdst >= 0 && dragover >= 0 && dragover < total) {
		Rect r = items[dragover].GetRect();
		int rawx = dragafter ? (r.right + Zx(8) - 1) : (r.left - Zx(8) - 1);
		int minx = max(2, Zx(2));
		int x = clamp(rawx, minx, max(minx, sz.cx - max(4, Zx(4))));
		int y = max(0, r.top - Zy(2));
		int h = max(0, min(sz.cy, r.bottom + Zy(2)) - y);
		if(h >= 4)
			DrawVertDrop(w, x, y, h);
	}

	w.End();
}

void Navigator::RightDown(Point pt, dword keyflags)
{
	Ptr<Navigator> self = this;
	MenuBar::Execute([self](Bar& menu) {
		if(!self)
			return;
		self->WhenBar(menu);
		menu.Separator();
		menu.Add(t_("Show alerts only"), [self] {
			if(self) {
				self->alertonly = !self->alertonly;
				self->Search();
			}
		}).Check(self->alertonly);
		menu.Add(t_("Sort alerts first"), [self] {
			if(self) {
				self->sorturgent = !self->sorturgent;
				self->Search();
			}
		}).Check(self->sorturgent);
	});
}

void Navigator::MouseWheel(Point pt, int zdelta, dword keyflags)
{
	sb.Wheel(zdelta, 16);
}

void Navigator::DragAndDrop(Point pt, PasteClip& d)
{
	if(IsDragAndDropSource() && dragid >= 0)
		HandleDragOver(pt, d);
}

void Navigator::DragRepeat(Point pt)
{
	if(!IsDragAndDropSource() || dragid < 0)
		return;

	int zone = Zy(20);
	int step = Zy(16);
	int dy = 0;
	if(pt.y < zone)
		dy = -step;
	else
	if(pt.y > GetSize().cy - zone)
		dy = step;

	bool changed = false;
	if(dy) {
		int oldsb = sb;
		sb.Set(oldsb + dy);
		if((int)sb != oldsb)
			changed = true;
	}

	bool swap = GetCtrl();
	if(swap != dragswap) {
		dragswap = swap;
		changed = true;
	}

	if(changed) {
		int prevover = dragover;
		int prevdst = dragdst;
		ComputeDrop(pt, dragswap, dragover, dragafter, dragdst);
		RefreshDropCue(prevover, prevdst);
	}
}

void Navigator::DragLeave()
{
	ClearDropCue();
}

void Navigator::CancelMode()
{
	ClearDropCue();
}

bool Navigator::MoveFocus(int key)
{
	Vector<int> vis = GetVisibleIds();
	int cnt = vis.GetCount();
	if(!cnt)
		return false;

	if(key == K_HOME) {
		items[vis[0]].SetFocus();
		return true;
	}
	if(key == K_END) {
		items[vis.Top()].SetFocus();
		return true;
	}

	int pos = FindIndex(vis, GetCursor());
	if(pos < 0) {
		items[vis[0]].SetFocus();
		return true;
	}

	int cols = max(1, gridcols);
	int next = pos;
	switch(key) {
	case K_LEFT:
		next = max(0, pos - 1);
		break;
	case K_RIGHT:
		next = min(cnt - 1, pos + 1);
		break;
	case K_UP:
		next = pos - cols >= 0 ? pos - cols : pos;
		break;
	case K_DOWN:
		if(pos + cols < cnt)
			next = pos + cols;
		else
		if(pos / cols < (cnt - 1) / cols)
			next = cnt - 1;
		break;
	default:
		return false;
	}

	items[vis[next]].SetFocus();
	return true;
}

bool Navigator::JumpToVisible(int pos)
{
	Vector<int> vis = GetVisibleIds();
	if(pos < 0 || pos >= vis.GetCount())
		return false;
	Item& m = items[vis[pos]];
	if(!m.ctrl)
		return false;
	WhenGotoItem(*m.ctrl);
	return true;
}

bool Navigator::Key(dword key, int count)
{
	dword base = key & ~(K_KEYUP | K_CTRL | K_ALT | K_SHIFT);
	if(base == K_ALT_KEY) {
		SetQuickJumpHot((key & K_KEYUP) == 0);
		return false;
	}

	if(key == K_ESCAPE) {
		if(!IsNull(~bar.search)) {
			bar.search.Clear();
			Search();
		}
		else
			WhenClose();
		return true;
	}
	if(key == K_RETURN) {
		if(bar.search.HasFocus())
			JumpToVisible(0);
		else
		if(Ctrl *c = GetFocusCtrl(); c)
			c->Action();
		return true;
	}
	if(int j = GetQuickJumpId(key); j >= 0) {
		JumpToVisible(j);
		return true;
	}
	bool navkey = findarg(key, K_LEFT, K_RIGHT, K_UP, K_DOWN, K_HOME, K_END) >= 0;
	if(navkey && (!bar.search.HasFocus() || key == K_DOWN))
		return MoveFocus(key) || (key == K_DOWN && bar.search.HasFocus());

	if(Match(AK_SWAPFIRST, key)) {
		SwapFirst();
		return true;
	}
	if(Match(AK_SWAPLAST, key)) {
		SwapLast();
		return true;
	}
	if(Match(AK_SWAPPREV, key)) {
		SwapPrev();
		return true;
	}
	if(Match(AK_SWAPNEXT, key)) {
		SwapNext();
		return true;
	}
	if(Match(AK_NAVSEARCH, key)) {
		bar.search.SetFocus();
		return true;
	}
	if(Match(AK_NAVALIAS, key)) {
		if(int i = GetCursor(); i >= 0 && items[i].ctrl) {
			Ptr<Navigator> self = this;
			items[i].ctrl->SetAlias();
			if(self)
				self->Refresh();
		}
		return true;
	}
	if(key >= K_SPACE && key < K_CHAR_LIM) {
		bar.search.SetFocus();
		return bar.search.Key(key, count);
	}

	return MenuBar::Scan([this](Bar& menu) { WhenBar(menu); }, key);
}

}