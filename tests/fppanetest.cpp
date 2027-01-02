// fppanetest.cpp - the Feature Pack's docking parts that fpframetest does
// not reach: CPaneDialog, smart docking with its markers, the rebar, and
// the drop-down toolbar.
#include <afxwinappex.h>
#include <afxcontrolbars.h>
#include "testutil.h"
#include "fppanetest.h"

static BOOL Near(int a, int b, int nTolerance = 2) { return abs(a - b) <= nTolerance; }

// ---------------------------------------------------------------------
// A pane dialog whose button and check box the test watches.

class CSearchPane : public CPaneDialog {
public:
  int m_nGo, m_nCaseUpdates;
  CString m_strText;
  BOOL m_bCase;
  CSearchPane() : m_nGo(0), m_nCaseUpdates(0), m_bCase(FALSE) {}
  virtual void DoDataExchange(CDataExchange* pDX) {
    DDX_Text(pDX, IDC_SEARCH_TEXT, m_strText);
    DDX_Check(pDX, IDC_SEARCH_CASE, m_bCase);
  }
  afx_msg void OnGo() {
    m_nGo++;
    UpdateData(TRUE);
  }
  DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(CSearchPane, CPaneDialog)
  ON_BN_CLICKED(IDC_SEARCH_GO, OnGo)
END_MESSAGE_MAP()

class CEditPane : public CDockablePane {
public:
  CEdit m_wndEdit;
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CDockablePane::OnCreate(lpCreateStruct) == -1) return -1;
    m_wndEdit.Create(WS_CHILD | WS_VISIBLE | ES_MULTILINE, CRect(0, 0, 10, 10), this, 1);
    return 0;
  }
  afx_msg void OnSize(UINT nType, int cx, int cy) {
    CDockablePane::OnSize(nType, cx, cy);
    if (m_wndEdit.m_hWnd != NULL) m_wndEdit.SetWindowPos(NULL, 0, 0, cx, cy, SWP_NOZORDER);
  }
  DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(CEditPane, CDockablePane)
  ON_WM_CREATE()
  ON_WM_SIZE()
END_MESSAGE_MAP()

class CMainFrame : public CFrameWndEx {
public:
  CSearchPane m_wndSearch;
  CEditPane m_wndFiles, m_wndOutput;
  BOOL m_bCaseEnabled;
  int m_nCaseUpdates;
  CMainFrame() : m_bCaseEnabled(TRUE), m_nCaseUpdates(0) {}
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
    EnableDocking(CBRS_ALIGN_ANY);
    EnableAutoHidePanes(CBRS_ALIGN_ANY);
    DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    if (!m_wndSearch.Create(_T("Search"), this, TRUE, IDD_PANE_SEARCH, dwStyle | CBRS_LEFT, ID_PANE_SEARCH) ||
        !m_wndFiles.Create(_T("Files"), this, CRect(0, 0, 160, 200), TRUE, ID_PANE_FILES, dwStyle | CBRS_RIGHT) ||
        !m_wndOutput.Create(_T("Output"), this, CRect(0, 0, 100, 90), TRUE, ID_PANE_OUTPUT, dwStyle | CBRS_BOTTOM))
      return -1;
    m_wndSearch.EnableDocking(CBRS_ALIGN_ANY);
    m_wndFiles.EnableDocking(CBRS_ALIGN_ANY);
    m_wndOutput.EnableDocking(CBRS_ALIGN_ANY);
    DockPane(&m_wndSearch);
    DockPane(&m_wndFiles);
    DockPane(&m_wndOutput);
    return 0;
  }
  afx_msg void OnUpdateCase(CCmdUI* pCmdUI) {
    m_nCaseUpdates++;
    pCmdUI->Enable(m_bCaseEnabled);
  }
  afx_msg void OnCase() {}
  DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(CMainFrame, CFrameWndEx)
  ON_WM_CREATE()
  ON_UPDATE_COMMAND_UI(IDC_SEARCH_CASE, OnUpdateCase)
  ON_COMMAND(IDC_SEARCH_CASE, OnCase)
END_MESSAGE_MAP()

// ---------------------------------------------------------------------
// CPaneDialog

static void TestPaneDialog(CMainFrame* pFrame) {
  TestLog("pane dialog...");
  CSearchPane& pane = pFrame->m_wndSearch;
  CHECK(pane.IsDocked() && pane.IsVisible());
  CHECK(pane.GetDlgCtrlID() == ID_PANE_SEARCH);
  CString strCaption;
  pane.GetWindowText(strCaption);
  CHECK(strCaption == _T("Search"));
  // The controls are the pane's own children.
  CWnd* pEdit = pane.GetDlgItem(IDC_SEARCH_TEXT);
  CWnd* pGo = pane.GetDlgItem(IDC_SEARCH_GO);
  CHECK(pEdit != NULL && pGo != NULL && pEdit->GetParent() == &pane);
  CSize size = pane.GetDialogSize();
  TestLog("pane dialog: template %dx%d", size.cx, size.cy);
  CHECK(size.cx > 100 && size.cy > 50);
  CRect rectClient;
  pane.GetClientRect(rectClient);
  TestLog("pane dialog: client %dx%d", rectClient.Width(), rectClient.Height());
  CHECK(rectClient.Width() >= size.cx - 2);
  // The pane has a caption: the client is below it.
  CRect rectWnd;
  pane.GetWindowRect(rectWnd);
  CPoint ptClient(0, 0);
  pane.ClientToScreen(&ptClient);
  CHECK(ptClient.y - rectWnd.top >= pane.GetCaptionHeight());
  CHECK(!(pane.GetStyle() & (WS_CAPTION | WS_POPUP)) && (pane.GetStyle() & WS_CHILD));

  // A click on the button reaches the pane's message map; DDX reads the
  // controls.
  pEdit->SetWindowText(_T("needle"));
  pane.CheckDlgButton(IDC_SEARCH_CASE, BST_CHECKED);
  pane.SendMessage(WM_COMMAND, MAKEWPARAM(IDC_SEARCH_GO, BN_CLICKED), (LPARAM)pGo->m_hWnd);
  CHECK(pane.m_nGo == 1 && pane.m_strText == _T("needle") && pane.m_bCase);

  // The frame's update handler enables and disables the check box.
  pFrame->m_bCaseEnabled = FALSE;
  pFrame->SendMessageToDescendants(WM_IDLEUPDATECMDUI, TRUE, 0, TRUE, TRUE);
  CHECK(pFrame->m_nCaseUpdates > 0 && !pane.GetDlgItem(IDC_SEARCH_CASE)->IsWindowEnabled());
  pFrame->m_bCaseEnabled = TRUE;
  pFrame->SendMessageToDescendants(WM_IDLEUPDATECMDUI, TRUE, 0, TRUE, TRUE);
  CHECK(pane.GetDlgItem(IDC_SEARCH_CASE)->IsWindowEnabled());

  // It floats and docks like any pane.
  CRect rectFloat(300, 200, 300 + size.cx + 20, 200 + size.cy + 40);
  CHECK(pane.FloatPane(rectFloat));
  TestPump();
  CHECK(pane.IsFloating() && pane.GetDlgItem(IDC_SEARCH_GO)->IsWindowVisible());
  CHECK(pane.DockToFrameWindow(CBRS_ALIGN_LEFT));
  pFrame->RecalcLayout();
  TestPump();
  CHECK(pane.IsDocked());
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fppanetest-panedialog.bmp"));
}

// ---------------------------------------------------------------------
// Smart docking

// The center of a window, in screen coordinates.
static CPoint CenterOf(CWnd* pWnd) {
  CRect r;
  pWnd->GetWindowRect(r);
  return r.CenterPoint();
}

// Floats a pane and gives its frame.
static CWnd* Float(CDockablePane* pPane, CPoint pt) {
  CRect rect;
  pPane->GetWindowRect(rect);
  pPane->FloatPane(CRect(pt, CSize(160, 120)));
  TestPump();
  return (CWnd*)pPane->GetParentMiniFrame();
}

static void TestSmartDocking(CMainFrame* pFrame) {
  TestLog("smart docking...");
  CDockingManager* pManager = pFrame->GetDockingManager();
  CDockingManager::SetDockingMode(DT_SMART);
  CSmartDockingManager* pSD = pManager->GetSmartDockingManager();
  CHECK(pSD != NULL && !pSD->IsStarted());
  if (pSD == NULL) return;

  // A drag starts: the four side markers show at the client area's edges.
  CEditPane& output = pFrame->m_wndOutput;
  CWnd* pMini = Float(&output, CPoint(250, 150));
  CHECK(pMini != NULL && output.IsFloating());
  if (pMini == NULL) return;
  pManager->StartSDocking(pMini);
  CHECK(pSD->IsStarted());
  CRect rectClient;
  pFrame->GetClientRect(rectClient);
  pFrame->ClientToScreen(rectClient);
  // The left marker, at the middle of the left edge.
  CPoint ptLeft(rectClient.left + 24, rectClient.CenterPoint().y);
  pSD->OnMouseMove(ptLeft);
  CHECK(pSD->GetHighlightedGuideNo() == sdLEFT);
  TestPump();
  TestSaveWindowBitmap(::GetDesktopWindow(), _T("fppanetest-smartdock.bmp"));

  // Over the Files pane: the central group, whose center makes tabs.
  CPoint ptFiles = CenterOf(&pFrame->m_wndFiles);
  pSD->OnMouseMove(ptFiles);
  CHECK(pSD->GetTargetPane() == &pFrame->m_wndFiles && pSD->GetHighlightedGuideNo() == sdCMIDDLE);
  TestPump();
  TestSaveWindowBitmap(::GetDesktopWindow(), _T("fppanetest-smartdock-tab.bmp"));
  // Its top arm docks above the pane.
  pSD->OnMouseMove(ptFiles + CSize(0, -36));
  CHECK(pSD->GetHighlightedGuideNo() == sdCTOP);
  CHECK(pManager->DockPaneAtDrop(&output, ptFiles + CSize(0, -36)));
  pManager->StopSDocking();
  pFrame->RecalcLayout();
  TestPump();
  CHECK(output.IsDocked() && !pSD->IsStarted());
  CRect rOut, rFiles;
  output.GetWindowRect(rOut);
  pFrame->m_wndFiles.GetWindowRect(rFiles);
  TestLog("docked above: output %d..%d, files %d..%d", rOut.top, rOut.bottom, rFiles.top, rFiles.bottom);
  CHECK(rOut.bottom <= rFiles.top + 1 && Near(rOut.left, rFiles.left));

  // The center: a tab with the Files pane.
  pMini = Float(&output, CPoint(250, 150));
  pManager->StartSDocking(pMini);
  ptFiles = CenterOf(&pFrame->m_wndFiles);
  pSD->OnMouseMove(ptFiles);
  CHECK(pSD->GetHighlightedGuideNo() == sdCMIDDLE);
  CHECK(pManager->DockPaneAtDrop(&output, ptFiles));
  pManager->StopSDocking();
  TestPump();
  CHECK(output.IsTabbed() && pFrame->m_wndFiles.IsTabbed());

  // The left side marker, through the floating frame's drag messages.
  pMini = Float(&pFrame->m_wndFiles, CPoint(250, 150));
  CHECK(pMini != NULL);
  if (pMini != NULL) {
    pFrame->GetClientRect(rectClient);
    pFrame->ClientToScreen(rectClient);
    CPoint ptBottom(rectClient.CenterPoint().x, rectClient.bottom - 24);
    pMini->SendMessage(WM_ENTERSIZEMOVE);
    ::SetCursorPos(ptBottom.x, ptBottom.y);
    CRect r;
    pMini->GetWindowRect(r);
    pMini->SendMessage(WM_MOVING, 0, (LPARAM)&r);
    CHECK(pSD->GetHighlightedGuideNo() == sdBOTTOM);
    pMini->SendMessage(WM_EXITSIZEMOVE);
    TestPump();
    pFrame->RecalcLayout();
    TestPump();
    CHECK(pFrame->m_wndFiles.IsDocked() && pFrame->m_wndFiles.GetCurrentAlignment() == CBRS_ALIGN_BOTTOM);
    CRect rFilesNow, rClientNow;
    pFrame->m_wndFiles.GetWindowRect(rFilesNow);
    pFrame->GetClientRect(rClientNow);
    pFrame->ClientToScreen(rClientNow);
    // The outer edge: as wide as the frame.
    CHECK(rFilesNow.bottom == rClientNow.bottom && rFilesNow.Width() == rClientNow.Width());
  }
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fppanetest-smartdock-done.bmp"));

  // Without smart docking, a drop near an edge docks on it.
  CDockingManager::SetDockingMode(DT_STANDARD);
  pMini = Float(&pFrame->m_wndFiles, CPoint(250, 150));
  pFrame->GetClientRect(rectClient);
  pFrame->ClientToScreen(rectClient);
  CHECK(!pManager->DockPaneAtDrop(&pFrame->m_wndFiles, rectClient.CenterPoint()));
  CHECK(pManager->DockPaneAtDrop(&pFrame->m_wndFiles, CPoint(rectClient.right - 5, rectClient.CenterPoint().y)));
  TestPump();
  CHECK(pFrame->m_wndFiles.IsDocked() && pFrame->m_wndFiles.GetCurrentAlignment() == CBRS_ALIGN_RIGHT);
}

// ---------------------------------------------------------------------
// CMFCReBar and CMFCDropDownToolBar

class CBarFrame : public CFrameWndEx {
public:
  CMFCReBar m_wndReBar;
  CMFCToolBar m_wndTools, m_wndDraw;
  CMFCDropDownToolBar m_wndShapes;
  CArray<UINT, UINT> m_arCommands;

  // Adds text buttons for the commands to a toolbar.
  static void AddButtons(CMFCToolBar& bar, const UINT* pIDs, const LPCTSTR* pNames, int n) {
    bar.EnableTextLabels(TRUE);
    for (int i = 0; i < n; i++) bar.InsertButton(CMFCToolBarButton(pIDs[i], -1, pNames[i]));
  }
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
    EnableDocking(CBRS_ALIGN_ANY);
    static const UINT kTools[] = {ID_TOOL_CUT, ID_TOOL_COPY, ID_TOOL_PASTE};
    static const LPCTSTR kToolNames[] = {_T("Cut"), _T("Copy"), _T("Paste")};
    static const UINT kShapes[] = {ID_SHAPE_LINE, ID_SHAPE_RECT, ID_SHAPE_ELLIPSE};
    static const LPCTSTR kShapeNames[] = {_T("Line"), _T("Rect"), _T("Ellipse")};
    DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_TOOLTIPS;
    // The drop-down toolbar is never shown itself.
    if (!m_wndTools.CreateEx(this, TBSTYLE_FLAT, dwStyle, CRect(1, 1, 1, 1), ID_BAR_TOOLS) ||
        !m_wndDraw.CreateEx(this, TBSTYLE_FLAT, dwStyle, CRect(1, 1, 1, 1), ID_BAR_DRAW) ||
        !m_wndShapes.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | CBRS_TOP, CRect(1, 1, 1, 1), ID_BAR_SHAPES))
      return -1;
    AddButtons(m_wndTools, kTools, kToolNames, 3);
    AddButtons(m_wndShapes, kShapes, kShapeNames, 3);
    m_wndDraw.EnableTextLabels(TRUE);
    m_wndDraw.InsertButton(CMFCDropDownToolBarButton(_T("Shapes"), &m_wndShapes));
    if (!m_wndReBar.Create(this)) return -1;
    if (!m_wndReBar.AddBar(&m_wndTools, _T("Edit")) || !m_wndReBar.AddBar(&m_wndDraw)) return -1;
    m_wndReBar.EnableDocking(CBRS_ALIGN_TOP);
    DockPane(&m_wndReBar);
    return 0;
  }
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam) {
    UINT nID = LOWORD(wParam);
    if (nID >= ID_TOOL_CUT && nID <= ID_SHAPE_ELLIPSE) {
      m_arCommands.Add(nID);
      return TRUE;
    }
    return CFrameWndEx::OnCommand(wParam, lParam);
  }
  afx_msg void OnUpdateCommand(CCmdUI* pCmdUI) { pCmdUI->Enable(TRUE); }
  DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(CBarFrame, CFrameWndEx)
  ON_WM_CREATE()
  ON_UPDATE_COMMAND_UI_RANGE(ID_TOOL_CUT, ID_SHAPE_ELLIPSE, OnUpdateCommand)
END_MESSAGE_MAP()

// Clicks a point of a window with the left button.
static void ClickAt(CWnd* pWnd, CPoint pt) {
  pWnd->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pWnd->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
}

// What the drop-down frame's timer does: the button to click (-1 for
// Escape), and what it saw.
static int g_iDropDownPick = -1;
static int g_nDropDownButtons = -1;
static BOOL g_bDropDownBelow = FALSE;
static CRect g_rectDropButton;

static BOOL CALLBACK FindDropDownFrame(HWND hWnd, LPARAM lParam) {
  CMFCDropDownFrame* pFrame = DYNAMIC_DOWNCAST(CMFCDropDownFrame, CWnd::FromHandlePermanent(hWnd));
  if (pFrame == NULL) return TRUE;
  *(CMFCDropDownFrame**)lParam = pFrame;
  return FALSE;
}

// Runs inside the drop-down frame's loop: picks a button, or presses Escape.
static void CALLBACK DropDownTimer(HWND, UINT, UINT_PTR nID, DWORD) {
  ::KillTimer(NULL, nID);
  CMFCDropDownFrame* pFrame = NULL;
  ::EnumThreadWindows(::GetCurrentThreadId(), FindDropDownFrame, (LPARAM)&pFrame);
  if (pFrame == NULL) return;
  CMFCDropDownToolBar* pBar = pFrame->GetToolBar();
  g_nDropDownButtons = pBar->GetCount();
  CRect rectFrame;
  pFrame->GetWindowRect(rectFrame);
  g_bDropDownBelow = rectFrame.top >= g_rectDropButton.bottom - 1 && Near(rectFrame.left, g_rectDropButton.left);
  if (g_iDropDownPick < 0) {
    pFrame->PostMessage(WM_KEYDOWN, VK_ESCAPE, 0);
    return;
  }
  ClickAt(pBar, pBar->GetButton(g_iDropDownPick)->Rect().CenterPoint());
}


// Drags with the left button in a window that takes the capture: the
// moves and the release are posted first, then the press is sent, since
// the drag runs until the release. The points are in the screen.
static void Drag(CWnd* pWnd, CPoint ptDown, CPoint ptDropScreen, BOOL bEscape = FALSE) {
  CPoint ptFrom = ptDown, ptTo = ptDropScreen;
  pWnd->ClientToScreen(&ptFrom);
  CPoint ptMid((ptFrom.x + ptTo.x) / 2, (ptFrom.y + ptTo.y) / 2);
  pWnd->ScreenToClient(&ptMid);
  pWnd->ScreenToClient(&ptTo);
  pWnd->PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptDown.x, ptDown.y));
  pWnd->PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptMid.x, ptMid.y));
  pWnd->PostMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(ptTo.x, ptTo.y));
  if (bEscape) pWnd->PostMessage(WM_KEYDOWN, VK_ESCAPE, 0);
  pWnd->PostMessage(WM_LBUTTONUP, 0, MAKELPARAM(ptTo.x, ptTo.y));
  pWnd->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(ptDown.x, ptDown.y));
  TestPump();
}

// A point of a toolbar button, in the screen: dx from its left edge.
static CPoint ButtonPoint(CMFCToolBar& bar, int i, int dx) {
  CRect r = bar.GetButton(i)->Rect();
  CPoint pt(dx >= 0 ? r.left + dx : r.right + dx, r.CenterPoint().y);
  bar.ClientToScreen(&pt);
  return pt;
}

// Clicks check box or button nID of the dialog: a check box changes state.
static void ClickDlgButton(CDialog* pDlg, int nID) {
  CButton* pButton = (CButton*)pDlg->GetDlgItem(nID);
  if ((pButton->GetButtonStyle() & 0x0F) == BS_AUTOCHECKBOX) pButton->SetCheck(pButton->GetCheck() ? 0 : 1);
  pDlg->SendMessage(WM_COMMAND, MAKEWPARAM(nID, BN_CLICKED), (LPARAM)pButton->m_hWnd);
}

// Selects item iItem of list or combo box nID, as the user does.
static void SelectDlgItem(CDialog* pDlg, int nID, int iItem, BOOL bCombo) {
  CWnd* pWnd = pDlg->GetDlgItem(nID);
  pWnd->SendMessage(bCombo ? CB_SETCURSEL : LB_SETCURSEL, (WPARAM)iItem);
  pDlg->SendMessage(WM_COMMAND, MAKEWPARAM(nID, bCombo ? CBN_SELCHANGE : LBN_SELCHANGE), (LPARAM)pWnd->m_hWnd);
}

// The frame's keys that send uiCmd.
static int CountKeys(CFrameWnd* pFrame, UINT uiCmd) {
  ACCEL accels[32];
  int n = pFrame->m_hAccelTable != NULL ? ::CopyAcceleratorTable(pFrame->m_hAccelTable, accels, 32) : 0;
  int nFound = 0;
  for (int i = 0; i < n; i++)
    if (accels[i].cmd == uiCmd) nFound++;
  return nFound;
}

// The Keyboard, Menu, Mouse and Options tabs of the Customize window.
static void TestCustomizePages(CBarFrame* pFrame, CMFCToolBarsCustomizeDialog* pDlg) {
  TestLog("customize pages...");
  CTabCtrl* pTabs = (CTabCtrl*)pDlg->GetDlgItem(120);
  TCHAR szText[32];
  TCITEM item;
  item.mask = TCIF_TEXT;
  item.pszText = szText;
  item.cchTextMax = 32;
  CString strTabs;
  for (int i = 0; i < pTabs->GetItemCount(); i++) {
    pTabs->GetItem(i, &item);
    strTabs += CString(szText) + _T(" ");
  }
  TestLog("tabs: %s", (LPCSTR)CStringA(strTabs));
  CHECK(strTabs == _T("Commands Toolbars Keyboard Menu Mouse Options "));

  // Keyboard: Ctrl+L sends Line; Ctrl+R and then Ctrl+L go to Rect.
  ACCEL accel = {FVIRTKEY | FCONTROL, 'L', ID_SHAPE_LINE};
  pFrame->m_hAccelTable = ::CreateAcceleratorTable(&accel, 1);
  pDlg->SetActiveTab(2);
  CHECK(pDlg->GetDlgItem(147)->IsWindowVisible() && !pDlg->GetDlgItem(113)->IsWindowVisible());
  SelectDlgItem(pDlg, 141, 1, TRUE);  // Shapes
  CListBox* pKeys = (CListBox*)pDlg->GetDlgItem(145);
  CHECK(((CListBox*)pDlg->GetDlgItem(143))->GetCount() == 2 && pKeys->GetCount() == 1);
  if (pKeys->GetCount() == 1) {
    CString strKey;
    pKeys->GetText(0, strKey);
    TestLog("line key: %s", (LPCSTR)CStringA(strKey));
    CHECK(strKey.Left(5) == _T("Ctrl+"));
  }
  SelectDlgItem(pDlg, 143, 1, FALSE);  // Rect
  CHECK(pKeys->GetCount() == 0);
  pDlg->GetDlgItem(147)->SendMessage(HKM_SETHOTKEY, MAKEWORD('R', HOTKEYF_CONTROL));
  ClickDlgButton(pDlg, 148);
  pDlg->GetDlgItem(147)->SendMessage(HKM_SETHOTKEY, MAKEWORD('L', HOTKEYF_CONTROL));
  ClickDlgButton(pDlg, 148);
  TestLog("keys: rect %d, line %d", CountKeys(pFrame, ID_SHAPE_RECT), CountKeys(pFrame, ID_SHAPE_LINE));
  CHECK(pKeys->GetCount() == 2 && CountKeys(pFrame, ID_SHAPE_RECT) == 2 && CountKeys(pFrame, ID_SHAPE_LINE) == 0);
  TestPump();
  TestSaveWindowBitmap(pDlg->m_hWnd, _T("fppanetest-customize-keyboard.bmp"));
  pKeys = (CListBox*)pDlg->GetDlgItem(145);  // the pump freed the old object
  pKeys->SetCurSel(0);
  ClickDlgButton(pDlg, 149);
  CHECK(pKeys->GetCount() == 1 && CountKeys(pFrame, ID_SHAPE_RECT) == 1);

  // Menu: the animation and the shadows.
  pDlg->SetActiveTab(3);
  CMFCPopupMenu::ANIMATION_TYPE oldAnim = CMFCPopupMenu::GetAnimationType();
  BOOL bOldShadows = CMFCMenuBar::IsMenuShadows();
  SelectDlgItem(pDlg, 166, CMFCPopupMenu::FADE, TRUE);
  ClickDlgButton(pDlg, 167);
  CHECK(CMFCPopupMenu::GetAnimationType() == CMFCPopupMenu::FADE && CMFCMenuBar::IsMenuShadows() != bOldShadows);
  TestPump();
  TestSaveWindowBitmap(pDlg->m_hWnd, _T("fppanetest-customize-menu.bmp"));
  CMFCPopupMenu::SetAnimationType(oldAnim);
  CMFCMenuBar::EnableMenuShadows(bOldShadows);

  // Mouse: a double click on the view runs Rect.
  pDlg->SetActiveTab(4);
  CListBox* pDblClk = (CListBox*)pDlg->GetDlgItem(173);
  int iRect = -1;
  for (int i = 0; i < pDblClk->GetCount(); i++)
    if (pDblClk->GetItemData(i) == ID_SHAPE_RECT) iRect = i;
  CHECK(iRect > 0 && pDblClk->GetCurSel() == 0);
  SelectDlgItem(pDlg, 173, iRect, FALSE);
  CHECK(afxMouseManager->GetViewDblClickCommand(7) == ID_SHAPE_RECT);
  TestPump();
  TestSaveWindowBitmap(pDlg->m_hWnd, _T("fppanetest-customize-mouse.bmp"));

  // Options: full menus, large icons and the tips.
  pDlg->SetActiveTab(5);
  CMFCMenuBar::SetRecentlyUsedMenus(TRUE);
  CMFCToolBar::m_UsageCount.AddCmd(ID_SHAPE_RECT);
  pDlg->CheckDlgButton(181, BST_UNCHECKED);
  ClickDlgButton(pDlg, 181);
  CHECK(!CMFCMenuBar::IsRecentlyUsedMenus());
  ClickDlgButton(pDlg, 182);
  CHECK(CMFCToolBar::m_UsageCount.GetCount(ID_SHAPE_RECT) == 0);
  BOOL bOldLarge = CMFCToolBar::IsLargeIcons();
  ClickDlgButton(pDlg, 184);
  CHECK(CMFCToolBar::IsLargeIcons() != bOldLarge);
  ClickDlgButton(pDlg, 184);
  BOOL bOldTips = CMFCToolBar::GetShowTooltips();
  ClickDlgButton(pDlg, 185);
  CHECK(CMFCToolBar::GetShowTooltips() != bOldTips && pDlg->GetDlgItem(186)->IsWindowEnabled() == !bOldTips);
  TestPump();
  TestSaveWindowBitmap(pDlg->m_hWnd, _T("fppanetest-customize-options.bmp"));
  ClickDlgButton(pDlg, 185);
  CHECK(CMFCToolBar::IsLargeIcons() == bOldLarge && CMFCToolBar::GetShowTooltips() == bOldTips);
  pDlg->SetActiveTab(1);
}

static void TestCustomize(CBarFrame* pFrame) {
  TestLog("customize...");
  CWinAppEx* pApp = (CWinAppEx*)AfxGetApp();
  pApp->InitKeyboardManager();
  pApp->InitMouseManager();
  afxMouseManager->AddView(7, _T("Drawing"));
  CMFCToolBar& tools = pFrame->m_wndTools;
  CMFCToolBar& draw = pFrame->m_wndDraw;
  CMFCToolBarsCustomizeDialog* pDlg = new CMFCToolBarsCustomizeDialog(pFrame, FALSE);
  pDlg->AddButton(_T("Edit"), CMFCToolBarButton(ID_TOOL_CUT, -1, _T("Cut")));
  pDlg->AddButton(_T("Edit"), CMFCToolBarButton(ID_TOOL_PASTE, -1, _T("Paste")));
  pDlg->AddButton(_T("Shapes"), CMFCToolBarButton(ID_SHAPE_LINE, -1, _T("Line")));
  pDlg->AddButton(_T("Shapes"), CMFCToolBarButton(ID_SHAPE_RECT, -1, _T("Rect")));
  if (!pDlg->Create()) {
    TestLog("customize Create failed");
    g_nFailures++;
    return;
  }
  // Beside the frame, so that the drops reach the toolbars.
  CRect rectFrame;
  pFrame->GetWindowRect(rectFrame);
  pDlg->SetWindowPos(NULL, rectFrame.right + 8, rectFrame.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
  TestPump();
  CHECK(CMFCToolBar::IsCustomizeMode());
  CHECK(pDlg->GetActiveTab() == 0);
  CStringList lstCategories;
  pDlg->GetCategoriesList(lstCategories);
  CHECK(lstCategories.GetCount() == 3 && lstCategories.GetTail() == _T("All Commands"));
  // The lists' CWnd objects are temporary: got again after each pump.
  CHECK(((CListBox*)pDlg->GetDlgItem(113))->GetCount() == 2);
  TestSaveWindowBitmap(pDlg->m_hWnd, _T("fppanetest-customize.bmp"));

  // A click selects a button and runs nothing.
  INT_PTR nCommands = pFrame->m_arCommands.GetSize();
  CPoint ptCopy = tools.GetButton(1)->Rect().CenterPoint();
  tools.PostMessage(WM_LBUTTONUP, 0, MAKELPARAM(ptCopy.x, ptCopy.y));
  tools.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(ptCopy.x, ptCopy.y));
  CHECK(pFrame->m_arCommands.GetSize() == nCommands && tools.m_iSelected == 1);

  // Copy moves before Cut.
  Drag(&tools, ptCopy, ButtonPoint(tools, 0, 2));
  CHECK(tools.GetCount() == 3 && tools.GetItemID(0) == ID_TOOL_COPY && tools.GetItemID(1) == ID_TOOL_CUT);
  // Paste moves to the end of the other toolbar.
  Drag(&tools, tools.GetButton(2)->Rect().CenterPoint(), ButtonPoint(draw, 0, -2));
  CHECK(tools.GetCount() == 2 && draw.GetCount() == 2 && draw.GetItemID(1) == ID_TOOL_PASTE);
  // Dropped off the toolbars, it goes.
  CRect rectClient = pFrame->GetDockingManager()->GetClientAreaBounds();
  CPoint ptOff = rectClient.CenterPoint();
  pFrame->ClientToScreen(&ptOff);
  Drag(&draw, draw.GetButton(1)->Rect().CenterPoint(), ptOff);
  CHECK(draw.GetCount() == 1);
  // Escape leaves everything where it was.
  Drag(&tools, tools.GetButton(0)->Rect().CenterPoint(), ButtonPoint(draw, 0, -2), TRUE);
  CHECK(tools.GetCount() == 2 && draw.GetCount() == 1);

  // A command dragged from the Commands tab goes onto a toolbar.
  CListBox* pCategories = (CListBox*)pDlg->GetDlgItem(111);
  CListBox* pCommands = (CListBox*)pDlg->GetDlgItem(113);
  pCategories->SetCurSel(1);
  pDlg->SendMessage(WM_COMMAND, MAKEWPARAM(111, LBN_SELCHANGE), (LPARAM)pCategories->m_hWnd);
  CRect rectItem;
  pCommands->GetItemRect(1, rectItem);
  Drag(pCommands, rectItem.CenterPoint(), ButtonPoint(tools, 1, -2));
  CHECK(tools.GetCount() == 3 && tools.GetItemID(2) == ID_SHAPE_RECT);
  // The band grew with its toolbar.
  CRect rectTools;
  tools.GetClientRect(rectTools);
  CHECK(rectTools.right >= tools.GetButton(2)->Rect().right);
  pFrame->RedrawWindow(NULL, NULL, RDW_ALLCHILDREN | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fppanetest-customized.bmp"));

  // The Toolbars tab.
  pDlg->SetActiveTab(1);
  CHECK(pDlg->GetActiveTab() == 1 && pDlg->GetDlgItem(100)->IsWindowVisible() &&
        !pDlg->GetDlgItem(113)->IsWindowVisible());
  TestCustomizePages(pFrame, pDlg);
  pDlg->SendMessage(WM_COMMAND, IDCANCEL);
  TestPump();
  CHECK(!CMFCToolBar::IsCustomizeMode());
  // Out of the customize mode, a click runs the command again.
  CPoint ptRect = tools.GetButton(2)->Rect().CenterPoint();
  tools.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(ptRect.x, ptRect.y));
  tools.SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(ptRect.x, ptRect.y));
  CHECK(pFrame->m_arCommands.GetSize() == nCommands + 1 && pFrame->m_arCommands[nCommands] == ID_SHAPE_RECT);
}

static void TestReBar() {
  TestLog("rebar...");
  CBarFrame* pFrame = new CBarFrame;
  if (!pFrame->Create(NULL, _T("rebar"), WS_OVERLAPPEDWINDOW, CRect(0, 0, 480, 320))) {
    TestLog("Create failed");
    g_nFailures++;
    return;
  }
  CWnd* pOldMain = AfxGetApp()->m_pMainWnd;
  AfxGetApp()->m_pMainWnd = pFrame;
  pFrame->ShowWindow(SW_SHOW);
  pFrame->RecalcLayout();
  TestPump();
  CMFCReBar& rebar = pFrame->m_wndReBar;
  CReBarCtrl& ctrl = rebar.GetReBarCtrl();
  CHECK(ctrl.GetBandCount() == 2);
  CHECK(pFrame->m_wndTools.GetParent() == &rebar);
  CHECK(pFrame->m_wndDraw.GetParent() == &rebar);
  CHECK(rebar.IsDocked() && rebar.GetCurrentAlignment() == CBRS_ALIGN_TOP);
  // The docking manager places the rebar, not the toolbars in it.
  CHECK(!pFrame->GetDockingManager()->IsPaneDocked(&pFrame->m_wndTools));
  CRect rectReBar, rectTools, rectClient;
  rebar.GetWindowRect(rectReBar);
  pFrame->m_wndTools.GetWindowRect(rectTools);
  pFrame->ScreenToClient(rectReBar);
  pFrame->ScreenToClient(rectTools);
  pFrame->GetClientRect(rectClient);
  TestLog("rebar %d,%d-%d,%d tools %d,%d-%d,%d", rectReBar.left, rectReBar.top, rectReBar.right, rectReBar.bottom,
          rectTools.left, rectTools.top, rectTools.right, rectTools.bottom);
  CHECK(rectReBar.top == 0 && rectReBar.Width() == rectClient.Width());
  CHECK(rectReBar.Height() >= rectTools.Height());
  CHECK(rectTools.top >= rectReBar.top && rectTools.bottom <= rectReBar.bottom);
  CHECK(pFrame->m_wndTools.IsWindowVisible() && pFrame->m_wndDraw.IsWindowVisible());

  // A button in a band sends its command to the frame.
  CMFCToolBarButton* pCopy = pFrame->m_wndTools.GetButton(1);
  ClickAt(&pFrame->m_wndTools, pCopy->Rect().CenterPoint());
  CHECK(pFrame->m_arCommands.GetSize() == 1 && pFrame->m_arCommands[0] == ID_TOOL_COPY);
  pFrame->RedrawWindow(NULL, NULL, RDW_ALLCHILDREN | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fppanetest-rebar.bmp"));

  // The drop-down button runs its command, and its arrow drops the toolbar.
  TestLog("drop-down toolbar...");
  CMFCDropDownToolBarButton* pDrop = DYNAMIC_DOWNCAST(CMFCDropDownToolBarButton, pFrame->m_wndDraw.GetButton(0));
  CHECK(pDrop != NULL);
  if (pDrop != NULL) {
    CHECK(pDrop->GetDropDownToolBar() == &pFrame->m_wndShapes && pDrop->m_nID == ID_SHAPE_LINE);
    CRect rectDrop = pDrop->Rect();
    ClickAt(&pFrame->m_wndDraw, CPoint(rectDrop.left + 4, rectDrop.CenterPoint().y));
    CHECK(pFrame->m_arCommands.GetSize() == 2 && pFrame->m_arCommands[1] == ID_SHAPE_LINE);
    g_rectDropButton = rectDrop;
    pFrame->m_wndDraw.ClientToScreen(g_rectDropButton);
    CPoint ptArrow(rectDrop.right - 3, rectDrop.CenterPoint().y);
    // Escape closes it, and nothing runs.
    g_iDropDownPick = -1;
    ::SetTimer(NULL, 0, 50, DropDownTimer);
    ClickAt(&pFrame->m_wndDraw, ptArrow);
    CHECK(g_nDropDownButtons == 3 && g_bDropDownBelow);
    CHECK(pFrame->m_arCommands.GetSize() == 2 && pDrop->m_nID == ID_SHAPE_LINE && !pDrop->IsDropDown());
    // A button picked runs, and becomes the button's command.
    g_iDropDownPick = 2;
    ::SetTimer(NULL, 0, 50, DropDownTimer);
    ClickAt(&pFrame->m_wndDraw, ptArrow);
    CHECK(pFrame->m_arCommands.GetSize() == 3 && pFrame->m_arCommands[2] == ID_SHAPE_ELLIPSE);
    CHECK(pDrop->m_nID == ID_SHAPE_ELLIPSE && pDrop->m_strText == _T("Ellipse"));
    TestPump();
    ClickAt(&pFrame->m_wndDraw, CPoint(pDrop->Rect().left + 4, pDrop->Rect().CenterPoint().y));
    CHECK(pFrame->m_arCommands.GetSize() == 4 && pFrame->m_arCommands[3] == ID_SHAPE_ELLIPSE);
    // Held down, the main part drops the toolbar, and the press runs nothing.
    TestLog("drop-down press and hold...");
    UINT uiOldDelay = CMFCDropDownToolBarButton::m_uiShowBarDelay;
    CMFCDropDownToolBarButton::m_uiShowBarDelay = 100;
    g_iDropDownPick = 0;
    g_nDropDownButtons = -1;
    ::SetTimer(NULL, 0, 400, DropDownTimer);
    CPoint ptMain(pDrop->Rect().left + 4, pDrop->Rect().CenterPoint().y);
    // Windows sends a mouse move when the capture changes: the cursor must
    // be on the button, or the button is not pressed any more.
    CPoint ptCursor = ptMain;
    pFrame->m_wndDraw.ClientToScreen(&ptCursor);
    ::SetCursorPos(ptCursor.x, ptCursor.y);
    pFrame->m_wndDraw.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(ptMain.x, ptMain.y));
    for (DWORD dwStart = ::GetTickCount(); g_nDropDownButtons < 0 && ::GetTickCount() - dwStart < 3000;) {
      TestPump();
      ::Sleep(10);
    }
    pFrame->m_wndDraw.SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(ptMain.x, ptMain.y));
    CMFCDropDownToolBarButton::m_uiShowBarDelay = uiOldDelay;
    TestLog("hold: %d buttons, %d commands", g_nDropDownButtons, (int)pFrame->m_arCommands.GetSize());
    CHECK(g_nDropDownButtons == 3);
    CHECK(pFrame->m_arCommands.GetSize() == 5 && pFrame->m_arCommands[4] == ID_SHAPE_LINE && pDrop->m_nID == ID_SHAPE_LINE);
  }

  TestCustomize(pFrame);

  // On the left, the rebar and its bands go vertical.
  rebar.SetBarAlignment(CBRS_ALIGN_LEFT);
  CHECK((rebar.GetStyle() & CCS_VERT) != 0 && pFrame->m_wndTools.GetCurrentAlignment() == CBRS_ALIGN_LEFT);

  pFrame->DestroyWindow();
  AfxGetApp()->m_pMainWnd = pOldMain;
  TestPump();
}

// ---------------------------------------------------------------------
// Docking state in the registry

static const TCHAR kStateKey[] = _T("Software\\clang-retro\\fppanetest");

/// Saves the pane layout, changes it, and loads it again: each pane
/// goes back to its side and size, and a floating pane to its place.
/// pFrame: the frame that holds the panes.
static void TestDockState(CMainFrame* pFrame) {
  TestLog("docking state...");
  CDockingManager* pManager = pFrame->GetDockingManager();
  CDockablePane& search = pFrame->m_wndSearch;
  CDockablePane& files = pFrame->m_wndFiles;
  pFrame->RecalcLayout();
  TestPump();
  CRect rSearch0;
  search.GetWindowRect(rSearch0);
  CHECK(search.GetCurrentAlignment() == CBRS_ALIGN_LEFT && files.GetCurrentAlignment() == CBRS_ALIGN_RIGHT);
  // The dock sites and their rows.
  CDockSite* pLeft = pManager->FindDockSite(CBRS_ALIGN_LEFT);
  CHECK(pLeft != NULL && search.GetParentDockSite() == pLeft && files.GetParentDockSite() != pLeft);
  CDockingPanesRow* pRow = search.GetPaneRow();
  CHECK(pRow != NULL && pRow->GetDockSite() == pLeft && pRow->GetPaneList().Find(&search) != NULL);
  if (pRow != NULL) {
    CRect rRow;
    pRow->GetWindowRect(rRow);
    TestLog("left row: offset %d, height %d, %d panes", pRow->GetRowOffset(), pRow->GetRowHeight(),
            pRow->GetPaneCount());
    CHECK(pRow->GetRowOffset() == 0 && pRow->GetRowHeight() == rSearch0.Width() && rRow == rSearch0);
    CHECK(pLeft->FindRowIndex(pRow) == 0 && pLeft->IsLastRow(pRow) && pRow->IsVisible());
    CHECK(pLeft->PaneFromPoint(rSearch0.CenterPoint()) == &search);
  }
  CDockSite* pRight = pManager->FindDockSite(CBRS_ALIGN_RIGHT);
  CHECK(pRight != NULL && files.GetParentDockSite() == pRight && pRight->FindRow(&files) != NULL);
  CObList lstSites;
  pManager->GetDockSiteList(lstSites);
  CHECK(lstSites.GetCount() == 4);

  CHECK(pManager->SaveState(kStateKey, 1));

  Float(&files, CPoint(300, 200));
  search.DockToFrameWindow(CBRS_ALIGN_TOP);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(files.IsFloating() && search.GetCurrentAlignment() == CBRS_ALIGN_TOP);

  CHECK(pManager->LoadState(kStateKey, 1));
  TestPump();
  CRect rSearch;
  search.GetWindowRect(rSearch);
  TestLog("restored: search %d wide (was %d)", rSearch.Width(), rSearch0.Width());
  CHECK(files.IsDocked() && files.GetCurrentAlignment() == CBRS_ALIGN_RIGHT);
  CHECK(search.IsDocked() && search.GetCurrentAlignment() == CBRS_ALIGN_LEFT);
  CHECK(Near(rSearch.Width(), rSearch0.Width()));

  // A floating pane keeps its place.
  CWnd* pMini = Float(&files, CPoint(300, 200));
  CHECK(pMini != NULL);
  CRect rMini0;
  if (pMini != NULL) pMini->GetWindowRect(rMini0);
  CHECK(pManager->SaveState(kStateKey, 2));
  files.DockToFrameWindow(CBRS_ALIGN_RIGHT);
  pFrame->RecalcLayout();
  CHECK(files.IsDocked());
  CHECK(pManager->LoadState(kStateKey, 2));
  TestPump();
  CHECK(files.IsFloating() && files.GetParentDockSite() == NULL && files.GetPaneRow() == NULL);
  if (files.IsFloating()) {
    CRect rMini;
    ((CWnd*)files.GetParentMiniFrame())->GetWindowRect(rMini);
    TestLog("floating at %d,%d (was %d,%d)", rMini.left, rMini.top, rMini0.left, rMini0.top);
    CHECK(rMini == rMini0);
  }

  // A key with no layout changes nothing.
  CHECK(!pManager->LoadState(_T("Software\\clang-retro\\fppanetest-none"), 3));
  files.DockToFrameWindow(CBRS_ALIGN_RIGHT);
  pFrame->RecalcLayout();
  TestPump();
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fppanetest-dockstate.bmp"));
}

// ---------------------------------------------------------------------
// The dividers of the docked rows

/// Drags the mouse on a divider window from its center by (dx, dy).
/// @param pSlider the divider.
/// @param dx, dy the distance to drag.
static void DragDivider(CPaneDivider* pSlider, int dx, int dy) {
  CRect rect;
  pSlider->GetClientRect(rect);
  CPoint pt = rect.CenterPoint();
  pSlider->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pSlider->SendMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(pt.x + dx, pt.y + dy));
  pSlider->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt.x + dx, pt.y + dy));
  TestPump();
}

/// Checks the default divider of a docked row and the inner divider
/// between two panes of one row, and drags each.
/// @param pFrame the frame that holds the panes.
static void TestPaneDividers(CMainFrame* pFrame) {
  TestLog("pane dividers...");
  CDockablePane& search = pFrame->m_wndSearch;
  CDockablePane& files = pFrame->m_wndFiles;

  // The Files row on the right: its default divider is on its left edge.
  CPaneDivider* pDefault = files.GetDefaultPaneDivider();
  CHECK(pDefault != NULL && pDefault->IsDefault() && !pDefault->IsHorizontal());
  if (pDefault == NULL) return;
  CHECK(pDefault->GetWidth() == CPaneDivider::m_nDefaultWidth && pDefault->IsWindowVisible());
  CRect rFiles, rDivider;
  files.GetWindowRect(rFiles);
  pDefault->GetWindowRect(rDivider);
  TestLog("default divider %d..%d, files %d..%d", rDivider.left, rDivider.right, rFiles.left, rFiles.right);
  CHECK(rDivider.right == rFiles.left && rDivider.Height() == rFiles.Height());
  CObList lstBars;
  pDefault->GetPanes(lstBars);
  CHECK(lstBars.GetCount() == 1 && lstBars.GetHead() == &files);
  CHECK(files.GetLastPercentInPaneContainer() == 100);

  // Dragged left, the row grows.
  int nWidth = rFiles.Width();
  DragDivider(pDefault, -30, 0);
  files.GetWindowRect(rFiles);
  TestLog("files after drag: width %d (was %d)", rFiles.Width(), nWidth);
  CHECK(rFiles.Width() == nWidth + 30);

  // Two panes in one row: an inner divider goes between them.
  CHECK(search.DockToWindow(&files, CBRS_ALIGN_BOTTOM));
  pFrame->RecalcLayout();
  TestPump();
  CHECK(search.IsDocked() && search.GetCurrentAlignment() == files.GetCurrentAlignment());
  CPaneContainerManager* pManager = files.GetPaneContainerManager();
  CHECK(pManager != NULL && pManager == search.GetPaneContainerManager());
  if (pManager == NULL) return;
  CHECK(pManager->GetPaneCount() == 2 && pManager->GetNodeCount() >= 3);
  CObList lstSliders;
  pManager->AddPanesToList(NULL, &lstSliders);
  CHECK(lstSliders.GetCount() == 1);
  if (lstSliders.IsEmpty()) return;
  CPaneDivider* pInner = (CPaneDivider*)lstSliders.GetHead();
  CHECK(!pInner->IsDefault() && pInner->IsHorizontal());
  CRect rSearch;
  files.GetWindowRect(rFiles);
  search.GetWindowRect(rSearch);
  pInner->GetWindowRect(rDivider);
  TestLog("row: files %d..%d, divider %d..%d, search %d..%d", rFiles.top, rFiles.bottom, rDivider.top,
          rDivider.bottom, rSearch.top, rSearch.bottom);
  CHECK(rDivider.top == rFiles.bottom && rSearch.top == rDivider.bottom);
  CHECK(Near(files.GetLastPercentInPaneContainer(), 50));
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fppanetest-dividers.bmp"));

  // Dragged down, the inner divider gives length to the upper pane.
  int nFiles = rFiles.Height(), nSearch = rSearch.Height();
  DragDivider(pInner, 0, 40);
  files.GetWindowRect(rFiles);
  search.GetWindowRect(rSearch);
  TestLog("after drag: files %d, search %d", rFiles.Height(), rSearch.Height());
  CHECK(Near(rFiles.Height(), nFiles + 40) && Near(rSearch.Height(), nSearch - 40));
  int nMin, nMax, nStep;
  pManager = files.GetPaneContainerManager();
  pManager->GetMinMaxOffset(pInner, nMin, nMax, nStep);
  CHECK(nMin < 0 && nMax > 0 && nMax == rSearch.Height() - 24);

  // A set share.
  files.SetLastPercentInPaneContainer(25);
  TestPump();
  TestLog("files share %d", files.GetLastPercentInPaneContainer());
  CHECK(Near(files.GetLastPercentInPaneContainer(), 25, 1));

  search.DockToFrameWindow(CBRS_ALIGN_LEFT);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(search.GetPaneContainerManager() != files.GetPaneContainerManager());
}

// ---------------------------------------------------------------------
// Several panes in one floating frame

/// Floats a pane, puts another beside it in its frame, drags the divider,
/// hides one, takes one out, and docks the frame.
/// @param pFrame the frame that holds the panes.
static void TestMultiPaneFrame(CMainFrame* pFrame) {
  TestLog("multi-pane frame...");
  CDockablePane& search = pFrame->m_wndSearch;
  CDockablePane& files = pFrame->m_wndFiles;
  CWnd* pMini = Float(&search, CPoint(300, 150));
  CMultiPaneFrameWnd* pMulti = DYNAMIC_DOWNCAST(CMultiPaneFrameWnd, pMini);
  CHECK(pMulti != NULL && search.GetCaptionHeight() == 0);
  if (pMulti == NULL) return;
  CHECK(pMulti->GetPaneCount() == 1);

  // A second pane goes below the first, and both show their captions.
  CHECK(files.DockToWindow(&search, CBRS_ALIGN_BOTTOM));
  TestPump();
  CHECK(pMulti->GetPaneCount() == 2 && !pMulti->IsHorizontalLayout());
  CHECK(files.IsFloating() && (CWnd*)files.GetParentMiniFrame() == pMulti && !files.IsDocked());
  CHECK(search.GetCaptionHeight() > 0 && files.GetCaptionHeight() > 0);
  CRect rSearch, rFiles, rDivider;
  search.GetWindowRect(rSearch);
  files.GetWindowRect(rFiles);
  TestLog("multi: search %d..%d, files %d..%d", rSearch.top, rSearch.bottom, rFiles.top, rFiles.bottom);
  CHECK(rFiles.top == rSearch.bottom + CMultiPaneFrameWnd::m_nDividerWidth && rFiles.left == rSearch.left);
  TestSaveWindowBitmap(pMulti->m_hWnd, _T("fppanetest-multipane.bmp"));

  // The divider moves with the mouse.
  CHECK(pMulti->GetDividerRect(0, rDivider));
  CPoint pt = rDivider.CenterPoint();
  pMulti->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pMulti->SendMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(pt.x, pt.y + 20));
  pMulti->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y + 20));
  CRect rSearch2;
  search.GetWindowRect(rSearch2);
  CHECK(rSearch2.Height() == rSearch.Height() + 20);

  // A hidden pane gives its room to the other; the frame stays.
  files.ShowPane(FALSE, FALSE, FALSE);
  TestPump();
  CRect rClient;
  pMulti->GetClientRect(rClient);
  search.GetWindowRect(rSearch2);
  CHECK(pMulti->IsWindowVisible() && rSearch2.Height() == rClient.Height());
  files.ShowPane(TRUE, FALSE, FALSE);
  TestPump();

  // A pane that floats on its own leaves the frame.
  files.FloatPane(CRect(CPoint(500, 300), CSize(150, 100)));
  TestPump();
  CHECK(pMulti->GetPaneCount() == 1 && files.IsFloating() && (CWnd*)files.GetParentMiniFrame() != pMulti);
  CHECK(search.GetCaptionHeight() == 0);

  // Docking the frame docks all of its panes.
  CHECK(files.DockToWindow(&search, CBRS_ALIGN_RIGHT));
  TestPump();
  CHECK(pMulti->GetPaneCount() == 2 && pMulti->IsHorizontalLayout());

  // The saved layout keeps the shared frame: both panes come back in one.
  CDockingManager* pManager = pFrame->GetDockingManager();
  const LPCTSTR kSharedKey = _T("Software\\clang-retro\\fppanetest-shared");
  CHECK(pManager->SaveState(kSharedKey, 4));
  BOOL bWasDocked = FALSE;
  pMulti->DockPane(bWasDocked);
  pFrame->RecalcLayout();
  TestPump();
  CHECK(search.IsDocked() && files.IsDocked());
  CHECK(pManager->LoadState(kSharedKey, 4));
  TestPump();
  pMulti = DYNAMIC_DOWNCAST(CMultiPaneFrameWnd, search.GetParentMiniFrame());
  TestLog("shared frame after load: %d panes", pMulti != NULL ? pMulti->GetPaneCount() : 0);
  CHECK(pMulti != NULL && (CWnd*)files.GetParentMiniFrame() == pMulti);
  if (pMulti == NULL) return;
  CHECK(pMulti->GetPaneCount() == 2 && pMulti->IsHorizontalLayout());

  pMulti->DockPane(bWasDocked);  // destroys the frame
  pFrame->RecalcLayout();
  TestPump();
  CHECK(search.IsDocked() && files.IsDocked() && !search.IsFloating() && !files.IsFloating());
  TestLog("docked: search side %lx, files side %lx", search.GetCurrentAlignment(), files.GetCurrentAlignment());
  CHECK(files.GetCurrentAlignment() == search.GetCurrentAlignment());

  search.DockToFrameWindow(CBRS_ALIGN_LEFT);
  files.DockToFrameWindow(CBRS_ALIGN_RIGHT);
  pFrame->RecalcLayout();
  TestPump();
}

// ---------------------------------------------------------------------

class CTestApp : public CWinAppEx {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("fppanetest.log"));
    CWinAppEx::InitInstance();
    ::InitCommonControls();
    CMainFrame* pFrame = new CMainFrame;
    if (!pFrame->Create(NULL, _T("fppanetest"), WS_OVERLAPPEDWINDOW, CRect(0, 0, 640, 480))) {
      TestLog("Create failed");
      g_nFailures++;
      return FALSE;
    }
    m_pMainWnd = pFrame;
    pFrame->ShowWindow(SW_SHOW);
    pFrame->UpdateWindow();
    pFrame->RecalcLayout();
    TestPump();

    TestPaneDialog(pFrame);
    TestSmartDocking(pFrame);
    TestDockState(pFrame);
    TestMultiPaneFrame(pFrame);
    TestPaneDividers(pFrame);
    TestReBar();

    pFrame->DestroyWindow();
    m_pMainWnd = NULL;
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinAppEx::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
