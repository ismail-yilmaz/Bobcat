// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2026, İsmail Yılmaz

#include "Bobcat.h"

#define LLOG(x)  // RLOG(x)
#define LDUMP(x) // RDUMP(x)
#define LTIMING(x) // RTIMING(x)

namespace Upp {

Linkifier::Linkifier(Terminal& t)
: term(t)
, cursor(-1)
, pos(-1)
, enabled(false)
{
}

void Linkifier::SetConfig(const Profile& p)
{
	if(IsNull(p.name))
		return;
	// Acquire and compile the patterns only once per profile.
	if(auto& m = GetHyperlinkPatterns(); m.Find(p.name) < 0) {
		auto& pats = m.Add(p.name);
		pats.Append(p.linkifier.patterns);
		for(PatternInfo& pi : pats) {
			if(!pi.pattern.IsEmpty()) {
				pi.regex.Create(pi.pattern);
			}
		}
	}
	Clear();
}

Linkifier& Linkifier::Enable(bool b)
{
	if(enabled = b; !enabled)
		Clear();
	term.SyncHighlight();
	return *this;
}

Linkifier& Linkifier::Disable()
{
	return Enable(false);
}

bool Linkifier::IsEnabled() const
{
	return enabled;
}

int Linkifier::GetCursor() const
{
	return cursor;
}

void Linkifier::ClearCursor()
{
	cursor = -1;
}

bool Linkifier::IsCursor() const
{
	return enabled && cursor >= 0 && cursor < GetCount();
}

int Linkifier::GetPos()
{
	return pos;
}

void Linkifier::UpdatePos()
{
	pos = term.GetMousePosAsIndex();
}

void Linkifier::ClearPos()
{
	pos = -1;
	cursor = -1;
}

int Linkifier::GetCount() const
{
	return links.GetCount();
}

const ItemInfo& Linkifier::operator[](int i)
{
	return i >= 0 && i < links.GetCount() ? links[i] : Single<ItemInfo>();
}

const ItemInfo& Linkifier::GetCurrentItemInfo() const
{
	return cursor >= 0 && cursor < links.GetCount() ? links[cursor] : Single<ItemInfo>();
}

void Linkifier::Clear()
{
	pos    = -1;
	cursor = -1;
	links.Clear();
}

bool Linkifier::Sync()
{
	int oldcursor = cursor;
	cursor = -1;
	if(!enabled || links.IsEmpty())
		return cursor != oldcursor;
	int my = term.GetMousePagePos().y;
	pos = term.GetMousePosAsIndex();
	for(int i = 0; i < links.GetCount(); i++) {
		const ItemInfo& q = links[i];
		if(q.pos.y > my)
			break;
		int idx = term.GetPosAsIndex(q.pos, true);
		if(pos >= idx && pos < idx + q.length) {
			cursor = i;
			break;
		}
	}
	return cursor != oldcursor;
}

void Linkifier::Update()
{
	if(term.HasLinkifier())
		Search();
}

void Linkifier::Search()
{
	Clear();
	Scan();
	Sync();
}

void Linkifier::Scan()
{
	if(!term.HasLinkifier() || term.HasFinder() || !term.IsVisible())
		return;

	auto& pm = GetHyperlinkPatterns();
	int i = pm.Find(term.profilename);
	if(i < 0)
		return;
	Vector<PatternInfo>& pats = pm[i];
	if(FindMatch(pats, [](const PatternInfo& pi) { return bool(pi.regex); }) < 0)
		return;

	LTIMING("Linkifier::Scan");

	WString text;

	auto ScanRange = [&](VectorMap<int, VTLine>& m) {
		int offset = m.GetKey(0);
		if(m.GetCount() == 1)
			text = m[0].ToWString();
		else {
			text.Clear();
			for(const auto& q : m)  // Unwrap the line...
				text << q.ToWString();
		}

		if(text.IsEmpty())
			return false;

		String s = ToUtf8(text);
		bool ascii = s.GetLength() == text.GetLength();
		for(PatternInfo& pi : pats) {
			if(!pi.regex)
				continue;
			RegExp& r = *pi.regex;
			while(r.GlobalMatch(s)) {
				int o   = r.GetOffset();
				int len = r.GetLength();
				ItemInfo p;
				p.pos.y  = offset;
				p.pos.x  = ascii ? o : Utf32Len(~s, o);
				p.length = ascii ? len : Utf32Len(~s + o, len);
				p.data   = s.Mid(o, len);
				links.Add(pick(p));
			}
		}
		return false;
	};

	term.GetPage().FetchRange(term.GetPageRange(), ScanRange);
}

void Linkifier::OnHighlight(HighlightInfo& hl)
{
	if(!term.HasLinkifier() || term.HasFinder() || !term.IsVisible() || links.IsEmpty() || !hl.line)
		return;

	LTIMING("Linkifier::OnHighlight");

	term.DoHighlight(links, hl, [this](HighlightInfo& hl) {
		bool active = pos >= hl.posindex && pos < hl.posindex + hl.iteminfo->length;
		dword data = active ? 0 : (dword) -1;
		for(VTCell *cell : hl.highlighted) {
			if(!cell->IsHypertext()) {
				cell->Hyperlink().data = data;
			}
		}
	});
}

Linkifier::Config::Config()
{
}

void Linkifier::Config::Jsonize(JsonIO& jio)
{
	jio("Patterns", patterns);
}

LinkifierSetup::LinkifierSetup()
{
	CtrlLayout(*this);
	AddFrame(toolbar);
	list.AddColumn(t_("Predefined hyperlink patterns")).Edit(edit).SetDisplay(LinkifierSetupListDisplay());
	list.WhenBar = THISFN(ContextMenu);
	list.WhenSel = THISFN(Sync);
	list.WhenDrag = THISFN(Drag);
	list.WhenDropInsert = THISFN(DnDInsert);
	Sync();
}

void LinkifierSetup::Sync()
{
	toolbar.Set(THISFN(ContextMenu));
}

void LinkifierSetup::ContextMenu(Bar& bar)
{
	bool e = list.IsEditable();
	bool c = !list.IsEdit() && e;
	bool d = c && list.IsCursor();
	bool q = list.GetCursor() >= 0 && list.GetCursor() < list.GetCount() - 1;

	bar.Add(c, t_("Add pattern"), Images::Add(), [this]() { list.DoAppend(); }).Key(K_INSERT);
	bar.Add(d, t_("Edit pattern"), Images::Edit(), [this]() { list.DoEdit(); }).Key(K_SPACE);
	bar.Add(d, t_("Remove pattern"), Images::Delete(), [this]() { list.DoRemove(); }).Key(K_DELETE);
	bar.Separator();
	bar.Add(list.GetCursor() > 0, t_("Move up"), Images::Up(), [this]() { list.SwapUp(); }).Key(K_CTRL_UP);
	bar.Add(q, t_("Move down"), Images::Down(), [this]() { list.SwapDown(); }).Key(K_CTRL_DOWN);
	bar.Separator();
	bar.Add(list.GetCount() > 0, t_("Select all"), Images::SelectAll(), [this]() { list.DoSelectAll(); }).Key(K_CTRL_A);
}

void LinkifierSetup::Drag()
{
	if(list.DoDragAndDrop(InternalClip(list, "linkifierpatternlist"), list.GetDragSample()) == DND_MOVE)
		list.RemoveSelection();
}

void LinkifierSetup::DnDInsert(int line, PasteClip& d)
{
	if(AcceptInternal<ArrayCtrl>(d, "linkifierpatternlist")) {
		const ArrayCtrl& src = GetInternal<ArrayCtrl>(d);
		bool self = &src == &list;
		Vector<Vector<Value>> data;
		for(int i = 0; i < src.GetCount(); i++)
			if(src.IsSel(i)) {
				data.Add().Add(src.Get(i, 0));
			}
		list.InsertDrop(line, data, d, self);
		list.SetFocus();
	}
}

void LinkifierSetup::Load(const Profile& p)
{
	list.Clear();
	for(const PatternInfo& s : p.linkifier.patterns)
		list.Add(s.pattern);
	list.SetCursor(0);
}

void LinkifierSetup::Store(Profile& p) const
{
	if(IsNull(p.name))
		return;
	for(int i = 0; i < list.GetCount(); i++)
		p.linkifier.patterns.Add().pattern = list.Get(i, 0);
}

VectorMap<String, Vector<PatternInfo>>& GetHyperlinkPatterns()
{
	return Single<VectorMap<String, Vector<PatternInfo>>>();
}

PatternInfo::PatternInfo(const PatternInfo& p)
: cmd(p.cmd)
, pattern(p.pattern)
{
	if(p.regex && !pattern.IsEmpty())
		regex.Create(pattern);
}

PatternInfo::PatternInfo(const PatternInfo& p, int)
: PatternInfo(p)
{
}

PatternInfo& PatternInfo::operator=(const PatternInfo& p)
{
	if(this != &p) {
		cmd = p.cmd;
		pattern = p.pattern;
		regex.Clear();
		if(p.regex && !pattern.IsEmpty())
			regex.Create(pattern);
	}
	return *this;
}

void PatternInfo::Jsonize(JsonIO& jio)
{
    jio("Command", cmd)
       ("Pattern", pattern);
}

String PatternInfo::ToString() const
{
	return "Command: " << cmd << ", Pattern: " << pattern;
}

}
