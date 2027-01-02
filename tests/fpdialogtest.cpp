// fpdialogtest.cpp - the Feature Pack's own dialogs and the managers
// behind them: user tools, the Windows dialog of an MDI frame, the key
// map, the keyboard manager's state, the mouse property page and the
// image editor.
#include <afxwinappex.h>
#include <afxcontrolbars.h>
#include <afxmdichildwndex.h>
#include <afxvslistbox.h>
#include "testutil.h"
#include "fpdialogtest.h"

// The registry path that the tests keep their settings in.
static const TCHAR kProfile[] = _T("Software\\clang-retro\\fpdialogtest\\");

// A tool that counts its runs and starts nothing.
class CTestTool : public CUserTool {
  DECLARE_SERIAL(CTestTool)
public:
  static int s_nInvoked;
  static UINT s_nLastCmd;
  virtual BOOL Invoke() {
    s_nInvoked++;
    s_nLastCmd = GetCommandId();
    return TRUE;
  }
};
IMPLEMENT_SERIAL(CTestTool, CUserTool, 1)
int CTestTool::s_nInvoked = 0;
UINT CTestTool::s_nLastCmd = 0;

class CMainFrame : public CMDIFrameWndEx {
public:
  DECLARE_DYNAMIC(CMainFrame)
};
IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWndEx)

// A dialog runs its script from this timer: a modal dialog shows when
// its queue is empty, and the timer comes only then.
static const UINT_PTR kScriptTimer = 77;
static BOOL IsScriptTimer(CWnd* pWnd, UINT message, WPARAM wParam) {
  if (message != WM_TIMER || wParam != kScriptTimer) return FALSE;
  pWnd->KillTimer(kScriptTimer);
  return TRUE;
}

// Paints a window and its controls, then saves its picture.
static void SnapWindow(CWnd* pWnd, LPCTSTR lpszName) { TestSnapWindow(pWnd->m_hWnd, lpszName); }

// The popup of the frame's menu whose title is lpszTitle.
static CMenu* FindPopup(CWnd* pFrame, LPCTSTR lpszTitle) {
  CMenu* pMenu = pFrame->GetMenu();
  for (int i = 0; pMenu != NULL && i < (int)pMenu->GetMenuItemCount(); i++) {
    CString str;
    pMenu->GetMenuString(i, str, MF_BYPOSITION);
    if (str == lpszTitle) return pMenu->GetSubMenu(i);
  }
  return NULL;
}

// The position of nID in pMenu, or -1.
static int FindItem(CMenu* pMenu, UINT nID) {
  for (int i = 0; i < (int)pMenu->GetMenuItemCount(); i++)
    if (pMenu->GetMenuItemID(i) == nID) return i;
  return -1;
}

// The menu's items as "Label;Label;...", for compact checks.
static CString MenuText(CMenu* pMenu) {
  CString str;
  for (int i = 0; i < (int)pMenu->GetMenuItemCount(); i++) {
    CString strItem;
    pMenu->GetMenuString(i, strItem, MF_BYPOSITION);
    if (i > 0) str += _T(";");
    str += strItem;
  }
  return str;
}

// ---------------------------------------------------------------------
// User tools

static void TestUserTools(CMainFrame* pFrame) {
  TestLog("-- user tools");
  CWinAppEx* pApp = (CWinAppEx*)AfxGetApp();
  pApp->EnableUserTools(ID_TOOLS_ENTRY, ID_USER_TOOL1, ID_USER_TOOL3, RUNTIME_CLASS(CTestTool));
  CUserToolsManager* pManager = afxUserToolsManager;
  CHECK(pManager != NULL && pManager->GetMaxTools() == 3 && pManager->GetToolsEntryCmd() == ID_TOOLS_ENTRY);
  if (pManager == NULL) return;
  CHECK(pManager->IsUserToolCmd(ID_USER_TOOL2) && !pManager->IsUserToolCmd(ID_TOOLS_ENTRY));

  // Three tools fit; the fourth has no command ID.
  CUserTool* pNotepad = pManager->CreateNewTool();
  CUserTool* pCalc = pManager->CreateNewTool();
  CUserTool* pShell = pManager->CreateNewTool();
  CHECK(pNotepad != NULL && pCalc != NULL && pShell != NULL && pManager->CreateNewTool() == NULL);
  if (pNotepad == NULL || pCalc == NULL || pShell == NULL) return;
  CHECK(pNotepad->IsKindOf(RUNTIME_CLASS(CTestTool)));
  CHECK(pNotepad->GetCommandId() == ID_USER_TOOL1 && pShell->GetCommandId() == ID_USER_TOOL3);
  pNotepad->m_strLabel = _T("Notepad");
  pNotepad->SetCommand(_T("notepad.exe"));
  pNotepad->m_strArguments = _T("readme.txt");
  pCalc->m_strLabel = _T("Calculator");
  pCalc->SetCommand(_T("calc.exe"));
  pShell->m_strLabel = _T("Shell");
  pShell->SetCommand(_T("cmd.exe"));
  pShell->m_strInitialDirectory = _T("C:\\");

  // The order moves; the command IDs stay with their tools.
  CHECK(pManager->MoveToolUp(pCalc) && !pManager->MoveToolUp(pCalc));
  CHECK(pManager->MoveToolDown(pNotepad) && !pManager->MoveToolDown(pNotepad));
  CHECK(pManager->GetUserTools().GetHead() == pCalc && pManager->GetUserTools().GetTail() == pNotepad);
  CHECK(pManager->FindTool(ID_USER_TOOL2) == pCalc);

  // The Tools menu shows the tools in place of the dummy.
  CMenu* pTools = FindPopup(pFrame, _T("&Tools"));
  CHECK(pTools != NULL);
  if (pTools == NULL) return;
  pFrame->SendMessage(WM_INITMENUPOPUP, (WPARAM)pTools->m_hMenu, 2);
  CString strMenu = MenuText(pTools);
  TestLog("tools menu: %s", (LPCSTR)CStringA(strMenu));
  CHECK(strMenu == _T("&Options...;;Calculator;Shell;Notepad"));
  CHECK(FindItem(pTools, ID_TOOLS_ENTRY) < 0 && FindItem(pTools, ID_USER_TOOL1) == 4);
  CHECK(!(pTools->GetMenuState(ID_USER_TOOL2, MF_BYCOMMAND) & MF_GRAYED));

  // A tool's command runs the tool.
  pFrame->SendMessage(WM_COMMAND, ID_USER_TOOL3);
  CHECK(CTestTool::s_nInvoked == 1 && CTestTool::s_nLastCmd == ID_USER_TOOL3);

  // The settings keep the tools and their order.
  CHECK(pManager->SaveState(kProfile));
  CHECK(pManager->RemoveTool(pShell) && !pManager->RemoveTool(pShell));
  pFrame->SendMessage(WM_INITMENUPOPUP, (WPARAM)pTools->m_hMenu, 2);
  CHECK(MenuText(pTools) == _T("&Options...;;Calculator;Notepad"));
  CHECK(pManager->LoadState(kProfile));
  CHECK(pManager->GetUserTools().GetCount() == 3);
  CUserTool* pFirst = (CUserTool*)pManager->GetUserTools().GetHead();
  CUserTool* pLast = (CUserTool*)pManager->GetUserTools().GetTail();
  CHECK(pFirst->m_strLabel == _T("Calculator") && pFirst->GetCommandId() == ID_USER_TOOL2);
  CHECK(pLast->m_strLabel == _T("Notepad") && pLast->GetCommand() == _T("notepad.exe") &&
        pLast->m_strArguments == _T("readme.txt"));
  CUserTool* pLoadedShell = pManager->FindTool(ID_USER_TOOL3);
  CHECK(pLoadedShell != NULL && pLoadedShell->m_strInitialDirectory == _T("C:\\"));

  // The Customize window's Tools tab edits the tools.
  CMFCToolBarsCustomizeDialog* pDlg = new CMFCToolBarsCustomizeDialog(pFrame, TRUE);
  CHECK(pDlg->Create());
  TestPump();
  CTabCtrl* pTabs = (CTabCtrl*)pDlg->GetDlgItem(120);
  // Commands, Toolbars, Tools, then at least Menu and Options.
  CHECK(pTabs != NULL && pTabs->GetItemCount() >= 5);
  if (pTabs != NULL) {
    TCHAR szTab[16] = {0};
    TCITEM item;
    item.mask = TCIF_TEXT;
    item.pszText = szTab;
    item.cchTextMax = 16;
    pTabs->GetItem(2, &item);
    CHECK(CString(szTab) == _T("Tools"));
  }
  pDlg->SetActiveTab(2);
  TestPump();
  CVSListBox* pList = DYNAMIC_DOWNCAST(CVSListBox, CWnd::FromHandlePermanent(pDlg->GetDlgItem(131)->m_hWnd));
  CHECK(pDlg->GetActiveTab() == 2 && pList != NULL && pDlg->GetDlgItem(131)->IsWindowVisible());
  if (pList != NULL) {
    CHECK(pList->GetCount() == 3 && pList->GetItemText(0) == _T("Calculator"));
    pList->SelectItem(2);
    CString strCommand;
    pDlg->GetDlgItemText(133, strCommand);
    TestLog("selected tool command: %s", (LPCSTR)CStringA(strCommand));
    CHECK(strCommand == _T("notepad.exe"));
    pDlg->SetDlgItemText(135, _T("--help"));
    CHECK(pManager->FindTool(ID_USER_TOOL1)->m_strArguments == _T("--help"));
  }
  SnapWindow(pDlg, _T("fpdialogtest-tools.bmp"));
  pDlg->DestroyWindow();
  TestPump();
}

// ---------------------------------------------------------------------
// The Windows dialog

// A Windows dialog that runs a script of clicks once it shows.
class CTestWindowsDialog : public CMFCWindowsManagerDialog {
public:
  enum { kActivateSecond, kCloseTwo };
  int m_nScript, m_nCountAtStart, m_nCountAfter;
  CString m_strActiveAtStart;
  CTestWindowsDialog(CMDIFrameWndEx* pFrame, int nScript)
      : CMFCWindowsManagerDialog(pFrame, TRUE), m_nScript(nScript), m_nCountAtStart(-1), m_nCountAfter(-1) {}
  virtual BOOL OnInitDialog() {
    CMFCWindowsManagerDialog::OnInitDialog();
    m_nCountAtStart = GetWindowCount();
    int iSel = -1;
    if (m_wndList.GetSelCount() == 1) m_wndList.GetSelItems(1, &iSel);
    if (iSel >= 0) m_wndList.GetText(iSel, m_strActiveAtStart);
    SetTimer(kScriptTimer, 10, NULL);
    return TRUE;
  }
  virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
    if (!IsScriptTimer(this, message, wParam)) return CMFCWindowsManagerDialog::WindowProc(message, wParam, lParam);
    SnapWindow(this, _T("fpdialogtest-windows.bmp"));
    m_wndList.SetSel(-1, FALSE);
    if (m_nScript == kActivateSecond) {
      m_wndList.SetSel(1, TRUE);
      SendMessage(WM_COMMAND, MAKEWPARAM(kList, LBN_SELCHANGE), (LPARAM)m_wndList.m_hWnd);
      CHECK(GetDlgItem(101)->IsWindowEnabled());
      SendMessage(WM_COMMAND, MAKEWPARAM(101, BN_CLICKED), (LPARAM)GetDlgItem(101)->m_hWnd);
    } else {
      m_wndList.SetSel(0, TRUE);
      m_wndList.SetSel(2, TRUE);
      SendMessage(WM_COMMAND, MAKEWPARAM(kList, LBN_SELCHANGE), (LPARAM)m_wndList.m_hWnd);
      // Two windows selected: no Activate, but Close.
      CHECK(!GetDlgItem(101)->IsWindowEnabled() && GetDlgItem(103)->IsWindowEnabled());
      SendMessage(WM_COMMAND, MAKEWPARAM(103, BN_CLICKED), (LPARAM)GetDlgItem(103)->m_hWnd);
      m_nCountAfter = GetWindowCount();
      EndDialog(IDCANCEL);
    }
    return 0;
  }
  enum { kList = 100 };
};

// Closes the window that has the title "Windows", from a timer in the
// frame's modal loop.
static int s_nWindowsDlgSeen = 0;
static void CALLBACK CloseWindowsDialog(HWND, UINT, UINT_PTR nIDEvent, DWORD) {
  HWND hDlg = ::GetActiveWindow();
  TCHAR szTitle[64] = {0};
  if (hDlg != NULL) ::GetWindowText(hDlg, szTitle, 64);
  if (lstrcmp(szTitle, _T("Windows")) != 0) return;
  s_nWindowsDlgSeen++;
  ::KillTimer(NULL, nIDEvent);
  ::SendMessage(hDlg, WM_COMMAND, IDCANCEL, 0);
}

static void TestWindowsDialog(CMainFrame* pFrame) {
  TestLog("-- windows dialog");
  static const LPCTSTR titles[] = {_T("Alpha"), _T("Beta"), _T("Gamma")};
  CMDIChildWndEx* children[3];
  for (int i = 0; i < 3; i++) {
    children[i] = new CMDIChildWndEx;
    children[i]->Create(NULL, titles[i], WS_CHILD | WS_VISIBLE | WS_OVERLAPPEDWINDOW, CFrameWnd::rectDefault, pFrame);
  }
  TestPump();
  CHECK(pFrame->MDIGetActive() == children[2]);

  // The Window menu gets the dialog's item.
  pFrame->EnableWindowsDialog(ID_WINDOWS_MANAGER, _T("&Windows..."), TRUE);
  CMenu* pWindow = FindPopup(pFrame, _T("&Window"));
  CHECK(pWindow != NULL);
  if (pWindow != NULL) {
    int nBefore = pWindow->GetMenuItemCount();
    pFrame->SendMessage(WM_INITMENUPOPUP, (WPARAM)pWindow->m_hMenu, 3);
    pFrame->SendMessage(WM_INITMENUPOPUP, (WPARAM)pWindow->m_hMenu, 3);  // added once
    CHECK(FindItem(pWindow, ID_WINDOWS_MANAGER) >= 0 && (int)pWindow->GetMenuItemCount() == nBefore + 1);
  }
  // No Window menu item on other menus.
  CMenu* pEdit = FindPopup(pFrame, _T("&Edit"));
  pFrame->SendMessage(WM_INITMENUPOPUP, (WPARAM)pEdit->m_hMenu, 1);
  CHECK(FindItem(pEdit, ID_WINDOWS_MANAGER) < 0);

  // The item's command shows the dialog.
  ::SetTimer(NULL, 0, 50, CloseWindowsDialog);
  pFrame->SendMessage(WM_COMMAND, ID_WINDOWS_MANAGER);
  CHECK(s_nWindowsDlgSeen == 1);

  // Activate the second window.
  {
    CTestWindowsDialog dlg(pFrame, CTestWindowsDialog::kActivateSecond);
    CHECK(dlg.DoModal() == IDOK);
    TestLog("windows: %d, active at start %s", dlg.m_nCountAtStart, (LPCSTR)CStringA(dlg.m_strActiveAtStart));
    CHECK(dlg.m_nCountAtStart == 3 && dlg.m_strActiveAtStart == _T("Gamma"));
  }
  TestPump();
  CMDIChildWnd* pActive = pFrame->MDIGetActive();
  CString strActive;
  if (pActive != NULL) pActive->GetWindowText(strActive);
  TestLog("active after Activate: %s", (LPCSTR)CStringA(strActive));
  CHECK(strActive == _T("Beta"));

  // Close two windows at once.
  {
    CTestWindowsDialog dlg(pFrame, CTestWindowsDialog::kCloseTwo);
    CHECK(dlg.DoModal() == IDCANCEL);
    CHECK(dlg.m_nCountAfter == 1);
  }
  TestPump();
  int nLeft = 0;
  for (HWND h = ::GetWindow(pFrame->m_hWndMDIClient, GW_CHILD); h != NULL; h = ::GetWindow(h, GW_HWNDNEXT)) nLeft++;
  CHECK(nLeft == 1);
  pActive = pFrame->MDIGetActive();
  if (pActive != NULL) pActive->DestroyWindow();
  TestPump();
}

// ---------------------------------------------------------------------
// The key map and the keyboard manager

class CTestKeyMapDialog : public CMFCKeyMapDialog {
public:
  int m_nCategories, m_nItems, m_nPrintHeight;
  CString m_strNewKeys, m_strNewDescription, m_strCopyKeys, m_strClipboard, m_strFirstSorted;
  CTestKeyMapDialog(CFrameWnd* pFrame)
      : CMFCKeyMapDialog(pFrame, TRUE), m_nCategories(0), m_nItems(0), m_nPrintHeight(0) {}

  // The row of a command's text, or -1.
  int FindRow(LPCTSTR lpszCommand) {
    for (int i = 0; i < m_KeymapList.GetItemCount(); i++)
      if (m_KeymapList.GetItemText(i, 0) == lpszCommand) return i;
    return -1;
  }
  virtual BOOL OnInitDialog() {
    CMFCKeyMapDialog::OnInitDialog();
    m_nCategories = m_wndCategoryList.GetCount();
    int iFile = m_wndCategoryList.FindStringExact(-1, _T("File"));
    m_wndCategoryList.SetCurSel(iFile);
    SendMessage(WM_COMMAND, MAKEWPARAM(101, CBN_SELCHANGE), (LPARAM)m_wndCategoryList.m_hWnd);
    m_nItems = m_KeymapList.GetItemCount();
    int iNew = FindRow(_T("New"));
    if (iNew >= 0) {
      m_strNewKeys = m_KeymapList.GetItemText(iNew, 1);
      m_strNewDescription = m_KeymapList.GetItemText(iNew, 2);
    }
    int iEdit = m_wndCategoryList.FindStringExact(-1, _T("Edit"));
    m_wndCategoryList.SetCurSel(iEdit);
    SendMessage(WM_COMMAND, MAKEWPARAM(101, CBN_SELCHANGE), (LPARAM)m_wndCategoryList.m_hWnd);
    int iCopy = FindRow(_T("Copy"));
    if (iCopy >= 0) m_strCopyKeys = m_KeymapList.GetItemText(iCopy, 1);

    // Copy puts the rows on the clipboard.
    CopyKeyMap();
    if (OpenClipboard()) {
#ifdef _UNICODE
      HGLOBAL h = ::GetClipboardData(CF_UNICODETEXT);
#else
      HGLOBAL h = ::GetClipboardData(CF_TEXT);
#endif
      if (h != NULL) {
        m_strClipboard = (LPCTSTR)::GlobalLock(h);
        ::GlobalUnlock(h);
      }
      ::CloseClipboard();
    }
    // A click on the Command header sorts the rows; a second click turns
    // the order round.
    NMLISTVIEW nm;
    memset(&nm, 0, sizeof(nm));
    nm.hdr.hwndFrom = m_KeymapList.m_hWnd;
    nm.hdr.idFrom = 102;
    nm.hdr.code = LVN_COLUMNCLICK;
    nm.iSubItem = 0;
    LRESULT lResult;
    OnColumnClick(&nm.hdr, &lResult);  // the same column again: descending
    m_strFirstSorted = m_KeymapList.GetItemText(0, 0);

    // A printed row has a height.
    CClientDC dcScreen(this);
    CDC dc;
    dc.CreateCompatibleDC(&dcScreen);
    m_nPrintHeight = OnPrintItem(dc, 0, 0, 600, TRUE);
    SetTimer(kScriptTimer, 10, NULL);
    return TRUE;
  }
  virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
    if (!IsScriptTimer(this, message, wParam)) return CMFCKeyMapDialog::WindowProc(message, wParam, lParam);
    SnapWindow(this, _T("fpdialogtest-keymap.bmp"));
    EndDialog(IDCANCEL);
    return 0;
  }
};

static void TestKeyMap(CMainFrame* pFrame) {
  TestLog("-- key map");
  CTestKeyMapDialog dlg(pFrame);
  dlg.DoModal();
  TestLog("categories %d, file items %d, New keys '%s' description '%s', Copy keys '%s', first sorted '%s'",
          dlg.m_nCategories, dlg.m_nItems, (LPCSTR)CStringA(dlg.m_strNewKeys),
          (LPCSTR)CStringA(dlg.m_strNewDescription), (LPCSTR)CStringA(dlg.m_strCopyKeys),
          (LPCSTR)CStringA(dlg.m_strFirstSorted));
  CHECK(dlg.m_nCategories >= 5);  // File, Edit, Tools, Window, All Commands
  CHECK(dlg.m_nItems == 3);       // New, Open and Exit (not the separator)
  CHECK(dlg.m_strNewKeys == _T("Ctrl+N"));
  CHECK(dlg.m_strNewDescription == _T("Create a new document"));
  // Two keys send Copy: the delimiter joins them.
  CHECK(dlg.m_strCopyKeys.Find(_T("Ctrl+C")) == 0 && dlg.m_strCopyKeys.Find(_T("; Ctrl+")) > 0);
  CHECK(dlg.m_strClipboard.Find(_T("Command\tKeys\tDescription\r\n")) == 0);
  CHECK(dlg.m_strClipboard.Find(_T("Paste\tCtrl+V\tInsert the clipboard contents")) > 0);
  CHECK(dlg.m_strFirstSorted == _T("Paste"));
  CHECK(dlg.m_nPrintHeight > 0);
}

static void TestKeyboardState(CMainFrame* pFrame) {
  TestLog("-- keyboard manager state");
  CWinAppEx* pApp = (CWinAppEx*)AfxGetApp();
  pApp->InitKeyboardManager();
  CKeyboardManager* pKeys = afxKeyboardManager;
  CHECK(pKeys != NULL);
  if (pKeys == NULL) return;
  CString str;
  CHECK(CKeyboardManager::FindDefaultAccelerator(ID_FILE_NEW, str, pFrame, TRUE) && str == _T("Ctrl+N"));

  // New keys for the frame.
  ACCEL accel[] = {{FVIRTKEY | FCONTROL, 'K', ID_FILE_NEW}, {FVIRTKEY | FALT, 'P', ID_EDIT_PASTE}};
  CHECK(pKeys->UpdateAccelTable(NULL, accel, 2, pFrame));
  CHECK(CKeyboardManager::FindDefaultAccelerator(ID_FILE_NEW, str, pFrame, TRUE) && str == _T("Ctrl+K"));
  CHECK(!CKeyboardManager::FindDefaultAccelerator(ID_FILE_OPEN, str, pFrame, TRUE));
  CHECK(CKeyboardManager::IsKeyHandled('P', FVIRTKEY | FALT, pFrame, TRUE));

  // The settings keep them; a reset gives the resource's keys again.
  CHECK(pKeys->SaveState(kProfile, pFrame));
  pKeys->ResetAll();
  CHECK(CKeyboardManager::FindDefaultAccelerator(ID_FILE_NEW, str, pFrame, TRUE) && str == _T("Ctrl+N"));
  CHECK(pKeys->LoadState(kProfile, pFrame));
  CHECK(CKeyboardManager::FindDefaultAccelerator(ID_FILE_NEW, str, pFrame, TRUE) && str == _T("Ctrl+K"));
  pKeys->ResetAll();
  CHECK(CKeyboardManager::FindDefaultAccelerator(ID_FILE_OPEN, str, pFrame, TRUE) && str == _T("Ctrl+O"));
}

// ---------------------------------------------------------------------
// The mouse property page

static void TestMousePage(CMainFrame* pFrame) {
  TestLog("-- mouse page");
  CWinAppEx* pApp = (CWinAppEx*)AfxGetApp();
  pApp->InitMouseManager();
  CMouseManager* pMouse = afxMouseManager;
  CHECK(pMouse != NULL);
  if (pMouse == NULL) return;
  CHECK(pMouse->AddView(1, _T("Drawing")) && pMouse->AddView(2, _T("Outline")) && !pMouse->AddView(3, _T("Outline")));
  pMouse->SetCommandForDblClk(1, ID_FILE_NEW);

  CMFCMousePropertyPage page;
  page.SetParentFrame(pFrame);
  CPropertySheet sheet(_T("Options"));
  sheet.AddPage(&page);
  CHECK(sheet.Create(pFrame, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE));
  TestPump();
  CHECK(page.m_hWnd != NULL);
  if (page.m_hWnd == NULL) return;
  CListBox* pViews = (CListBox*)page.GetDlgItem(101);
  CListBox* pCommands = (CListBox*)page.GetDlgItem(102);
  CHECK(pViews->GetCount() == 2 && pCommands->GetCount() > 4);

  // The Drawing view shows its double-click command.
  int iDrawing = pViews->FindStringExact(-1, _T("Drawing"));
  pViews->SetCurSel(iDrawing);
  page.SendMessage(WM_COMMAND, MAKEWPARAM(101, LBN_SELCHANGE), (LPARAM)pViews->m_hWnd);
  int iSel = pCommands->GetCurSel();
  CHECK(iSel >= 0 && pCommands->GetItemData(iSel) == ID_FILE_NEW);
  CString strDescription;
  page.GetDlgItemText(103, strDescription);
  CHECK(strDescription == _T("Create a new document"));
  SnapWindow(&sheet, _T("fpdialogtest-mouse.bmp"));

  // Another command becomes the view's double-click command.
  for (int i = 0; i < pCommands->GetCount(); i++)
    if (pCommands->GetItemData(i) == ID_EDIT_COPY) pCommands->SetCurSel(i);
  page.SendMessage(WM_COMMAND, MAKEWPARAM(102, LBN_SELCHANGE), (LPARAM)pCommands->m_hWnd);
  CHECK(pMouse->GetViewDblClickCommand(1) == ID_EDIT_COPY);
  // "<None>" takes it away.
  pCommands->SetCurSel(0);
  page.SendMessage(WM_COMMAND, MAKEWPARAM(102, LBN_SELCHANGE), (LPARAM)pCommands->m_hWnd);
  CHECK(pMouse->GetViewDblClickCommand(1) == 0);
  // The Outline view has no command.
  pViews->SetCurSel(pViews->FindStringExact(-1, _T("Outline")));
  page.SendMessage(WM_COMMAND, MAKEWPARAM(101, LBN_SELCHANGE), (LPARAM)pViews->m_hWnd);
  CHECK(pCommands->GetCurSel() == 0);
  sheet.DestroyWindow();
  TestPump();
}

// ---------------------------------------------------------------------
// The image editor

class CTestImageDialog : public CMFCImageEditorDialog {
public:
  CTestImageDialog(CBitmap* pBitmap, CWnd* pParent) : CMFCImageEditorDialog(pBitmap, pParent) {}

  // The mouse drags in the paint area from pixel (x1, y1) to (x2, y2).
  void Drag(int x1, int y1, int x2, int y2) {
    CWnd* pArea = GetDlgItem(140);
    CPoint pt1 = PixelToPoint(x1, y1), pt2 = PixelToPoint(x2, y2);
    pArea->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt1.x, pt1.y));
    pArea->SendMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM((pt1.x + pt2.x) / 2, (pt1.y + pt2.y) / 2));
    pArea->SendMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(pt2.x, pt2.y));
    pArea->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt2.x, pt2.y));
  }
  void Click(int x, int y) { Drag(x, y, x, y); }
  // Clicks the dialog's button nID.
  void Button(UINT nID) { SendMessage(WM_COMMAND, MAKEWPARAM(nID, BN_CLICKED), (LPARAM)GetDlgItem(nID)->m_hWnd); }

  virtual BOOL OnInitDialog() {
    CMFCImageEditorDialog::OnInitDialog();
    SetTimer(kScriptTimer, 10, NULL);
    return TRUE;
  }
  virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
    if (IsScriptTimer(this, message, wParam)) {
      RunScript();
      return 0;
    }
    return CMFCImageEditorDialog::WindowProc(message, wParam, lParam);
  }
  // Draws with each tool, once the dialog shows.
  void RunScript() {
    const COLORREF red = RGB(255, 0, 0), blue = RGB(0, 0, 255), green = RGB(0, 128, 0), gray = RGB(192, 192, 192);
    CHECK(GetImageSize() == CSize(16, 16) && GetPixel(0, 0) == RGB(255, 255, 255));

    // The pen draws a pixel; a drag draws a line with no gaps.
    SetColor(red);
    Button(110);
    CHECK(GetMode() == IMAGE_EDIT_MODE_PEN);
    Click(2, 3);
    CHECK(GetPixel(2, 3) == red && GetPixel(3, 3) == RGB(255, 255, 255));
    Drag(4, 0, 4, 6);
    CHECK(GetPixel(4, 0) == red && GetPixel(4, 3) == red && GetPixel(4, 6) == red);

    // Fill changes the white area round the red pixels.
    SetColor(blue);
    Button(111);
    Click(10, 10);
    CHECK(GetPixel(0, 0) == blue && GetPixel(15, 15) == blue && GetPixel(2, 3) == red);

    // The palette gives the color.
    CWnd* pPalette = GetDlgItem(120);
    CMFCColorBar* pBar = DYNAMIC_DOWNCAST(CMFCColorBar, CWnd::FromHandlePermanent(pPalette->m_hWnd));
    CHECK(pBar != NULL);
    if (pBar != NULL) {
      pBar->SetColor(green);
      SendMessage(WM_COMMAND, MAKEWPARAM(120, BN_CLICKED), (LPARAM)pBar->m_hWnd);
      CHECK(GetColor() == green);
    }
    // A line, then a rectangle.
    Button(112);
    Drag(0, 15, 15, 15);
    CHECK(GetPixel(0, 15) == green && GetPixel(8, 15) == green && GetPixel(15, 15) == green);
    Button(113);
    Drag(8, 8, 12, 11);
    CHECK(GetPixel(8, 8) == green && GetPixel(12, 11) == green && GetPixel(12, 8) == green && GetPixel(10, 10) == blue);
    // Pick takes the color of a pixel.
    Button(115);
    Click(2, 3);
    CHECK(GetColor() == red);
    SnapWindow(this, _T("fpdialogtest-image.bmp"));

    // Clear, then one pixel that OK keeps.
    Button(130);
    CHECK(GetPixel(0, 0) == gray && GetPixel(2, 3) == gray);
    SetMode(IMAGE_EDIT_MODE_PEN);
    SetColor(RGB(0, 0, 0));
    Click(5, 5);
    PostMessage(WM_COMMAND, IDOK);
  }
};

static void TestImageEditor(CMainFrame* pFrame) {
  TestLog("-- image editor");
  CWindowDC dcScreen(NULL);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&dcScreen, 16, 16);
  CDC dc;
  dc.CreateCompatibleDC(&dcScreen);
  CBitmap* pOld = dc.SelectObject(&bmp);
  dc.FillSolidRect(0, 0, 16, 16, RGB(255, 255, 255));
  dc.SelectObject(pOld);

  CTestImageDialog dlg(&bmp, pFrame);
  CHECK(dlg.DoModal() == IDOK);
  pOld = dc.SelectObject(&bmp);
  CHECK(dc.GetPixel(5, 5) == RGB(0, 0, 0) && dc.GetPixel(0, 0) == RGB(192, 192, 192));
  dc.SelectObject(pOld);
}

// ---------------------------------------------------------------------

class CTestApp : public CWinAppEx {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("fpdialogtest.log"));
    CWinAppEx::InitInstance();
    ::InitCommonControls();
    CMainFrame* pFrame = new CMainFrame;
    if (!pFrame->LoadFrame(IDR_MAINFRAME, WS_OVERLAPPEDWINDOW)) {
      TestLog("LoadFrame failed");
      g_nFailures++;
      return FALSE;
    }
    m_pMainWnd = pFrame;
    pFrame->SetWindowPos(NULL, 0, 0, 640, 480, SWP_NOZORDER);
    pFrame->ShowWindow(SW_SHOW);
    pFrame->UpdateWindow();
    TestPump();

    TestUserTools(pFrame);
    TestWindowsDialog(pFrame);
    TestKeyMap(pFrame);
    TestKeyboardState(pFrame);
    TestMousePage(pFrame);
    TestImageEditor(pFrame);

    // The test's settings go.
    CSettingsStoreSP sp;
    sp.Create(FALSE, FALSE).DeleteKey(kProfile);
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
