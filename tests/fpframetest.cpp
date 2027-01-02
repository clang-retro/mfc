// fpframetest.cpp - the Feature Pack's frames: a CFrameWndEx with a menu
// bar, a toolbar, a status bar and docking panes (docked, tabbed, floating
// and auto-hidden), the panes' commands, and a CMDIFrameWndEx with MDI tabs
// over CMDIChildWndEx windows.
#include <afxwinappex.h>
#include <afxcontrolbars.h>
#include "fpframetest.h"
#include "testutil.h"

static int g_nNewCommands, g_nOpenCommands;

static const UINT kIndicators[] = {ID_SEPARATOR, ID_INDICATOR_CAPS};

// A pane with an edit control in it.
class CEditPane : public CDockablePane {
public:
  CEdit m_wndEdit;
  int m_nSizes;
  CEditPane() : m_nSizes(0) {}

protected:
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CDockablePane::OnCreate(lpCreateStruct) == -1) return -1;
    if (!m_wndEdit.Create(WS_CHILD | WS_VISIBLE | ES_MULTILINE, CRect(0, 0, 10, 10), this, 1)) return -1;
    return 0;
  }
  afx_msg void OnSize(UINT nType, int cx, int cy) {
    CDockablePane::OnSize(nType, cx, cy);
    m_nSizes++;
    if (m_wndEdit.GetSafeHwnd() != NULL) m_wndEdit.MoveWindow(0, 0, cx, cy);
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CEditPane, CDockablePane)
ON_WM_CREATE()
ON_WM_SIZE()
END_MESSAGE_MAP()

// ---------------------------------------------------------------------
// The SDI frame, made the way AppWizard's code makes it.

class CMainFrame : public CFrameWndEx {
public:
  CMFCMenuBar m_wndMenuBar;
  CMFCToolBar m_wndToolBar;
  CMFCStatusBar m_wndStatusBar;
  CEditPane m_wndFiles, m_wndProps, m_wndOutput;

protected:
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
    if (!m_wndMenuBar.Create(this)) return -1;
    m_wndMenuBar.SetPaneStyle(m_wndMenuBar.GetPaneStyle() | CBRS_SIZE_DYNAMIC | CBRS_TOOLTIPS | CBRS_FLYBY);
    CMFCPopupMenu::SetForceMenuFocus(FALSE);
    if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT,
                               WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY |
                                   CBRS_SIZE_DYNAMIC) ||
        !m_wndToolBar.LoadToolBar(IDR_MAINFRAME))
      return -1;
    m_wndToolBar.SetWindowText(_T("Standard"));
    m_wndToolBar.EnableCustomizeButton(TRUE, ID_VIEW_CUSTOMIZE, _T("Customize..."));
    if (!m_wndStatusBar.Create(this)) return -1;
    m_wndStatusBar.SetIndicators(kIndicators, sizeof(kIndicators) / sizeof(UINT));

    m_wndMenuBar.EnableDocking(CBRS_ALIGN_ANY);
    m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
    EnableDocking(CBRS_ALIGN_ANY);
    DockPane(&m_wndMenuBar);
    DockPane(&m_wndToolBar);
    EnableAutoHidePanes(CBRS_ALIGN_ANY);

    DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_FLOAT_MULTI;
    if (!m_wndFiles.Create(_T("Files"), this, CRect(0, 0, 160, 200), TRUE, ID_PANE_FILES, dwStyle | CBRS_LEFT) ||
        !m_wndProps.Create(_T("Properties"), this, CRect(0, 0, 160, 200), TRUE, ID_PANE_PROPS,
                           dwStyle | CBRS_RIGHT) ||
        !m_wndOutput.Create(_T("Output"), this, CRect(0, 0, 100, 90), TRUE, ID_PANE_OUTPUT,
                            dwStyle | CBRS_BOTTOM))
      return -1;
    m_wndFiles.EnableDocking(CBRS_ALIGN_ANY);
    m_wndProps.EnableDocking(CBRS_ALIGN_ANY);
    m_wndOutput.EnableDocking(CBRS_ALIGN_ANY);
    DockPane(&m_wndFiles);
    DockPane(&m_wndProps);
    DockPane(&m_wndOutput);
    EnablePaneMenu(TRUE, ID_VIEW_CUSTOMIZE, _T("Customize..."), ID_VIEW_TOOLBAR);
    return 0;
  }
  afx_msg void OnFileNew() { g_nNewCommands++; }
  afx_msg void OnFileOpen() { g_nOpenCommands++; }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWndEx)
ON_WM_CREATE()
ON_COMMAND(ID_FILE_NEW, OnFileNew)
ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
END_MESSAGE_MAP()

static CRect WindowRectIn(CWnd* pWnd, CWnd* pFrame) {
  CRect rect;
  pWnd->GetWindowRect(rect);
  pFrame->ScreenToClient(rect);
  return rect;
}

static void Click(CWnd* pWnd, CPoint pt) {
  pWnd->SendMessage(WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
  pWnd->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pWnd->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
}

static void TestSDI() {
  TestLog("SDI frame...");
  g_nNewCommands = g_nOpenCommands = 0;
  CMainFrame* pFrame = new CMainFrame;
  if (!pFrame->LoadFrame(IDR_MAINFRAME, WS_OVERLAPPEDWINDOW)) {
    TestLog("LoadFrame failed");
    g_nFailures++;
    return;
  }
  AfxGetApp()->m_pMainWnd = pFrame;
  pFrame->SetWindowPos(NULL, 0, 0, 720, 480, SWP_NOZORDER | SWP_NOACTIVATE);
  pFrame->ShowWindow(SW_SHOW);
  pFrame->UpdateWindow();
  pFrame->RecalcLayout();
  TestPump();

  // The menu bar holds the menu instead of the window.
  CHECK(::GetMenu(pFrame->m_hWnd) == NULL);
  CHECK(pFrame->m_wndMenuBar.GetCount() == 3);
  CHECK(pFrame->m_wndMenuBar.GetHMenu() != NULL);
  CMFCToolBarMenuButton* pView = DYNAMIC_DOWNCAST(CMFCToolBarMenuButton, pFrame->m_wndMenuBar.GetButton(1));
  CHECK(pView != NULL && pView->m_strText == _T("&View"));
  CHECK(pView != NULL && ::GetMenuItemCount(pView->GetMenu()) == 3);

  // The toolbar's buttons and separators; the status bar's panes.
  CHECK(pFrame->m_wndToolBar.GetCount() >= 8);
  CHECK(pFrame->m_wndToolBar.CommandToIndex(ID_FILE_OPEN) == 1);
  CHECK(pFrame->m_wndToolBar.CommandToIndex(ID_EDIT_PASTE) == 6);
  CHECK(pFrame->m_wndStatusBar.GetCount() == 2);
  CHECK(CMFCToolBar::GetImages()->GetCount() >= 6);

  // The layout: menu bar, then toolbar, at the top; status bar at the
  // bottom; files on the left, properties on the right, output above the
  // status bar.
  CRect rcClient;
  pFrame->GetClientRect(rcClient);
  CRect rcMenu = WindowRectIn(&pFrame->m_wndMenuBar, pFrame);
  CRect rcTool = WindowRectIn(&pFrame->m_wndToolBar, pFrame);
  CRect rcStatus = WindowRectIn(&pFrame->m_wndStatusBar, pFrame);
  CRect rcFiles = WindowRectIn(&pFrame->m_wndFiles, pFrame);
  CRect rcProps = WindowRectIn(&pFrame->m_wndProps, pFrame);
  CRect rcOutput = WindowRectIn(&pFrame->m_wndOutput, pFrame);
  TestLog("menu %d,%d-%d,%d tool %d,%d-%d,%d status %d,%d-%d,%d", rcMenu.left, rcMenu.top, rcMenu.right,
          rcMenu.bottom, rcTool.left, rcTool.top, rcTool.right, rcTool.bottom, rcStatus.left, rcStatus.top,
          rcStatus.right, rcStatus.bottom);
  TestLog("files %d,%d-%d,%d props %d,%d-%d,%d output %d,%d-%d,%d", rcFiles.left, rcFiles.top, rcFiles.right,
          rcFiles.bottom, rcProps.left, rcProps.top, rcProps.right, rcProps.bottom, rcOutput.left, rcOutput.top,
          rcOutput.right, rcOutput.bottom);
  CHECK(rcMenu.top == 0 && rcMenu.left == 0 && rcMenu.right == rcClient.right);
  CHECK(rcTool.top >= rcMenu.bottom);
  CHECK(rcStatus.bottom == rcClient.bottom);
  CHECK(rcFiles.left == 0 && rcFiles.top >= rcTool.bottom && rcFiles.Width() > 50);
  CHECK(rcProps.right == rcClient.right && rcProps.Width() > 50);
  CHECK(rcOutput.bottom <= rcStatus.top && rcOutput.Height() > 30);
  CRect rcBounds = pFrame->GetDockingManager()->GetClientAreaBounds();
  CHECK(rcBounds.left >= rcFiles.right - 1 && rcBounds.right <= rcProps.left + 1);
  CHECK(pFrame->m_wndFiles.IsDocked() && !pFrame->m_wndFiles.IsFloating());
  CHECK(pFrame->m_wndFiles.m_nSizes > 0);
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpframe-sdi.bmp"));

  // A click on a toolbar button runs its command on the frame.
  CMFCToolBarButton* pOpen = pFrame->m_wndToolBar.GetButton(1);
  CHECK(pOpen != NULL && pOpen->m_nID == ID_FILE_OPEN);
  if (pOpen != NULL) Click(&pFrame->m_wndToolBar, pOpen->Rect().CenterPoint());
  TestPump();
  CHECK(g_nOpenCommands == 1);
  pFrame->SendMessage(WM_COMMAND, ID_FILE_NEW);
  CHECK(g_nNewCommands == 1);

  // The View menu's commands show and hide the bars and the panes.
  CHECK(pFrame->m_wndToolBar.IsVisible());
  pFrame->SendMessage(WM_COMMAND, ID_VIEW_TOOLBAR);
  CHECK(!pFrame->m_wndToolBar.IsVisible());
  pFrame->SendMessage(WM_COMMAND, ID_VIEW_TOOLBAR);
  CHECK(pFrame->m_wndToolBar.IsVisible());
  pFrame->SendMessage(WM_COMMAND, ID_VIEW_STATUS_BAR);
  CHECK(!pFrame->m_wndStatusBar.IsVisible());
  pFrame->SendMessage(WM_COMMAND, ID_VIEW_STATUS_BAR);
  CHECK(pFrame->m_wndStatusBar.IsVisible());
  pFrame->SendMessage(WM_COMMAND, ID_PANE_FILES);
  CHECK(!pFrame->m_wndFiles.IsVisible());
  pFrame->RecalcLayout();
  CHECK(pFrame->GetDockingManager()->GetClientAreaBounds().left < rcBounds.left);
  pFrame->SendMessage(WM_COMMAND, ID_PANE_FILES);
  CHECK(pFrame->m_wndFiles.IsVisible());
  CHECK(pFrame->GetPane(ID_PANE_PROPS) == &pFrame->m_wndProps);

  // The status bar's panes.
  CHECK(pFrame->m_wndStatusBar.SetPaneText(0, _T("Working")));
  CHECK(pFrame->m_wndStatusBar.GetPaneText(0) == _T("Working"));
  pFrame->m_wndStatusBar.SetWindowText(_T("Ready"));
  CHECK(pFrame->m_wndStatusBar.GetPaneText(0) == _T("Ready"));

  // Properties on a tab beside Files.
  TestLog("tabs...");
  CTabbedPane* pTabbed = NULL;
  CDockablePane* pTabResult =
      pFrame->m_wndProps.AttachToTabWnd(&pFrame->m_wndFiles, DM_SHOW, TRUE, (CDockablePane**)&pTabbed);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(pTabResult != NULL);
  CTabbedPane* pParentTab = pFrame->m_wndFiles.GetParentTabbedPane();
  CHECK(pParentTab != NULL && pParentTab == pFrame->m_wndProps.GetParentTabbedPane());
  if (pParentTab != NULL) {
    CHECK(pParentTab->GetTabsNum() == 2);
    CHECK(pParentTab->IsDocked());
    CRect rcTab = WindowRectIn(pParentTab, pFrame);
    CHECK(rcTab.left == 0 && rcTab.Width() > 50);
  }
  CHECK(pFrame->m_wndProps.IsVisible());
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpframe-tabs.bmp"));
  // Back on its own on the right; the tabbed pane with one left goes away.
  pFrame->m_wndProps.DockToFrameWindow(CBRS_ALIGN_RIGHT);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(pFrame->m_wndProps.GetParentTabbedPane() == NULL);
  CHECK(pFrame->m_wndFiles.GetParentTabbedPane() == NULL);
  CHECK(pFrame->m_wndProps.IsDocked() && pFrame->m_wndFiles.IsDocked());
  CRect rcProps2 = WindowRectIn(&pFrame->m_wndProps, pFrame);
  CHECK(rcProps2.right == rcClient.right);

  // Output floats in a mini frame, and docks again.
  TestLog("floating...");
  CHECK(pFrame->m_wndOutput.FloatPane(CRect(100, 100, 400, 260)));
  TestPump();
  CHECK(pFrame->m_wndOutput.IsFloating() && !pFrame->m_wndOutput.IsDocked());
  CWnd* pMini = pFrame->m_wndOutput.GetParent();
  CHECK(pMini != NULL && pMini->IsKindOf(RUNTIME_CLASS(CPaneFrameWnd)));
  CHECK(pFrame->m_wndOutput.IsVisible());
  pFrame->RecalcLayout();
  CHECK(pFrame->GetDockingManager()->GetClientAreaBounds().bottom > rcBounds.bottom);
  pFrame->m_wndOutput.DockToFrameWindow(CBRS_ALIGN_BOTTOM);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(pFrame->m_wndOutput.IsDocked() && !pFrame->m_wndOutput.IsFloating());
  CHECK(pFrame->m_wndOutput.GetParent() == pFrame);

  // Output auto-hidden on the bottom edge, slid out and back.
  TestLog("auto-hide...");
  pFrame->m_wndOutput.SetAutoHideMode(TRUE, CBRS_ALIGN_BOTTOM);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(pFrame->m_wndOutput.IsAutoHideMode());
  CMFCAutoHideBar* pAutoBar = pFrame->m_wndOutput.GetAutoHideToolBar();
  CHECK(pAutoBar != NULL && pAutoBar->IsWindowVisible());
  CHECK(!pFrame->m_wndOutput.IsSlidOut());
  pFrame->m_wndOutput.Slide(TRUE, FALSE);
  CHECK(pFrame->m_wndOutput.IsSlidOut() && pFrame->m_wndOutput.IsWindowVisible());
  CRect rcSlid = WindowRectIn(&pFrame->m_wndOutput, pFrame);
  CHECK(rcSlid.Height() > 30 && rcSlid.bottom <= WindowRectIn(pAutoBar, pFrame).top + 1);
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpframe-autohide.bmp"));
  pFrame->m_wndOutput.Slide(FALSE, FALSE);
  CHECK(!pFrame->m_wndOutput.IsSlidOut() && !pFrame->m_wndOutput.IsWindowVisible());

  // The mouse over the button lights it and, after a delay, slides the
  // pane out; the mouse elsewhere slides it back.
  CMFCAutoHideButton* pButton = pAutoBar->ButtonFromAutoHideWindow(&pFrame->m_wndOutput);
  CHECK(pButton != NULL && pAutoBar->GetVisibleCount() == 1 && pAutoBar->GetFirstAHWindow() == &pFrame->m_wndOutput);
  if (pButton != NULL) {
    CPoint ptButton = pButton->GetRect().CenterPoint();
    CPoint ptScreen = ptButton;
    pAutoBar->ClientToScreen(&ptScreen);
    // A real move, so that the bar also hears when the mouse leaves.
    ::SetCursorPos(ptScreen.x, ptScreen.y);
    ::mouse_event(MOUSEEVENTF_MOVE, 0, 0, 0, 0);
    TestPump();
    CHECK(pButton->IsHighlighted() && pAutoBar->m_pHighlightedButton == pButton);
    for (int i = 0; i < 40 && !pFrame->m_wndOutput.IsSlidOut(); i++) {
      ::Sleep(50);
      TestPump();
    }
    CHECK(pFrame->m_wndOutput.IsSlidOut() && pButton->IsActive());
    CRect rcView = pFrame->GetDockingManager()->GetClientAreaBounds();
    CPoint ptAway(rcView.left + 10, rcView.top + 10);
    pFrame->ClientToScreen(&ptAway);
    ::SetCursorPos(ptAway.x, ptAway.y);
    ::mouse_event(MOUSEEVENTF_MOVE, 0, 0, 0, 0);
    // Windows tells that the mouse left from a timer: wait for it.
    for (int i = 0; i < 40 && pButton->IsHighlighted(); i++) {
      ::Sleep(50);
      TestPump();
    }
    CHECK(!pButton->IsHighlighted());
    for (int i = 0; i < 40 && pFrame->m_wndOutput.IsSlidOut(); i++) {
      ::Sleep(50);
      TestPump();
    }
    CHECK(!pFrame->m_wndOutput.IsSlidOut());
  }
  pFrame->m_wndOutput.SetAutoHideMode(FALSE, CBRS_ALIGN_BOTTOM);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(!pFrame->m_wndOutput.IsAutoHideMode() && pFrame->m_wndOutput.IsDocked());
  CHECK(pFrame->m_wndOutput.IsWindowVisible());

  pFrame->DestroyWindow();
  AfxGetApp()->m_pMainWnd = NULL;
  TestPump();
}

// ---------------------------------------------------------------------
// The MDI frame with tabs.

class CMDIMainFrame : public CMDIFrameWndEx {
public:
  CMDIMainFrame(BOOL bTabs = TRUE) : m_bTabs(bTabs) {}
  CMFCMenuBar m_wndMenuBar;
  CMFCToolBar m_wndToolBar;
  BOOL m_bTabs;
  // The popup menus the frame opened, in order.
  CArray<HMENU, HMENU> m_arOpened;
  CArray<int, int> m_arItemCounts;
  // At each wait of an open menu: the items that the deepest menu shows,
  // and whether it hides commands.
  CArray<int, int> m_arShown;
  CArray<BOOL, BOOL> m_arHides;
  int m_nZoomIn = 0, m_nZoomOut = 0;
  LPCTSTR m_lpszMenuBitmap = NULL;  // saved at the next WM_NULL step

  // The messages to post, one each time an open menu waits for input.
  // With none left, Escape closes the menu.
  struct ScriptStep {
    HWND hWnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
  };
  CArray<ScriptStep, const ScriptStep&> m_script;
  int m_iStep = 0;
  HWND m_hWndEscape = NULL;
  void Script(CWnd* pWnd, UINT message, WPARAM wParam, LPARAM lParam = 0) {
    ScriptStep step = {pWnd->m_hWnd, message, wParam, lParam};
    m_script.Add(step);
    m_hWndEscape = pWnd->m_hWnd;
  }
  void ClearScript() {
    m_script.RemoveAll();
    m_iStep = 0;
    m_arOpened.RemoveAll();
    m_arItemCounts.RemoveAll();
    m_arShown.RemoveAll();
    m_arHides.RemoveAll();
  }
  // A step that the menu takes at the center of item iItem of the deepest
  // open menu.
  void ScriptItem(UINT message, int iItem) {
    ScriptStep step = {NULL, message, 0, (LPARAM)iItem};
    m_script.Add(step);
  }

protected:
  afx_msg void OnEnterIdle(UINT nWhy, CWnd* pWho) {
    CMDIFrameWndEx::OnEnterIdle(nWhy, pWho);
    if (nWhy != MSGF_MENU) return;
    CMFCPopupMenu* pMenu = CMFCPopupMenu::GetActiveMenu();
    while (pMenu != NULL && pMenu->GetActiveSubMenu() != NULL) pMenu = pMenu->GetActiveSubMenu();
    if (pMenu != NULL) {
      int nShown = 0;
      for (int i = 0; i < pMenu->GetMenuItemCount(); i++) {
        CMFCToolBarButton* p = pMenu->GetMenuBar()->GetButton(i);
        if (!p->IsHidden() && !p->IsSeparator() && !p->IsKindOf(RUNTIME_CLASS(CMFCShowAllButton))) nShown++;
      }
      m_arShown.Add(nShown);
      m_arHides.Add(pMenu->GetMenuBar()->HasHiddenCommands());
    }
    if (m_iStep < m_script.GetSize()) {
      const ScriptStep& step = m_script[m_iStep++];
      if (step.hWnd == NULL && step.message == WM_NULL) {
        // A picture of the screen with the open menus.
        if (m_lpszMenuBitmap != NULL) TestSaveWindowBitmap(::GetDesktopWindow(), m_lpszMenuBitmap);
        m_lpszMenuBitmap = NULL;
        ::PostMessage(m_hWnd, WM_NULL, 0, 0);
      } else if (step.hWnd == NULL && pMenu != NULL) {
        CMFCToolBarButton* p = pMenu->GetMenuBar()->GetButton((int)step.lParam);
        CPoint pt = p != NULL ? p->Rect().CenterPoint() : CPoint(0, 0);
        ::PostMessage(pMenu->GetMenuBar()->m_hWnd, step.message, step.wParam, MAKELPARAM(pt.x, pt.y));
      } else {
        ::PostMessage(step.hWnd, step.message, step.wParam, step.lParam);
      }
    } else if (m_hWndEscape != NULL) {
      ::PostMessage(m_hWndEscape, WM_KEYDOWN, VK_ESCAPE, 0);
    }
  }
  afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu) {
    m_arOpened.Add(pPopupMenu->GetSafeHmenu());
    m_arItemCounts.Add(pPopupMenu->GetMenuItemCount());
    CMDIFrameWndEx::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
  }
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CMDIFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
    if (!m_bTabs) return _CreateBars();
    CMDITabInfo mdiTabParams;
    mdiTabParams.m_style = CMFCTabCtrl::STYLE_3D_ONENOTE;
    mdiTabParams.m_bActiveTabCloseButton = TRUE;
    mdiTabParams.m_bTabIcons = FALSE;
    mdiTabParams.m_bAutoColor = TRUE;
    mdiTabParams.m_bDocumentMenu = TRUE;
    EnableMDITabbedGroups(TRUE, mdiTabParams);
    return _CreateBars();
  }
  afx_msg void OnZoomIn() { m_nZoomIn++; }
  afx_msg void OnZoomOut() { m_nZoomOut++; }
  int _CreateBars() {
    if (!m_wndMenuBar.Create(this)) return -1;
    if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER) ||
        !m_wndToolBar.LoadToolBar(IDR_MAINFRAME))
      return -1;
    m_wndMenuBar.EnableDocking(CBRS_ALIGN_ANY);
    m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
    EnableDocking(CBRS_ALIGN_ANY);
    DockPane(&m_wndMenuBar);
    DockPane(&m_wndToolBar);
    return 0;
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CMDIMainFrame, CMDIFrameWndEx)
ON_WM_CREATE()
ON_COMMAND(ID_VIEW_ZOOM_IN, OnZoomIn)
ON_COMMAND(ID_VIEW_ZOOM_OUT, OnZoomOut)
ON_WM_INITMENUPOPUP()
ON_WM_ENTERIDLE()
END_MESSAGE_MAP()

static CMDIChildWndEx* NewChild(CMDIMainFrame* pFrame, LPCTSTR lpszTitle) {
  CMDIChildWndEx* pChild = new CMDIChildWndEx;
  // No view: the class background paints the child.
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, ::LoadCursor(NULL, IDC_ARROW),
                                          (HBRUSH)(COLOR_WINDOW + 1), NULL);
  if (!pChild->Create(lpszClass, lpszTitle, WS_CHILD | WS_VISIBLE | WS_OVERLAPPEDWINDOW, CFrameWnd::rectDefault,
                      pFrame)) {
    TestLog("child Create failed");
    g_nFailures++;
    return NULL;
  }
  pChild->InitialUpdateFrame(NULL, TRUE);
  TestPump();
  return pChild;
}

static void TestMDI() {
  TestLog("MDI frame...");
  CMDIMainFrame* pFrame = new CMDIMainFrame;
  if (!pFrame->LoadFrame(IDR_MAINFRAME, WS_OVERLAPPEDWINDOW)) {
    TestLog("LoadFrame failed");
    g_nFailures++;
    return;
  }
  AfxGetApp()->m_pMainWnd = pFrame;
  pFrame->SetWindowPos(NULL, 0, 0, 720, 480, SWP_NOZORDER | SWP_NOACTIVATE);
  pFrame->ShowWindow(SW_SHOW);
  pFrame->UpdateWindow();
  TestPump();
  CHECK(::GetMenu(pFrame->m_hWnd) == NULL);
  CHECK(pFrame->m_wndMenuBar.GetCount() == 3);
  CHECK(pFrame->AreMDITabs());

  CMDIChildWndEx* pOne = NewChild(pFrame, _T("One"));
  CMDIChildWndEx* pTwo = NewChild(pFrame, _T("Two"));
  if (pOne == NULL || pTwo == NULL) {
    pFrame->DestroyWindow();
    return;
  }
  CHECK(pOne->GetMDIFrameWndEx() == pFrame);
  CMFCTabCtrl& tabs = pFrame->GetMDITabs();
  CHECK(tabs.GetSafeHwnd() != NULL && tabs.IsWindowVisible());
  CHECK(tabs.GetTabsNum() == 2);
  CString strLabel;
  tabs.GetTabLabel(0, strLabel);
  CHECK(strLabel == _T("One"));
  tabs.GetTabLabel(1, strLabel);
  CHECK(strLabel == _T("Two"));
  CHECK(tabs.GetActiveTab() == 1);
  CHECK(pFrame->MDIGetActive() == pTwo);
  CHECK(pTwo->IsZoomed());
  // The MDI client sits below the tabs.
  CRect rcTabs = WindowRectIn(&tabs, pFrame);
  CRect rcClient;
  ::GetWindowRect(pFrame->m_hWndMDIClient, rcClient);
  pFrame->ScreenToClient(rcClient);
  TestLog("tabs %d,%d-%d,%d client %d,%d-%d,%d", rcTabs.left, rcTabs.top, rcTabs.right, rcTabs.bottom,
          rcClient.left, rcClient.top, rcClient.right, rcClient.bottom);
  CHECK(rcTabs.bottom <= rcClient.top + 1);
  CHECK(rcTabs.top >= WindowRectIn(&pFrame->m_wndToolBar, pFrame).bottom);
  pFrame->RedrawWindow(NULL, NULL, RDW_ALLCHILDREN | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE | RDW_FRAME);
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpframe-mdi.bmp"));

  // A tab picks its child; a new title shows on the tab.
  tabs.SetActiveTab(0);
  TestPump();
  CHECK(pFrame->MDIGetActive() == pOne);
  pFrame->MDIActivate(pTwo);
  TestPump();
  CHECK(tabs.GetActiveTab() == 1);
  pOne->SetWindowText(_T("Renamed"));
  TestPump();
  tabs.GetTabLabel(0, strLabel);
  CHECK(strLabel == _T("Renamed"));

  // A closed child takes its tab with it.
  pTwo->MDIDestroy();
  TestPump();
  CHECK(tabs.GetTabsNum() == 1);
  CHECK(pFrame->MDIGetActive() == pOne);
  pOne->MDIDestroy();
  TestPump();
  CHECK(tabs.GetTabsNum() == 0);

  pFrame->DestroyWindow();
  AfxGetApp()->m_pMainWnd = NULL;
  TestPump();
}


// Presses Escape in a menu that the test could not close another way.
static HWND g_hWndEscape = NULL;
static void CALLBACK EscapeTimer(HWND, UINT, UINT_PTR nID, DWORD) {
  ::KillTimer(NULL, nID);
  TestLog("the menu stayed open");
  ::PostMessage(g_hWndEscape, WM_KEYDOWN, VK_ESCAPE, 0);
}

// Returns the index of the menu bar item that opens hMenu, or -1.
static int ItemOfMenu(CMFCMenuBar& bar, HMENU hMenu) {
  for (int i = 0; i < bar.GetCount(); i++) {
    CMFCToolBarMenuButton* p = DYNAMIC_DOWNCAST(CMFCToolBarMenuButton, bar.GetButton(i));
    if (p != NULL && p->GetMenu() == hMenu) return i;
  }
  return -1;
}

static void TestMenuBarTracking() {
  TestLog("menu bar tracking and the maximized child...");
  // The main frame closed before posted WM_QUIT; a menu would end at once.
  MSG msgQuit;
  while (::PeekMessage(&msgQuit, NULL, WM_QUIT, WM_QUIT, PM_REMOVE)) {
  }
  CMDIMainFrame* pFrame = new CMDIMainFrame(FALSE);
  if (!pFrame->LoadFrame(IDR_MAINFRAME, WS_OVERLAPPEDWINDOW)) {
    TestLog("LoadFrame failed");
    g_nFailures++;
    return;
  }
  AfxGetApp()->m_pMainWnd = pFrame;
  pFrame->SetWindowPos(NULL, 0, 0, 720, 480, SWP_NOZORDER | SWP_NOACTIVATE);
  pFrame->ShowWindow(SW_SHOW);
  pFrame->UpdateWindow();
  TestPump();
  CMFCMenuBar& bar = pFrame->m_wndMenuBar;
  CHECK(bar.GetCount() == 3);

  // Right and Left move the open menu along the bar, and wrap at the ends.
  pFrame->ClearScript();
  pFrame->Script(&bar, WM_KEYDOWN, VK_RIGHT);
  pFrame->Script(&bar, WM_KEYDOWN, VK_RIGHT);
  pFrame->Script(&bar, WM_KEYDOWN, VK_RIGHT);
  pFrame->Script(&bar, WM_KEYDOWN, VK_LEFT);
  bar.OpenItem(0);
  TestPump();
  CHECK(pFrame->m_arOpened.GetSize() == 5);
  if (pFrame->m_arOpened.GetSize() == 5) {
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[0]) == 0);
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[1]) == 1);
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[2]) == 2);
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[3]) == 0);
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[4]) == 2);
  }

  // Right on an item with a submenu opens the submenu; Right in the
  // submenu moves on along the bar.
  pFrame->ClearScript();
  pFrame->Script(&bar, WM_KEYDOWN, VK_UP);
  pFrame->Script(&bar, WM_KEYDOWN, VK_RIGHT);
  pFrame->Script(&bar, WM_KEYDOWN, VK_RIGHT);
  bar.OpenItem(1);
  TestPump();
  CHECK(pFrame->m_arOpened.GetSize() == 3);
  if (pFrame->m_arOpened.GetSize() == 3) {
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[0]) == 1);
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[1]) == -1);
    CHECK(ItemOfMenu(bar, pFrame->m_arOpened[2]) == 2);
  }

  // The mouse over another item opens that item's menu.
  pFrame->ClearScript();
  CPoint pt = bar.GetButton(2)->Rect().CenterPoint();
  pFrame->Script(&bar, WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
  bar.OpenItem(0);
  TestPump();
  CHECK(pFrame->m_arOpened.GetSize() == 2);
  if (pFrame->m_arOpened.GetSize() == 2) CHECK(ItemOfMenu(bar, pFrame->m_arOpened[1]) == 2);

  // The keys: Down to Zoom, Right opens its submenu with In selected, and
  // Enter runs In.
  pFrame->ClearScript();
  pFrame->Script(&bar, WM_KEYDOWN, VK_DOWN);
  pFrame->Script(&bar, WM_KEYDOWN, VK_DOWN);
  pFrame->Script(&bar, WM_KEYDOWN, VK_DOWN);
  pFrame->Script(&bar, WM_KEYDOWN, VK_RIGHT);
  pFrame->Script(&bar, WM_KEYDOWN, VK_RETURN);
  bar.OpenItem(1);
  TestPump();
  TestLog("zoom in %d, out %d", pFrame->m_nZoomIn, pFrame->m_nZoomOut);
  CHECK(pFrame->m_nZoomIn == 1 && pFrame->m_nZoomOut == 0);
  // The underlined letters: Z opens Zoom, O runs Out.
  pFrame->ClearScript();
  pFrame->Script(&bar, WM_CHAR, _T('z'));
  pFrame->Script(&bar, WM_CHAR, _T('o'));
  bar.OpenItem(1);
  TestPump();
  CHECK(pFrame->m_nZoomIn == 1 && pFrame->m_nZoomOut == 1);
  // The mouse: over Zoom its submenu opens; a click on Out runs it.
  pFrame->ClearScript();
  pFrame->ScriptItem(WM_MOUSEMOVE, 2);
  pFrame->ScriptItem(WM_MOUSEMOVE, 1);
  pFrame->ScriptItem(WM_LBUTTONUP, 1);
  pFrame->m_lpszMenuBitmap = NULL;
  bar.OpenItem(1);
  TestPump();
  CHECK(pFrame->m_nZoomOut == 2);
  CHECK(pFrame->m_arShown.GetSize() >= 3 && pFrame->m_arShown[1] == 2);
  // A picture of the View menu with its Zoom submenu open.
  pFrame->ClearScript();
  pFrame->ScriptItem(WM_MOUSEMOVE, 2);
  pFrame->ScriptItem(WM_MOUSEMOVE, 0);
  pFrame->m_lpszMenuBitmap = _T("fpframe-menu-submenu.bmp");
  pFrame->ScriptItem(WM_NULL, 0);
  bar.OpenItem(1);
  TestPump();
  CHECK(CMFCPopupMenu::GetActiveMenu() == NULL);

  // A context menu returns the command picked, and runs no command.
  {
    pFrame->ClearScript();
    pFrame->Script(&bar, WM_KEYDOWN, VK_DOWN);
    pFrame->Script(&bar, WM_KEYDOWN, VK_RETURN);
    CMenu menuContext;
    menuContext.CreatePopupMenu();
    menuContext.AppendMenu(MF_STRING, ID_VIEW_ZOOM_IN, _T("Zoom &In"));
    menuContext.AppendMenu(MF_STRING, ID_VIEW_ZOOM_OUT, _T("Zoom &Out"));
    CContextMenuManager manager;
    int nOldIn = pFrame->m_nZoomIn;
    UINT nCmd = manager.TrackPopupMenu(menuContext.GetSafeHmenu(), 100, 100, pFrame);
    TestLog("context menu command %u", nCmd);
    CHECK(nCmd == ID_VIEW_ZOOM_IN && pFrame->m_nZoomIn == nOldIn);
  }

  // Customize mode: a menu stays open, takes a dragged command, and gives
  // the change to its menu bar item.
  CMFCToolBar::SetCustomizeMode(TRUE);
  bar.OpenItem(0);
  TestPump();
  CMFCPopupMenu* pMenu = CMFCPopupMenu::GetActiveMenu();
  CHECK(pMenu != NULL && pMenu->IsCustomizePane());
  if (pMenu != NULL) {
    CHECK(pMenu->GetMenuItemCount() == 2);
    CRect rectItem = pMenu->GetMenuBar()->GetButton(1)->Rect();
    CPoint ptDrop(rectItem.CenterPoint().x, rectItem.top + 2);
    pMenu->GetMenuBar()->ClientToScreen(&ptDrop);
    CMFCToolBar& tools = pFrame->m_wndToolBar;
    CPoint ptStart = tools.GetButton(0)->Rect().CenterPoint();
    CPoint ptEnd = ptDrop;
    tools.ScreenToClient(&ptEnd);
    tools.PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptStart.x, ptStart.y));
    tools.PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptEnd.x, ptEnd.y));
    tools.PostMessage(WM_LBUTTONUP, 0, MAKELPARAM(ptEnd.x, ptEnd.y));
    CMFCToolBarButton button(ID_VIEW_ZOOM_IN, -1, _T("Zoom &In"));
    CHECK(CMFCToolBar::DragButton(&tools, button, NULL, -1));
    TestPump();
    CMFCToolBarMenuButton* pFile = DYNAMIC_DOWNCAST(CMFCToolBarMenuButton, bar.GetButton(0));
    HMENU hFile = pFile != NULL ? pFile->GetMenu() : NULL;
    TestLog("edited: %d menu items, %d in File", pMenu->GetMenuItemCount(), hFile ? ::GetMenuItemCount(hFile) : -1);
    CHECK(pMenu->GetMenuItemCount() == 3 && hFile != NULL && ::GetMenuItemCount(hFile) == 3);
    if (hFile != NULL) CHECK(::GetMenuItemID(hFile, 1) == ID_VIEW_ZOOM_IN);
    TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpframe-menu-customize.bmp"));
    // Dragged off the menu, the item goes.
    CMFCPopupMenuBar* pMenuBar = pMenu->GetMenuBar();
    CPoint ptItem = pMenuBar->GetButton(1)->Rect().CenterPoint();
    CPoint ptAway(ptItem.x + 300, ptItem.y + 200);
    pMenuBar->PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptItem.x, ptItem.y));
    pMenuBar->PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptAway.x, ptAway.y));
    pMenuBar->PostMessage(WM_LBUTTONUP, 0, MAKELPARAM(ptAway.x, ptAway.y));
    CHECK(CMFCToolBar::DragButton(pMenuBar, *pMenuBar->GetButton(1), pMenuBar, 1));
    TestPump();
    hFile = pFile != NULL ? pFile->GetMenu() : NULL;
    CHECK(pMenu->GetMenuItemCount() == 2 && hFile != NULL && ::GetMenuItemCount(hFile) == 2);
    // A command dragged over another item of the menu bar opens its menu.
    CPoint ptView = bar.GetButton(1)->Rect().CenterPoint();
    bar.ClientToScreen(&ptView);
    tools.ScreenToClient(&ptView);
    tools.PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptStart.x, ptStart.y));
    tools.PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptView.x, ptView.y));
    tools.PostMessage(WM_KEYDOWN, VK_ESCAPE, 0);
    CHECK(!CMFCToolBar::DragButton(&tools, button, NULL, -1));
    pMenu = CMFCPopupMenu::GetActiveMenu();
    CHECK(pMenu != NULL && pMenu->GetParentButton() == bar.GetButton(1));
  }
  CMFCToolBar::SetCustomizeMode(FALSE);
  TestPump();
  CHECK(CMFCPopupMenu::GetActiveMenu() == NULL);

  // The usage counts, kept in an archive and read back.
  CMFCToolBar::ResetAllUsageCounts();
  CHECK(!CMFCToolBar::m_UsageCount.HasEnoughInformation());
  CHECK(CMFCCmdUsageCount::SetOptions(5, 20));
  for (int i = 0; i < 9; i++) CMFCToolBar::AddCommandUsage(ID_FILE_NEW);
  CMFCToolBar::AddCommandUsage(ID_VIEW_TOOLBAR);
  CMFCToolBar::AddCommandUsage(SC_CLOSE);  // not counted
  CHECK(CMFCToolBar::m_UsageCount.GetCount(ID_FILE_NEW) == 9);
  CHECK(CMFCToolBar::m_UsageCount.HasEnoughInformation());
  CHECK(!CMFCToolBar::IsCommandRarelyUsed(ID_FILE_NEW));
  CHECK(CMFCToolBar::IsCommandRarelyUsed(ID_APP_EXIT));
  CHECK(CMFCToolBar::IsCommandRarelyUsed(ID_VIEW_TOOLBAR));
  {
    CMemFile file;
    {
      CArchive ar(&file, CArchive::store);
      CMFCToolBar::m_UsageCount.Serialize(ar);
    }
    file.SeekToBegin();
    CMFCCmdUsageCount copy;
    CArchive ar(&file, CArchive::load);
    copy.Serialize(ar);
    CHECK(copy.GetCount(ID_FILE_NEW) == 9 && copy.GetCount(ID_VIEW_TOOLBAR) == 1 && copy.HasEnoughInformation());
  }
  // The counts and the options go to the registry and come back.
  {
    static const TCHAR kKey[] = _T("Software\\clang-retro\\fpframetest\\");
    BOOL bOldLarge = CMFCToolBar::IsLargeIcons();
    CMFCToolBar::SetLargeIcons(TRUE);
    CHECK(CMFCToolBar::SaveParameters(kKey));
    CMFCToolBar::SetLargeIcons(FALSE);
    for (int i = 0; i < 3; i++) CMFCToolBar::AddCommandUsage(ID_APP_EXIT);
    CHECK(CMFCToolBar::LoadParameters(kKey));
    TestLog("registry: new %u, exit %u, large %d", CMFCToolBar::m_UsageCount.GetCount(ID_FILE_NEW),
            CMFCToolBar::m_UsageCount.GetCount(ID_APP_EXIT), CMFCToolBar::IsLargeIcons());
    CHECK(CMFCToolBar::m_UsageCount.GetCount(ID_FILE_NEW) == 9 && CMFCToolBar::m_UsageCount.GetCount(ID_APP_EXIT) == 0);
    CHECK(CMFCToolBar::IsLargeIcons());
    CHECK(!CMFCToolBar::LoadParameters(_T("Software\\clang-retro\\fpframetest-none\\")));
    CMFCToolBar::SetLargeIcons(bOldLarge);
    ::RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\clang-retro\\fpframetest\\MFCToolBarParameters"));
    ::RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\clang-retro\\fpframetest"));
  }

  // Personalized menus: the File menu first shows New and the button that
  // shows all commands; Up and Enter on that button show Exit too.
  CMFCMenuBar::SetRecentlyUsedMenus(TRUE);
  pFrame->ClearScript();
  pFrame->Script(&bar, WM_KEYDOWN, VK_UP);
  pFrame->Script(&bar, WM_KEYDOWN, VK_RETURN);
  pFrame->m_lpszMenuBitmap = _T("fpframe-menu-personal.bmp");
  pFrame->ScriptItem(WM_NULL, 0);
  bar.OpenItem(0);
  TestPump();
  for (int i = 0; i < pFrame->m_arShown.GetSize(); i++)
    TestLog("menu shows %d items, hides %d", pFrame->m_arShown[i], pFrame->m_arHides[i]);
  CHECK(pFrame->m_arShown.GetSize() == 4);
  if (pFrame->m_arShown.GetSize() == 4) {
    CHECK(pFrame->m_arShown[0] == 1 && pFrame->m_arHides[0]);
    CHECK(pFrame->m_arShown[3] == 2 && !pFrame->m_arHides[3]);
  }
  // A basic command always shows, and the rare one in a submenu goes.
  CMFCToolBar::AddBasicCommand(ID_APP_EXIT);
  pFrame->ClearScript();
  bar.OpenItem(0);
  TestPump();
  CHECK(pFrame->m_arShown.GetSize() == 1 && pFrame->m_arShown[0] == 2 && !pFrame->m_arHides[0]);
  pFrame->ClearScript();
  bar.OpenItem(1);
  TestPump();
  // View: each command is rare (Toolbar ran once in ten runs), so only
  // the button that shows all commands shows.
  CHECK(pFrame->m_arShown.GetSize() == 1 && pFrame->m_arShown[0] == 0 && pFrame->m_arHides[0]);
  CMFCMenuBar::SetRecentlyUsedMenus(FALSE);
  CList<UINT, UINT> lstNone;
  CMFCToolBar::SetBasicCommands(lstNone);
  CMFCToolBar::ResetAllUsageCounts();
  CMFCCmdUsageCount::SetOptions(0, 5);

  // A maximized child puts its icon first and its buttons last.
  CMDIChildWndEx* pChild = NewChild(pFrame, _T("One"));
  if (pChild == NULL) {
    pFrame->DestroyWindow();
    return;
  }
  CHECK(bar.GetMaximizedChild() == NULL);
  pChild->MDIMaximize();
  TestPump();
  CHECK(pChild->IsZoomed());
  CHECK(bar.GetMaximizedChild() == pChild->m_hWnd);
  CHECK(bar.GetCount() == 7);
  CHECK(bar.GetButton(0)->IsKindOf(RUNTIME_CLASS(CMFCToolBarSystemMenuButton)));
  CHECK(bar.GetButton(4)->m_nID == SC_MINIMIZE);
  CHECK(bar.GetButton(5)->m_nID == SC_RESTORE);
  CHECK(bar.GetButton(6)->m_nID == SC_CLOSE);
  CRect rectBar;
  bar.GetClientRect(rectBar);
  CRect rectClose = bar.GetButton(6)->Rect();
  TestLog("bar %d wide, close button %d-%d", rectBar.Width(), rectClose.left, rectClose.right);
  CHECK(rectClose.right >= rectBar.right - 4);
  CHECK(bar.GetButton(4)->Rect().left > bar.GetButton(3)->Rect().right);
  pFrame->RedrawWindow(NULL, NULL, RDW_ALLCHILDREN | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE | RDW_FRAME);
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpframe-maxchild.bmp"));

  // The restore button restores the child, and the buttons go.
  CPoint ptRestore = bar.GetButton(5)->Rect().CenterPoint();
  bar.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(ptRestore.x, ptRestore.y));
  bar.SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(ptRestore.x, ptRestore.y));
  TestPump();
  CHECK(!pChild->IsZoomed());
  CHECK(bar.GetMaximizedChild() == NULL);
  CHECK(bar.GetCount() == 3);

  // A double click on the icon, with the system menu open, closes the child.
  pChild->MDIMaximize();
  TestPump();
  CHECK(bar.GetCount() == 7);
  CPoint ptIcon = bar.GetButton(0)->Rect().CenterPoint();
  bar.PostMessage(WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(ptIcon.x, ptIcon.y));
  // The child owns its system menu, so the frame's script does not run;
  // a timer presses Escape if the menu stays open.
  g_hWndEscape = bar.m_hWnd;
  UINT_PTR nTimer = ::SetTimer(NULL, 0, 3000, EscapeTimer);
  bar.OpenItem(0);
  ::KillTimer(NULL, nTimer);
  TestPump();
  CHECK(pFrame->MDIGetActive() == NULL);
  CHECK(bar.GetMaximizedChild() == NULL);
  CHECK(bar.GetCount() == 3);

  pFrame->DestroyWindow();
  AfxGetApp()->m_pMainWnd = NULL;
  TestPump();
}

// ---------------------------------------------------------------------

class CTestApp : public CWinAppEx {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("fpframetest.log"));
    CWinAppEx::InitInstance();
    ::InitCommonControls();
    TestSDI();
    TestMDI();
    TestMenuBarTracking();
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinAppEx::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
