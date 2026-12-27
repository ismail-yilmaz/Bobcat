// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2026, İsmail Yılmaz

#include "Bobcat.h"

#define LLOG(x)  // RLOG(x)
#define LDUMP(x) // RDUMP(x)

using namespace Upp;

void PrintHelp(Stream& out = Cout())
{
#ifdef PLATFORM_POSIX

	String txt;
	txt << t_("Usage:") << "\n"
		<< "\tbobcat [" << t_("OPTIONS") << "] -- [" << t_("COMMAND") << "...]\n";
	
	CmdArgType type = CmdArgType::General;
	
	for(auto t : { CmdArgType::General, CmdArgType::Environment, CmdArgType::Emulation, CmdArgType::Appearance }) {
			if(type != t && type == CmdArgType::General) {
				txt << "\n" << t_("Profile Specific Options") << "\n";
				type = t;
			}
			txt << "\n" << GetCmdArgTypeName(t) << "\n";
			for(const CmdArg *a : FindCmdArgs(t)) {
				txt << "\t";
				String sopt = a->sopt;
				String lopt = a->lopt;
				
				if(!sopt.IsEmpty()) {
					txt << "-" << sopt;
					if(!lopt.IsEmpty())
						txt << ", ";
				}
				else {
					txt << "    ";
				}
				
				if(!lopt.IsEmpty())
					txt << "--" << lopt;
				
				if(!String(a->arg).IsEmpty())
					txt << " " << a->arg;
		
		        int padding = 30 - (txt.GetLength() - txt.ReverseFind('\n') - 1);
		        txt << String(' ', max(1, padding)) << a->desc << "\n";
			}
	}
	out << txt;
	
#else
	(void)out;
	PromptOK(GetTopic("Bobcat/docs/usage_en-us"));
#endif
}

void PrintProfileList()
{
	String list;
	for(const String& s : GetProfileNames())
		list << s << "\n";
#ifdef PLATFORM_POSIX
	Cout() << list;
#else
	PromptOK(DeQtf(list));
#endif
}

void PrintPaletteList()
{
	String list;
	for(const String& s : GetPaletteNames())
		list << s << "\n";
#ifdef PLATFORM_POSIX
	Cout() << list;
#else
	PromptOK(DeQtf(list));
#endif
}

void PrintGuiThemeList()
{
	String list;
	for(const auto& theme: GetAllGuiThemes())
		list << theme.b << "\n";
#ifdef PLATFORM_POSIX
	Cout() << list;
#else
	PromptOK(DeQtf(list));
#endif
}

void PrintFontList()
{
	String list;
	for(int i = 0; i < Font::GetFaceCount(); i++)
		if((Font::GetFaceInfo(i) & Font::FIXEDPITCH)) {
			list << Font::GetFaceName(i) << "\n";
		}
#ifdef PLATFORM_POSIX
	Cout() << list;
#else
	PromptOK(DeQtf(list));
#endif
}

void BobcatAppMain()
{
	SetLanguage(SetLNGCharset(GetSystemLNG(), CHARSET_UTF8));
	
	Size page_size(80, 24);
	bool fullscreen = false;
	
	Bobcat app;
	LoadConfig(app);
	
	try {
		
		// Try loading the active profile, if any, and create and fallback configuration on failure.
		Profile p = LoadDefaultProfile(app);
		
		if(const Vector<String>& cmd = CommandLine(); !cmd.IsEmpty()) {
			CmdArgList arglist;
			String cmdargerr;
			if(CmdArgParser argparser(GetCmdArgs()); argparser.Parse(cmd, arglist, cmdargerr)) {
				// Note that selected profile should be loaded before any profile related options.
				if(arglist.HasOption("help"))
				{
					PrintHelp();
					return;
				}
				if(arglist.HasOption("settings"))
				{
					CheckPrivileges(app);
					app.Settings();
					return;
				}
				if(arglist.HasOption("list"))
				{
					PrintProfileList();
					return;
				}
				if(arglist.HasOption("version"))
				{
#ifdef PLATFORM_POSIX
					Cout() << GetBuildInfo() << "\n";
#else
					PromptOK(DeQtf(GetBuildInfo()));
#endif
					return;
				}
				if(arglist.HasOption("list-palettes"))
				{
					PrintPaletteList();
					return;
				}
				if(arglist.HasOption("list-fonts"))
				{
					PrintFontList();
					return;
				}
				if(arglist.HasOption("list-gui-themes"))
				{
					PrintGuiThemeList();
					return;
				}
				if(String q = arglist.Get("profile"); !IsNull(q))
				{
					p = LoadProfile(q);
				}
				for(const String& opt : arglist.order) {
					if(opt == "gui-theme") {
						if(String q = arglist.Get("gui-theme"); !IsNull(q))
							app.settings.guitheme = q;
					}
					else
					if(opt == "show-bars") {
						app.settings.showmenu = true;
						app.settings.showtitle = true;
						app.settings.showtabs = true;
					}
					else
					if(opt == "hide-bars") {
						app.settings.showmenu = false;
						app.settings.showtitle = false;
						app.settings.showtabs = false;
					}
					else
					if(opt == "show-menubar") {
						app.settings.showmenu = true;
					}
					else
					if(opt == "hide-menubar") {
						app.settings.showmenu = false;
					}
					else
					if(opt == "show-titlebar") {
						app.settings.showtitle = true;
					}
					else
					if(opt == "hide-titlebar") {
						app.settings.showtitle = false;
					}
					else
					if(opt == "show-tabbar") {
						app.settings.showtabs = true;
					}
					else
					if(opt == "hide-tabbar") {
						app.settings.showtabs = false;
					}
					else
					if(opt == "show-borders") {
						app.settings.frameless = false;
					}
					else
					if(opt == "hide-borders") {
						app.settings.frameless = true;
					}
					else
					if(opt == "fullscreen") {
						fullscreen = true;
						app.Maximize(false);
					}
					else
					if(opt == "maximize") {
						app.Maximize();
						fullscreen = false;
					}
					else
					if(opt == "geometry") {
						String q = arglist.Get("geometry");
						if(Size sz = ParsePageSize(q); !IsNull(sz)) {
							page_size = sz;
							app.Maximize(false);
							fullscreen = false;
						}
						else {
							Cerr() << Format(t_("Invalid geometry: %s"), q) << "\n";
							SetExitCode(1);
							return;
						}
					}
	#ifdef PLATFORM_WIN32
					else
					if(opt == "pty-backend") {
						if(String q = arglist.Get("pty-backend"); !IsNull(q))
							p.ptybackend = q;
					}
	#endif
					else
					if(opt == "restart") {
						p.onexit = "restart";
					}
					else
					if(opt == "restart-failed") {
						p.onexit = "restart_failed";
					}
					else
					if(opt == "keep") {
						p.onexit = "keep";
					}
					else
					if(opt == "dont-keep") {
						p.onexit = "exit";
					}
					else
					if(opt == "ask") {
						p.onexit = "ask";
					}
					else
					if(opt == "environment") {
						p.noenv = false;
					}
					else
					if(opt == "no-environment") {
						p.noenv = true;
					}
					else
					if(opt == "working-dir") {
						if(String q = arglist.Get("working-dir"); !IsNull(q))
							p.address = q;
					}
					else
					if(opt == "vt-style-fkeys") {
						p.functionkeystyle = "vt";
					}
					else
					if(opt == "pc-style-fkeys") {
						p.functionkeystyle = "pc";
					}
					else
					if(opt == "window-reports") {
						p.windowreports = true;
					}
					else
					if(opt == "no-window-reports") {
						p.windowreports = false;
					}
					else
					if(opt == "window-actions") {
						p.windowactions = true;
					}
					else
					if(opt == "no-window-actions") {
						p.windowactions = false;
					}
					else
					if(opt == "hyperlinks") {
						p.hyperlinks = true;
					}
					else
					if(opt == "no-hyperlinks") {
						p.hyperlinks = false;
					}
					else
					if(opt == "inline-images") {
						p.inlineimages = true;
					}
					else
					if(opt == "no-inline-images") {
						p.inlineimages = false;
					}
					else
					if(opt == "annotations") {
						p.annotations = true;
					}
					else
					if(opt == "no-annotations") {
						p.annotations = false;
					}
					else
					if(opt == "clipboard-access") {
						p.clipboardread = true;
						p.clipboardwrite = true;
					}
					else
					if(opt == "no-clipboard-access") {
						p.clipboardread = false;
						p.clipboardwrite = false;
					}
					else
					if(opt == "palette") {
						if(String q = arglist.Get("palette"); !IsNull(q))
							p.palette = q;
					}
					else
					if(opt == "font-family") {
						if(String q = arglist.Get("font-family"); !IsNull(q)) {
							if(Font f = p.font; f.FaceName(q).IsFixedPitch())
								p.font = f;
						}
					}
					else
					if(opt == "font-size") {
						String q = arglist.Get("font-size");
						int fsz = 0;
						if(!ParseCmdInt(q, fsz) || fsz <= 0) {
							Cerr() << Format(t_("Invalid font size: %s"), q) << "\n";
							SetExitCode(1);
							return;
						}
						p.font.Height(clamp(fsz, 6, 128));
					}
					else
					if(opt == "bell") {
						p.bell = true;
					}
					else
					if(opt == "no-bell") {
						p.bell = false;
					}
				}
				if(!IsNull(arglist.command))
				{
					p.command = arglist.command;
				}
			}
			else {
				Cerr() << t_("Command line error.");
				if(!IsNull(cmdargerr))
					Cerr() << " [" << cmdargerr << "]";
				Cerr() << "\n\n";
				PrintHelp(Cerr());
				SetExitCode(1);
				return;
			}
		}

		CheckPrivileges(app);
		LoadShortcutKeys();
		LoadGuiFont(app);
		LoadGuiTheme(app);
		app.Run(p, page_size, fullscreen);
		SaveShortcutKeys();

	}
	catch(const Exc& e) {
		LLOG(e);
		Exit(1);
	}
	catch(...) {
		LLOG("Unknown exception");
		Exit(1);
	}

}

#ifdef flagWEBGUI
CONSOLE_APP_MAIN
{
#ifdef _DEBUG
	TurtleServer::DebugMode();
#endif

	String host  = "localhost";
	int port     = 8888;
	int maxconn  = 15;
	int maxmemkb = 100000000;
	
	if(const Vector<String>& cmd = CommandLine(); !cmd.IsEmpty()) {
		CmdArgList arglist;
		String cmdargerr;
		if(!CmdArgParser(GetCmdArgs()).Parse(cmd, arglist, cmdargerr)) {
			Cerr() << t_("Command line error.");
			if(!IsNull(cmdargerr))
				Cerr() << " [" << cmdargerr << "]";
			Cerr() << "\n";
#ifdef PLATFORM_POSIX
			Cerr() << "\n";
			PrintHelp(Cerr());
#endif
			SetExitCode(1);
			return;
		}
		if(arglist.HasOption("url")) {
			String raw = arglist.Get("url");
			if(IsNull(raw)) {
				Cerr() << Format(t_("Invalid URL: %s"), raw) << "\n";
				SetExitCode(1);
				return;
			}
			int sep = raw.Find("://");
			int slash = raw.FindFirstOf("/?#");
			if(sep < 0 || (slash >= 0 && sep > slash))
				raw = (raw.StartsWith("//") ? "http:" : "http://") + raw;
			UrlInfo url(raw);
			if(!IsNull(url.host))
				host = url.host;
			if(!IsNull(url.port)) {
				int v = 0;
				if(!ParseCmdInt(url.port, v) || v <= 0 || v > 65535) {
					Cerr() << Format(t_("Invalid port: %s"), url.port) << "\n";
					SetExitCode(1);
					return;
				}
				port = v;
			}
			if(int q = url.array_parameters.Find("max_connection"); q >= 0 && !url.array_parameters[q].IsEmpty()) {
				String val = url.array_parameters[q].Top();
				int v = 0;
				if(!ParseCmdInt(val, v) || v <= 0) {
					Cerr() << Format(t_("Invalid max_connection: %s"), val) << "\n";
					SetExitCode(1);
					return;
				}
				maxconn = v;
			}
			if(int q = url.array_parameters.Find("memory_limit"); q >= 0 && !url.array_parameters[q].IsEmpty()) {
				String val = url.array_parameters[q].Top();
				int v = 0;
				if(!ParseCmdInt(val, v) || v <= 0) {
					Cerr() << Format(t_("Invalid memory_limit: %s"), val) << "\n";
					SetExitCode(1);
					return;
				}
				maxmemkb = v;
			}
		}
	}

	MemoryLimitKb(maxmemkb); // Can aid preventing DDoS attacks.

	TurtleServer guiserver;
	guiserver.Host(host);
	guiserver.HtmlPort(port);
	guiserver.MaxConnections(maxconn);
	RunTurtleGui(guiserver, BobcatAppMain);
}
#elif flagSDLGUI
CONSOLE_APP_MAIN
{
	Rect screen(0, 0, 1024, 768);

	if(const Vector<String>& cmd = CommandLine(); !cmd.IsEmpty()) {
		CmdArgList arglist;
		String cmdargerr;
		if(!CmdArgParser(GetCmdArgs()).Parse(cmd, arglist, cmdargerr)) {
			Cerr() << t_("Command line error.");
			if(!IsNull(cmdargerr))
				Cerr() << " [" << cmdargerr << "]";
			Cerr() << "\n";
#ifdef PLATFORM_POSIX
			Cerr() << "\n";
			PrintHelp(Cerr());
#endif
			SetExitCode(1);
			return;
		}
		if(arglist.HasOption("screen-size")) {
			String q = arglist.Get("screen-size");
			int w = 0, h = 0;
			if(Vector<String> v = Split(ToLower(q), 'x', false); v.GetCount() == 2
			&& ParseCmdInt(v[0], w) && ParseCmdInt(v[1], h) && w > 0 && h > 0) {
				screen.SetSize(clamp(w, 1024, 4096), clamp(h, 768, 4096));
			}
			else {
				Cerr() << Format(t_("Invalid screen size: %s"), q) << "\n";
				SetExitCode(1);
				return;
			}
		}
	}
	SDL2GUI gui;
	gui.Create(screen, t_("Bobcat [SDL2-GUI]"), true);
	RunVirtualGui(gui, BobcatAppMain);
}
#else
GUI_APP_MAIN
{
	BobcatAppMain();
}
#endif