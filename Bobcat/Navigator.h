// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2023-2026, İsmail Yılmaz

#ifndef _Bobcat_Navigator_h_
#define _Bobcat_Navigator_h_

struct Navigator : ParentCtrl {
    Navigator(Bobcat& ctx);
    ~Navigator();

    Navigator&    Show(bool ok = true);
    Navigator&    Hide();
    void          Search();
    void          SetSearchResults(int n = 0);
    int           SyncItemLayout();
    void          Sync();
    void          Animate(bool refresh = true);
    void          Layout() override;
    void          State(int reason) override;

    void          Paint(Draw& w) override;

    void          RightDown(Point pt, dword keyflags) override;
    void          MouseWheel(Point pt, int zdelta, dword keyflags) override;
    void          DragAndDrop(Point pt, PasteClip& d) override;
    void          DragRepeat(Point pt) override;
    void          DragLeave() override;
    void          CancelMode() override;
    bool          Key(dword key, int count) override;

    int           GetCursor();

    void          SwapItem(int i, int ii);
    void          SwapFirst();
    void          SwapLast();
    void          SwapPrev();
    void          SwapNext();

    void          AnimateSwap(int i, int ii);

    Event<Bar&>   WhenBar;
    Event<>       WhenClose;
    Event<Ctrl&>  WhenGotoItem;
    Event<Ctrl&>  WhenRemoveItem;

    struct Item : public WithNavigatorItemLayout<Ctrl> {
    public:
        Item();

        Navigator*   GetNavigator() const;
        void         SyncClose();
        Point        MapDropPoint(Point pt) const;

        void         GotFocus() override;
        void         LostFocus() override;
        void         Paint(Draw& w) override;
        void         LeftDown(Point pt, dword keyflags) override;
        void         LeftUp(Point pt, dword keyflags) override;
        void         LeftDrag(Point pt, dword keyflags) override;
        void         MiddleDown(Point pt, dword keyflags) override;
        void         RightDown(Point pt, dword keyflags) override;
        void         MouseEnter(Point pt, dword keyflags) override;
        void         MouseLeave() override;
        void         DragAndDrop(Point pt, PasteClip& d) override;
        void         DragRepeat(Point pt) override;
        void         CancelMode() override;
        void         DragLeave() override;

        Ptr<Terminal> ctrl;
        Image         img;
        int           quickid;

    private:
        bool          dnd:1;
        bool          pressed:1;
    };

    enum TimerId
    {
        TIMEID_SYNC = Ctrl::TIMEID_COUNT,
        TIMEID_BLINK,
        TIMEID_PREVIEW,
        TIMEID_SWAP,
        TIMEID_COUNT
    };

    struct NavGrid {
        Size  cell;
        Size  grid;
        Point margins;
        Point offset;
        int   labelgap;
        int   labelcy;
        int   totalh;
    };

    struct SlideItem {
        Ptr<Item> item;
        Rect      from;
        Rect      to;
    };

    void          TrimItems(int cnt);
    void          SyncItems();
    void          RunScheduledSync();
    void          ScrollToItem(const Rect& r);
    Vector<WString> GetSearchTokens() const;
    bool          MatchesQuery(const Item& item, const Vector<WString>& tokens, bool *alert = nullptr) const;
    Vector<int>   GetVisibleIds() const;
    NavGrid       ComputeGridMetrics(const Vector<int>& vis, Size viewsize) const;
    bool          IsItemOnScreen(const Item& m) const;
    bool          CaptureItem(Item& m, bool force);
    void          CaptureVisible(bool force);
    void          OnBlink();
    void          OnPreviewTick();
    void          SyncPreviewTimer();
    void          StopTimers();
    void          SetQuickJumpHot(bool on);
    int           FindItemId(const Item& item) const;
    bool          ComputeDrop(Point pt, bool swap, int& over, bool& after, int& dst) const;
    bool          MoveFocus(int key);
    bool          JumpToVisible(int pos);
    int           GetSwapCursor(Vector<int>& vis);
    Image         MakeDragSample(int id);
    void          StartItemDrag(Item& item);
    void          HandleDragOver(Point pt, PasteClip& d);
    void          RefreshDropCue(int prevover, int prevdst);
    void          ClearDropCue();
    void          ResetDrag();
    void          StartReorder(int src, int dst, bool swap);
    void          StepSwap();
    void          FinishSwap();
    void          CancelSwap();
    void          DrawItemLabel(Draw& w, const Item& m, const Terminal *active, int total) const;
    void          DrawEmptyState(Draw& w, const Size& sz) const;

    Bobcat&       ctx;
    VScrollBar    sb;
    bool          swapanim:1;
    bool          animswap:1;
    bool          alertonly:1;
    bool          sorturgent:1;
    bool          quickhot:1;
    bool          dragswap:1;
    bool          syncing:1;
    bool          dragafter;
    int           gridcols;
    int           animinterval;
    int           previewcursor;
    int           dragid;
    int           dragover;
    int           dragdst;
    int           animsrc;
    int           animdst;
    int           swapstart;
    Ptr<Terminal> dragctrl;
    Array<SlideItem> animslides;
    FrameLeft<DisplayCtrl>  icon;
    FrameRight<DisplayCtrl> status;
    FrameTop<WithNavigatorLayout<ParentCtrl>> bar;
    Array<Item>   items;
    Ptr<Terminal> lastactive;
};

#endif