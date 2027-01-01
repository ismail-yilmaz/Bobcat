// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2027, İsmail Yılmaz

#ifndef _Bobcat_Bobcat_h
#define _Bobcat_Bobcat_h

#ifdef flagWEBGUI
#include <Turtle/Turtle.h>
#elif  flagSDLGUI
#include <VirtualGui/SDL2GL/SDL2GL.h>
#endif

#include <plugin/tif/tif.h>
#include <plugin/pcre/Pcre.h> // WebGui Windows compilation fix: This has to be above the other include files.

#include <MessageCtrl/MessageCtrl.h>
#include <Terminal/Terminal.h>
#include <PtyProcess/PtyProcess.h>

#ifdef PLATFORM_POSIX
#include <pwd.h>
#endif

namespace Upp {

#define TOPICFILE <Bobcat/docs.tpp/all.i>
#include <Core/topic_group.h>

#define KEYGROUPNAME "General"
#define KEYNAMESPACE AppKeys
#define KEYFILE <Bobcat/Application.key>
#include <CtrlLib/key_header.h>

#define KEYGROUPNAME TERMINALCTRL_KEYGROUPNAME
#define KEYNAMESPACE TerminalCtrlKeys
#define KEYFILE <Bobcat/Terminal.key>
#include <CtrlLib/key_header.h>

#define IMAGEFILE <Bobcat/Bobcat.iml>
#define IMAGECLASS Images
#include <Draw/iml_header.h>

#define  TFILE <Bobcat/Bobcat.t>
#include <Core/t.h>

// Forward declaration
struct Bobcat;
struct Terminal;
struct Stacker;
struct Profile;
struct ItemInfo;
struct ProgramInfo;
struct HighlightInfo;
struct DisplayInfo;

// Global context
Ptr<Bobcat> GetContext();
void SetContext(Bobcat& ctx);

#include "Palette.h"

#define LAYOUTFILE <Bobcat/Bobcat.lay>
#include <CtrlCore/lay.h>

enum class ViewMode {
    Stacked,
    Windowed,
    AutoSplit,
    LeftSplit,
    RightSplit,
    TopSplit,
    BottomSplit,
};

#include "Splitter.h"
#include "Stacker.h"
#include "WebSearch.h"
#include "QuickText.h"
#include "Linkifier.h"
#include "Finder.h"
#include "Navigator.h"
#include "Tabs.h"
#include "Profile.h"
#include "Terminal.h"

struct Bobcat : Pte<Bobcat> {
    Bobcat();
    
    bool        AddTerminal(const Profile& profile, ViewMode mode = ViewMode::Stacked);
    bool        AddTerminal(const String& key = Null, ViewMode mode = ViewMode::Stacked);
    bool        NewTerminalFromActiveProfile(ViewMode mode = ViewMode::Stacked);
    void        RemoveTerminal(Terminal& t);
    void        ActivateTerminal();
    Terminal*   GetActiveTerminal();
    String      GetActiveProfile();

    Vector<Terminal*> GetTerminalGroup(hash_t id);
    Vector<Terminal*> GetTerminalGroup(const Profile& p);
    
    void        Run(const Profile& profile, Size size, bool fullscreen = false);
    
    void        Close();
    void        Settings();

    Bobcat&     Maximize(bool b = true);
    bool        IsMaximized() const;
    Bobcat&     Minimize(bool b = true);
    bool        IsMinimized() const;

    Bobcat&     FullScreen(int mode);
    Bobcat&     ToggleFullScreen();
    Bobcat&     NoFullScreen();
    bool        IsFullScreen() const;

    Bobcat&     Resize(Size sz);
    Bobcat&     SetPageSize(Size sz);
    Bobcat&     SetRect(Rect r);

    Bobcat&     SetupMenuBar();
    Bobcat&     ShowMenuBar(bool b = true);
    Bobcat&     HideMenuBar();
    bool        HasMenuBar() const;

    Bobcat&     ToggleBars();
    Bobcat&     ToggleNavigator();

    void        Sync();
    void        SyncWindowTitle();
    void        SyncBackground();
    void        SyncBrightness();
    void        SyncNotifications();
    void        SyncTerminals();
    void        SyncTerminalProfiles();
    
    void        MainMenu(Bar& menu);
    void        FileMenu(Bar& menu);
    void        EditMenu(Bar& menu);
    void        ViewMenu(Bar& menu);
    void        EmulationMenu(Bar& menu);
    void        SetupMenu(Bar& menu);
    void        HelpMenu(Bar& menu);
    void        TermMenu(Bar& menu);
    void        TermSubmenu(Bar& menu, const Vector<String>& list);
    void        TermSplitMenu(Bar& menu);
    void        ListMenu(Bar& menu);
    void        SizeMenu(Bar& menu);
    
    void        ScreenShot();
    void        About();
    void        Help();

    void        ProcessEvents();
    
    struct  Config {
        Config();
        String      guitheme;
        Font        guifont;
        String      defaultprofile;
        String      titlealignment;
        String      notificationalignment;
        bool        notificationanimation;
        String      finderalignment;
        String      stackdirection;
        int         stackanimation;
        bool        stackwheel;
        bool        savescreenshot;
        bool        custominputmethod;
        String      custompagesizes;
        bool        warnifelevated;
        bool        showmenu;
        bool        showtitle;
        bool        frameless;
        bool        serializeplacement;
        bool        backgroundimage;
        String      backgroundimagepath;
        String      backgroundimagemode;
        int         backgroundimageblur;
        int         ptywaitinterval;
        int         dimlevel;
        String      splitterorientation;
        bool        showtabs;
        String      tabsalignment;
        void        Jsonize(JsonIO& jio);
    };
    
    struct ViewCtrl : ParentCtrl {
        ViewCtrl();
        void        SetData(const Value& v) final;
        Value       GetData() const final;
        void        Paint(Draw& w) final;
        Value       data;
        String      mode;
    };

    TopWindow  window;
    MenuBar    menubar;
    ViewCtrl   view;
    Stacker    stack;
    TabBar     tabbar;
    Navigator  navigator;
    Config     settings;
    Array<Terminal> terminals;
};

// Generic terminal buffer item information. (For highlighting and other markers)

struct ItemInfo : Moveable<ItemInfo> {
    Point pos    = { 0, 0 };
    int   length = 0;
    Value data;
    hash_t GetHashValue() const { return pos.y; }
};

inline bool operator==(const ItemInfo& a, const ItemInfo& b) { return a.pos.y == b.pos.y; };
inline bool operator<(const ItemInfo& a, const ItemInfo& b)  { return a.pos.y < b.pos.y; };

// Host app information structure

struct ProgramInfo : Moveable<ProgramInfo> {
    enum class State {
        Idle,
        Done,
        Working,
        Blocked,
        Error
    } status;
    
    String app;
    String title;
    String msg;
    Ptr<MessageBox> notification;
    int    progress;
    
    ProgramInfo();
    ProgramInfo(const String& s);
    
    bool IsIdle() const;
    bool IsDone() const;
    bool IsWorking() const;
    bool IsBlocked() const;
    bool IsError() const;
    bool IsUrgent() const;
    bool IsAlert() const;
};

// Generic highlighting structure.

struct HighlightInfo : Moveable<HighlightInfo> {
    VectorMap<int, VTLine>* line = nullptr;
    Vector<VTCell*> highlighted;
    const ItemInfo* iteminfo;
    int             posindex = 0;
    int             offset   = 0;
    bool            adjusted = false;
};

// Generic display info structure.

struct DisplayInfo : Moveable<DisplayInfo> {
    String title;
    String msg;
    Color  msgcolor;
    bool   focus:1;
    bool   hover:1;
    bool   dnd:1;
    bool   showmsg:1;
    bool   urgent:1;
    int    state;
    Image  icon;
    Image  mimg;
    
    DisplayInfo();
    bool IsAlert() const;
};

// A general purpose status strip
struct StatusStrip {
    struct Entry : Moveable<Entry> {
        Image img;
        Size  sz;
        Color ink;
        bool  slash;
        Event<Draw&, const Rect&> paint;
    };

    StatusStrip();
    
    static Size  FitIcon(const Image& img, int maxico);
    StatusStrip& Add(bool on, const Image& img, Color ink = Null, bool slash = false);
    StatusStrip& Add(bool on, const Event<Draw&, const Rect&>& paint, Size sz);
    bool         IsEmpty() const;
    Size         GetSize() const;
    void         Paint(Draw& w, const Rect& r) const;
    void         PaintPill(Draw& w, const Rect& pbox, bool frame = true) const;
    static void  Build(StatusStrip& strip, Terminal& term);
    static void  DrawStrip(Draw& w, const Rect r, Terminal& term, bool frame = true);
    
    int maxico;
    int padx;
    int gap;
    int marginx;
    int marginy;
    int minheight;
    Vector<Entry> entries;
};

Font       GetSubUiFont();
Color      BlendStatusInk(Color msgcolor, Color ink, Color paper);

// Command line arguments/options parsing stuff

enum class CmdArgType {
    General,
    Environment,
    Emulation,
    Appearance
};

struct CmdArg {
    CmdArgType  type;
    const char *sopt;
    const char *lopt;
    const char *arg;
    const char *desc;
};

struct CmdArgList {
    String command;
    Vector<String> order;
    VectorMap<String, String> options;
    bool HasOption(const char *id) const;
    String Get(const char *id, const String& defval = Null) const;
};

class CmdArgParser {
public:
    CmdArgParser(const Array<CmdArg>& args);
    bool Parse(const Vector<String>& cmdline, CmdArgList& list, String& error);

private:
    const CmdArg *Find(const String &arg) const;
    const Array<CmdArg>& args;
};

const Array<CmdArg>&  GetCmdArgs();
Vector<const CmdArg*> FindCmdArgs(CmdArgType t);
const char*           GetCmdArgTypeName(CmdArgType t);

// Global functions.

FileSel& BobcatFs();

bool SpawnNewProcess(Bobcat& ctx, const String& pname, const String& dir = Null,
                                                    const String& palette = Null);

void LoadConfig(Bobcat& ctx);
void SaveConfig(Bobcat& ctx);

dword  GetModifierKey(String s);
String GetModifierKeyDesc(dword keyflags);
dword  GetAKModifierKey(const KeyInfo& k, int index = 0);

String GetUpTime(Time t);
String GetDefaultShell();
String GetVersion();
String GetBuildInfo();

bool ParseCmdInt(const String& s, int& out);
Size ParsePageSize(const String& s);

const Display& StdBackgroundDisplay();
const Display& NormalImageDisplay();
const Display& TiledImageDisplay();

Size GetMLTextSize(const wchar *text, Font font, int cx, int maxlines = INT_MAX,
                                                  const char *ellipsis = "...");
int  GetMLTextHeight(const wchar *text, Font font, int cx, int maxlines = INT_MAX,
                                                  const char *ellipsis = "...");
void DrawMLText(Draw& draw, int x, int y, int cx, const wchar *text, Font font, Color ink,
                int align = ALIGN_LEFT, int maxlines = INT_MAX, const char *ellipsis = "...");
                
void  SetSearchStatusText(FrameLR<DisplayCtrl>& status, const String& txt);

void OpenProfileMenu(Bobcat& ctx);

void LoadGuiTheme(const String& s);
void LoadGuiTheme(Bobcat& ctx);
void LoadGuiFont(Bobcat& ctx);
Vector<Tuple<void (*)(), String, String>> GetAllGuiThemes();

int  GetStdBarHeight();

bool IsWaylandEnabled();
void EnableWayland(bool b);

void CheckPrivileges(const Bobcat& ctx);

MessageCtrl& GetNotificationDaemon();

Ptr<MessageBox> AskYesNo(Ctrl& ctrl, const String& text, const String& yes, const String& no,
                            MessageBox::Type type, const Event<int>& action);
Ptr<MessageBox> Notify(Ctrl& ctrl, const String& text, int timeout = 0);
Ptr<MessageBox> Warning(Ctrl& ctrl, const String& text, int timeout = 0);
Ptr<MessageBox> Error(Ctrl& ctrl, const String& text, int timeout = 0);
}
#endif