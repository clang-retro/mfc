// fppanetest.cpp - the Feature Pack's docking parts that fpframetest does
// not reach: CPaneDialog, and smart docking with its markers.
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
