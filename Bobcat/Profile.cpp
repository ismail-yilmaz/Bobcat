// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2026, İsmail Yılmaz

#include "Bobcat.h"

#define LLOG(x)  // RLOG(x)
#define LDUMP(x) // RDUMP(x)

namespace Upp {

#define IMAGEFILE <Bobcat/Bobcat.iml>
#define IMAGECLASS Images
#include <Draw/iml_source.h>

Profile::Profile()
: name(String::GetVoid())
, user(GetUserName())
, command(GetDefaultShell())
, address(GetHomeDirectory())
, noenv(false)
, shellintegration(false)
, asyncio(true)
, warnonrootaccess(false)
, font(Monospace())
, bell(false)
, flashscreen(true)
, blinktext(true)
, blinkinterval(500)
, inheritpalette(false)
, lightcolors(false)
, adjustcolors(false)
, intensify(false)
, dynamiccolors(true)
, cursorstyle("block")
, lockcursor(false)
, blinkcursor(true)
, inlineimages(true)
, hyperlinks(true)
, annotations(true)
, progress(true)
, windowactions(false)
, windowreports(true)
, clipboardread(true)
, clipboardwrite(false)
, findselectedtext(true)
, titleformat("%{profile}%[ :: %{title}%]")
, functionkeystyle("pc")
, altescapeskeys(true)
, altshiftskeys(false)
, keynavigation(false)
, mousewheelstep(GUI_WheelScrollLines())
, dontscrolltoend(false)
, alternatescroll(false)
, autohidemouse(false)
, history(true)
, historysize(1024)
, delayedrefresh(true)
, lazyresize(false)
, scrollbar(false)
, encoding(CharsetName(CHARSET_UTF8))
, ambiguoustowide(false)
, erasechar("delete")
, reversewrap(false)
, linespacing(0)
, overridetracking("K_SHIFT_CTRL")
, onexit("exit")
, wordselmode("plain")
, wordselchars("_-")
, wordselpattern("")
, pathtranslation("native")
, pathdelimiter("\'")
, answerbackmsg("Bobcat")
, addtopath(false)
, filterctrl(false)
, sizehint(true)
, textreflow(true)
, order(0)
{
	env << "TERM=xterm-256color\n"
		<< "COLORTERM=truecolor\n"
		<< "TERM_PROGRAM=Bobcat";
#if defined(PLATFORM_WIN32)
	#if(defined(flagWIN10))
		ptybackend = "conpty";
	#else
		ptybackend = "winpty";
	#endif
#endif
}

hash_t Profile::GetHashValue() const
{
	return name.GetHashValue();
}

void Profile::Jsonize(JsonIO& jio)
{
	jio
	("Name",				 name)
	("User",				 user)
	("Order",				 order)
	("Command",				 command)
	("Address",				 address)
	("Env",					 env)
	("DontInheritEnv",       noenv)
	("AddExeDirToPATH",      addtopath)
	("ShellIntegration",     shellintegration)
	("Encoding",             encoding)
	("TreatAmbiguousCharsAsWideChars", ambiguoustowide)
	("WindowsPtyBackend",    ptybackend)
	("AsyncIO",              asyncio)
	("WarnOnRootAccess",     warnonrootaccess)
	("Font",				 font)
	("LineSpacing",          linespacing)
	("Bell",				 bell)
	("FlashScreen",          flashscreen)
	("BlinkingText",		 blinktext)
	("TextBlinkInterval",	 blinkinterval)
	("InheritPalette",       inheritpalette)
	("BrightColors",		 lightcolors)
	("AdjustColorstoTheme",  adjustcolors)
	("BrightBoldText",       intensify)
	("DynamicColors",        dynamiccolors)
	("CursorStyle",			 cursorstyle)
	("CursorBlink",			 blinkcursor)
	("CursorLocked",		 lockcursor)
	("InlineImages",         inlineimages)
	("Hyperlinks",           hyperlinks)
	("Annotations",          annotations)
	("ShowProgress",         progress)
	("WindowActions",		 windowactions)
	("WindowReports",		 windowreports)
	("ClipboardReadAccess",  clipboardread)
	("ClipboardWriteAccess", clipboardwrite)
	("FindSelectedText",     findselectedtext)
	("BackspaceKeySends",    erasechar)
	("ReverseWrap",          reversewrap)
	("FunctionKeyStyle",     functionkeystyle)
	("AltEscapesKeys",       altescapeskeys)
	("AltShiftKeys",         altshiftskeys)
	("KeyNavigation",        keynavigation)
	("TrackingOverrideKey",  overridetracking)
	("MouseWheelStep",       mousewheelstep)
	("DontScrollToEnd",      dontscrolltoend)
	("AlternateScroll",      alternatescroll)
	("AutoHideMouseCursor",  autohidemouse)
	("HistoryBuffer",		 history)
	("HistorySize",			 historysize)
	("BufferedRefresh",      delayedrefresh)
	("LazyPageResize",       lazyresize)
	("ShowScrollBar",        scrollbar)
	("ShowSizeHint",         sizehint)
	("TextReflow",           textreflow)
	("WordSelectionMode",    wordselmode)
	("WordSelectionExtras",  wordselchars)
	("WordSelectionPattern", wordselpattern)
	("PathTranslationMode",  pathtranslation)
	("PathDelimiter",        pathdelimiter)
	("FilterCtrlBytes",      filterctrl)
	("TitleFormat",          titleformat)
	("AnswerbackMessage",    answerbackmsg)
	("OnExit",               onexit)
	("Palette",              palette)
	("Finder",               finder)
	("Linkifier",            linkifier)
	("QuickText",            quicktext)
	("WebSearch",            websearch);
}

Profiles::Setup::EmulationProfileSetup::EmulationProfileSetup()
{
	CtrlLayout(selection);
	CtrlLayout(paste);
	tabs.Add(selection.SizePos(), t_("Selection"));
	tabs.Add(paste.SizePos(), t_("Paste"));
	selection.wordselmode.Add("plain", t_("Plain"));
	selection.wordselmode.Add("smart", t_("Smart"));
	selection.wordselmode.SetIndex(0);
	paste.pathtranslation.Add("native", t_("Native"));
	paste.pathtranslation.Add("unix", t_("Unix"));
	paste.pathtranslation.Add("windows", t_("Windows"));
	paste.pathtranslation.SetIndex(0);
}

Profiles::Setup::Setup()
{
	ONCELOCK
	{
		CtrlImg::Set(CtrlImg::I_File, Images::File());
		CtrlImg::Set(CtrlImg::I_Dir, Images::Directory());
		CtrlImg::Set(CtrlImg::I_FileSmall, Images::File());
		CtrlImg::Set(CtrlImg::I_DirSmall, Images::Directory());
		CtrlImg::Set(CtrlImg::I_cut, Images::Cut());
		CtrlImg::Set(CtrlImg::I_copy, Images::Copy());
		CtrlImg::Set(CtrlImg::I_paste, Images::Paste());
		CtrlImg::Set(CtrlImg::I_undo, Images::Undo());
		CtrlImg::Set(CtrlImg::I_undo, Images::Redo());
		CtrlImg::Set(CtrlImg::I_remove, Images::Delete());
		CtrlImg::Set(CtrlImg::I_select_all, Images::SelectAll());
	}
	
	emulation.charset.Add("UTF-8");
	for(int i = 1; i < CharsetCount(); i++) {
		String cset = CharsetName(i);
		if(!cset.StartsWith("dec-"))
			emulation.charset.Add(cset);
	}
	
	Add(tabs.SizePos());
	CtrlLayout(general);
	CtrlLayout(visuals);
	CtrlLayout(emulation);
	dirsel.Attach(general.dir);
	filesel.Attach(general.cmd);
	tabs.Add(general.SizePos(), t_("Environment"));
	tabs.Add(visuals.SizePos(), t_("Appearance"));
	tabs.Add(emulation.SizePos(), t_("Emulation"));
	tabs.Add(finder.SizePos(), t_("Finder"));
	tabs.Add(linkifier.SizePos(), t_("Linkifier"));
	tabs.Add(quicktext.SizePos(), t_("QuickText"));
	tabs.Add(websearch.SizePos(), t_("Web Search"));
	general.cmdexit.Add("exit", t_("Close the terminal"));
	general.cmdexit.Add("keep", t_("Don't close the terminal"));
	general.cmdexit.Add("restart", t_("Restart command"));
	general.cmdexit.Add("restart_failed", t_("Restart command on failure"));
	general.cmdexit.Add("ask", t_("Ask what to do")).SetIndex(0);
	visuals.cursorstyle.Add("block", t_("Block"));
	visuals.cursorstyle.Add("beam", t_("Beam"));
	visuals.cursorstyle.Add("underline", t_("Underline")).SetIndex(0);
	visuals.font.SetDisplay(FontProfileDisplay());
	visuals.font.WhenPush = [this] { visuals.font <<= SelectFont(~visuals.font); visuals.font.Action(); };
	emulation.keystyle.Add("vt", t_("VT style"));
	emulation.keystyle.Add("pc", t_("PC style")).SetIndex(0);
	emulation.charset.SetIndex(0);
	emulation.erasechar.Add("delete", t_("Delete [^?]"));
	emulation.erasechar.Add("backspace", t_("Backspace [^H]"));
	emulation.erasechar.SetIndex(0);
	emulation.overridetracking.Add("K_SHIFT", "Shift");
	emulation.overridetracking.Add("K_ALT",  "Alt");
	emulation.overridetracking.Add("K_CTRL",  "Ctrl");
	emulation.overridetracking.Add("K_CTRL_ALT", "Ctrl+Alt");
	emulation.overridetracking.Add("K_SHIFT_CTRL", "Shift+Ctrl");
	emulation.overridetracking.Add("K_SHIFT_ALT", "Shift+Alt");
	emulation.overridetracking.Add("K_SHIFT_CTRL_ALT", "Shift+Ctrl+Alt");
	emulation.overridetracking.SetIndex(4);

	constexpr const char *titlefmt[] = {
		"%{profile}",
		"%{host}",
		"%{user}",
		"%{title}",
		"%{path}",
		"%%",
		"%[ %]"
	};

	for(const char *s : titlefmt)
		general.titleformat.AddList(s);

#ifdef PLATFORM_WIN32
	#if defined(flagWIN10)
		general.pty.Add("conpty", t_("ConPty"));
	#endif
	general.pty.Add("winpty", t_("Winpty")).SetIndex(0);
	general.warnonrootaccess.Hide();
#else
	#ifndef PLATFORM_LINUX
		general.warnonrootaccess.Hide();
	#endif
	general.pty.Hide();
	general.ptylabel.Hide();
#endif

	for(Ctrl& c : general)   c.WhenAction << [this] { Sync(); };
	for(Ctrl& c : visuals)   c.WhenAction << [this] { Sync(); };
	for(Ctrl& c : emulation) c.WhenAction << [this] { Sync(); };
	for(Ctrl& c : emulation.selection) c.WhenAction << [this] { Sync(); };
	for(Ctrl& c : emulation.paste)     c.WhenAction << [this] { Sync(); };
	Sync();
}

void Profiles::Setup::MapData(CtrlMapper& m, Profile& p) const
{
	m(general.cmd,             p.command)
	(general.dir,              p.address)
	(general.titleformat,      p.titleformat)
	(general.shellintegration, p.shellintegration)
	(general.env,              p.env)
	(general.noenv,            p.noenv)
	(general.addexetopath,     p.addtopath)
	(general.cmdexit,          p.onexit)
	(general.answerback,       p.answerbackmsg)
	(general.pty,              p.ptybackend)
	(general.co,               p.asyncio)
	(general.warnonrootaccess, p.warnonrootaccess)
	(visuals.font,             p.font)
	(visuals.linespacing,      p.linespacing)
	(visuals.cursorstyle,      p.cursorstyle)
	(visuals.blinkcursor,      p.blinkcursor)
	(visuals.lockcursor,       p.lockcursor)
	(visuals.colorprofiles,    p.palette)
	(visuals.inheritpalette,   p.inheritpalette)
	(visuals.adjustcolors,     p.adjustcolors)
	(visuals.lightcolors,      p.lightcolors)
	(visuals.intensify,        p.intensify)
	(visuals.dynamiccolors,    p.dynamiccolors)
	(visuals.blinktext,        p.blinktext)
	(visuals.blinkinterval,    p.blinkinterval)
	(visuals.bell,             p.bell)
	(visuals.flashscreen,      p.flashscreen)
	(visuals.hidemouse,        p.autohidemouse)
	(visuals.scrollbar,        p.scrollbar)
	(visuals.sizehint,         p.sizehint)
	(visuals.noscroll,         p.dontscrolltoend)
	(visuals.delayedrefresh,   p.delayedrefresh)
	(visuals.lazyresize,       p.lazyresize)
	(visuals.textreflow,       p.textreflow)
	(emulation.charset,        p.encoding)
	(emulation.widechars,      p.ambiguoustowide)
	(emulation.images,         p.inlineimages)
	(emulation.hyperlinks,     p.hyperlinks)
	(emulation.annotations,    p.annotations)
	(emulation.progress,       p.progress)
	(emulation.history,        p.history)
	(emulation.historysize,    p.historysize)
	(emulation.windowactions,  p.windowactions)
	(emulation.windowreports,  p.windowreports)
	(emulation.readclipboard,  p.clipboardread)
	(emulation.writeclipboard, p.clipboardwrite)
	(emulation.wheelstep,      p.mousewheelstep)
	(emulation.erasechar,      p.erasechar)
	(emulation.rewrap,         p.reversewrap)
	(emulation.keystyle,       p.functionkeystyle)
	(emulation.altescapes,     p.altescapeskeys)
	(emulation.altshifts,      p.altshiftskeys)
	(emulation.keynavigation,  p.keynavigation)
	(emulation.alternatescroll,p.alternatescroll)
	(emulation.overridetracking, p.overridetracking)
	(emulation.paste.pathtranslation, p.pathtranslation)
	(emulation.paste.pathdelimiter,   p.pathdelimiter)
	(emulation.paste.filter,          p.filterctrl)
	(emulation.selection.wordselmode,      p.wordselmode)
	(emulation.selection.findselectedtext, p.findselectedtext)
	(emulation.selection.wordselpattern, p.wordselpattern);
}

void Profiles::Setup::SetData(const Value& data)
{
	if(!data.Is<Profile>())
		return;
	Profile p = data.To<Profile>();
	name = p.name;
	MapData(CtrlMapper().ToCtrls(), p);
	finder.Load(p);
	linkifier.Load(p);
	quicktext.Load(p);
	websearch.Load(p);
}

Value Profiles::Setup::GetData() const
{
	Profile p(name);
	MapData(CtrlMapper().ToValues(), p);
	finder.Store(p);
	linkifier.Store(p);
	quicktext.Store(p);
	websearch.Store(p);
	return RawToValue(p);
}

void Profiles::Setup::Sync()
{
	bool smartsel = ~emulation.selection.wordselmode == "smart";
	
	visuals.blinkinterval.Enable(~visuals.blinktext);
	visuals.cursorstyle.Enable(!~visuals.lockcursor);
	visuals.blinkcursor.Enable(!~visuals.lockcursor);
	emulation.historysize.Enable(~emulation.history);
	emulation.selection.wordselpattern.Enable(smartsel);
	emulation.selection.wordselchars.Enable(!smartsel);
	emulation.widechars.Enable(~emulation.charset == CharsetName(CHARSET_UTF8));
	Update();
}

Profiles::Profiles(Bobcat& ctx)
: ctx(ctx)
{
	CtrlLayout(*this);
	Ctrl::Add(setup.HSizePosZ(141, 2).VSizePosZ(3, 3));
	list.AddColumn(t_("Name"));
	list.AddCtrl(setup);
	list.WhenSel  = [this] { Sync(); };
	list.WhenLeftDouble = [this] { if(GetCtrl()) SetDefault(); };
	list.WhenBar  = [this](Bar& bar) { ContextMenu(bar); };
	list.WhenDrag = [this] { Drag(); };
	list.WhenDropInsert = [this](int line, PasteClip& d) { DnDInsert(line, d); };
	list.SetFrame(0, toolbar);
	Sync();
}

void Profiles::ContextMenu(Bar& bar)
{
	bool b = list.IsCursor();
	bool q = b && list.GetCursor() < list.GetCount() - 1;
	bar.Add(t_("Add profile"), Images::Add(), [this]() { Add(); }).Key(K_INSERT);
	bar.Add(b, t_("Clone profile"), Images::Copy(), [this]() { Clone(); }).Key(K_CTRL|K_C);
	bar.Add(b, t_("Rename profile"), Images::Rename(), [this]() { Rename(); }).Key(K_F2);
	bar.Add(b, t_("Remove profile"), Images::Delete(), [this]() { Remove(); }).Key(K_DELETE);
	bar.Add(list.GetCursor() > 0, t_("Move up"), Images::Up(), [this]() { list.SwapUp(); }).Key(K_CTRL_UP);
	bar.Add(q, t_("Move down"), Images::Down(), [this]() { list.SwapDown(); }).Key(K_CTRL_DOWN);
	if(bar.IsMenuBar()) {
		bar.Separator();
		bar.Add(b, t_("Set as default profile"), [this]() { SetDefault(); }).Key(K_CTRL|K_D);
		bar.Separator();
		bar.Add(t_("Open profiles directory"), Images::Open(), []{ LaunchWebBrowser(ProfilesDir()); }).Key(K_CTRL_HOME);
	}
}

void Profiles::Add()
{
	if(String s; EditTextNotNull(s, t_("New Profile"), t_("Name"))) {
		if(list.Find(s) >= 0) {
			Exclamation("Profile named \"" + s + "\" already exists.");
		} else {
			list.Add(s, RawToValue(Profile(s)));
			list.GoEnd();
		}
	}
	Sync();
}

void Profiles::Clone()
{
	if(String s; EditTextNotNull(s, t_("Clone Profile"), t_("Name"))) {
		if(list.Find(s) >= 0) {
			Exclamation("Profile named \"" + s + "\" already exists.");
		}
		else {
			Profile source = list.Get(1).To<Profile>();
			Profile p(source);
			p.name = s;
			list.Add(p.name, RawToValue(p));
			list.GoEnd();
		}
	}
	Sync();
}

void Profiles::Rename()
{
	if(!list.IsCursor())
		return;
	
	if(String s(list.Get(0)); EditTextNotNull(s, t_("Rename Profile"), t_("New name"))) {
		if(list.Find(s) >= 0) {
			Exclamation("Profile named \"" + s + "\" already exists.");
		}
		else {
			Profile p = list.Get(1).To<Profile>();
			String f = ProfileFile(p.name);
			if(FileExists(f))
				DeleteFile(f);
			if(p.name == ctx.settings.defaultprofile) {
				ctx.settings.defaultprofile = s;
				SaveConfig(ctx);
			}
			p.name = s;
			list.Set(0, p.name);
			list.Set(1, RawToValue(p));
		}
	}
	Sync();
}

void Profiles::Remove()
{
	const char* msg = t_("Do you really want to delete profile '%s'?");
	if(!list.IsCursor())
		return;
	String s = list.GetKey();
	if(PromptYesNo(DeQtf(Format(msg, s)))) {
		String f = ProfileFile(s);
		if(FileExists(f))
			DeleteFile(f);
		list.Remove(list.GetCursor());
		Sync();
	}
}

void Profiles::SetDefault()
{
	if(list.GetCount()) {
		ctx.settings.defaultprofile = list.Get(0);
		SaveConfig(ctx);
		Sync();
	}
}

void Profiles::Sync()
{
	setup.Sync();
	toolbar.Set([this](Bar& bar) { ContextMenu(bar); });
	for(int i = 0; i < list.GetCount(); i++) {
		list.SetDisplay(i, 0, ProfileNameDisplay());
	}
}

int Profiles::Load()
{
	VectorMap<String, Profile> profiles;
	if(LoadProfiles(profiles)) {
		list.Clear();
		for(const auto& p : ~profiles)
			list.Add(p.key, RawToValue(clone(p.value)));
		list.Sort(1, [](const Value& a, const Value& b) -> int { return a.To<Profile>().order - b.To<Profile>().order; });
		if(int current = list.Find(ctx.GetActiveProfile(), 0); current >= 0)
			list.SetCursor(current);
	}
	return !profiles.IsEmpty();
}

void Profiles::Store()
{
	bool hasDefault = false;
	for(int i = 0; i < list.GetCount(); i++) {
		String  s = list.Get(i, 0).To<String>();
		Profile p = list.Get(i, 1).To<Profile>();
		p.order = i;
		hasDefault |= s == ctx.settings.defaultprofile;
		if(!StoreProfile(p))
			LLOG("Warning: Failed to store profile " << s);
	}
	if(!hasDefault && list.GetCount()) {
		ctx.settings.defaultprofile = list.Get(0, 0).To<String>();
		SaveConfig(ctx);
	}
}

void Profiles::Drag()
{
	if(list.DoDragAndDrop(InternalClip(list, "profilelist"), list.GetDragSample()) == DND_MOVE)
		list.RemoveSelection();
}

void Profiles::DnDInsert(int line, PasteClip& d)
{
	if(AcceptInternal<ArrayCtrl>(d, "profilelist")) {
		const ArrayCtrl& src = GetInternal<ArrayCtrl>(d);
		bool self = &src == &list;
		Vector<Vector<Value>> data;
		for(int i = 0; i < src.GetCount(); i++)
			if(src.IsSel(i)) {
				Value pname = src.Get(i, 0);
				Value pbody = src.Get(i, 1);
				auto& q = data.Add();
				q.Add(pname);
				q.Add(pbody);
			}
		list.InsertDrop(line, data, d, self);
		list.SetFocus();
	}
}

Profile LoadProfile(const String& name)
{
	Profile p;
	if(String path = ProfileFile(name); FileExists(path)) {
		try
		{
			Value q = ParseJSON(LoadFile(path));
			JsonIO jio(q);
			p.Jsonize(jio);
		}
		catch(const JsonizeError& e)
		{
			LLOG("Jsonization error: " << e);
		}
		catch(const ValueTypeError& e)
		{
			LLOG("Value type error: " << e);
		}
		catch(const CParser::Error& e)
		{
			LLOG("Parser error: " << e);
		}
		catch(...)
		{
			LLOG("Unknown exception");
		}
	}
	return pick(p);
}

bool LoadProfiles(VectorMap<String, Profile>& v)
{
	for(const String& s : GetProfileFilePaths()) {
		try
		{
			Value q = ParseJSON(LoadFile(s));
			JsonIO jio(q);
			Profile p;
			p.Jsonize(jio);
			String name = p.name;
			v.Add(name, pick(p));
		}
		catch(const JsonizeError& e)
		{
			LLOG("Jsonization error: " << e);
		}
		catch(const ValueTypeError& e)
		{
			LLOG("Value type error: " << e);
		}
		catch(const CParser::Error& e)
		{
			LLOG("Parser error: " << e);
		}
		catch(...)
		{
			LLOG("Unknown exception");
		}
	}
	return !v.IsEmpty();
}

bool StoreProfile(Profile& p)
{
	try
	{
		JsonIO jio;
		p.Jsonize(jio);
		String path = ProfileFile(p.name);
		if(!FileExists(path))
			RealizePath(path);
		if(!SaveFile(path, (String) AsJSON(jio.GetResult(), true)))
			throw Exc("Unable to save file: " << path);
		return true;
	}
	catch(const JsonizeError& e)
	{
		LLOG("Jsonization error: " << e);
	}
	catch(const ValueTypeError& e)
	{
		LLOG("Value type error: " << e);
	}
	catch(const Exc& e)
	{
		LLOG("File system error: " << e);
	}
	catch(...)
	{
		LLOG("Unknown exception");
	}
	return false;
}

Profile LoadDefaultProfile(Bobcat& ctx)
{
	String& defprofile = ctx.settings.defaultprofile;

	if(IsNull(defprofile) || !FileExists(ProfileFile(defprofile))) {
		if(Vector<String> available = GetProfileNames(); available.GetCount()) {
			defprofile = available[0];
			SaveConfig(ctx);
		}
		else {
			Profile p(t_("Local"));
			if(StoreProfile(p)) {
				defprofile = p.name;
			}
			SaveConfig(ctx);
			return p;
		}
	}

	return LoadProfile(defprofile);
}

String ProfilesDir()
{
	return ConfigFile("profiles");
}

String ProfileFile(const String& name)
{
	return AppendFileName(ProfilesDir(), name + ".profile");
}

Vector<String> GetProfileFilePaths()
{
	return FindAllPaths(ProfilesDir(), "*.profile");
}

Vector<String> GetProfileNames()
{
	VectorMap<String, Profile> v;
	LoadProfiles(v);
	Vector<String> names(v.GetKeys(), 0);
	Sort(names, [&v](const String& a, const String& b) -> int { return v.Get(a).order < v.Get(b).order; });
	return names;
}

String ShortcutKeysFile()
{
	return ConfigFile("bobcat.keys");
}

bool LoadShortcutKeys()
{
	String s = LoadFile(ShortcutKeysFile());
	if(!s.IsVoid())
		RestoreKeys(s);
	return !s.IsVoid();
}

void SaveShortcutKeys()
{
	String s = StoreKeys();
	SaveFile(ShortcutKeysFile(), s);
}

}
