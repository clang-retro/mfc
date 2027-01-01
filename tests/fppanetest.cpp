// fppanetest.cpp - the Feature Pack's docking parts that fpframetest does
// not reach: CPaneDialog.
#include <afxwinappex.h>
#include <afxcontrolbars.h>
#include "testutil.h"
#include "fppanetest.h"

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
