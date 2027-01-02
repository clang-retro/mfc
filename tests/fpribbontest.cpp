// fpribbontest.cpp - the Feature Pack's ribbon: a CFrameWndEx with a
// ribbon in place of its menu (an application button, categories with
// panels of buttons, boxes, a gallery and a color button, a context
// category, the quick access toolbar) and a ribbon status bar; the
// commands the elements run, the state the frame's update handlers give
// them, panels collapsing as the frame narrows and dropping down from
// there, the ribbon minimized and a category dropping down from its tab;
// the key tips, the mini toolbar, the Customize window and the caption.
#include <afxwinappex.h>
#include <afxcontrolbars.h>
#include "fpribbontest.h"
#include "testutil.h"

static int g_nCmd[ID_CMD_LAST - ID_CMD_FIRST + 1];
static int Cmd(UINT nID) { return g_nCmd[nID - ID_CMD_FIRST]; }

// What the frame's timer does, while a popup runs its own loop.
static void (*g_pfnTimer)();
static const UINT kTimerID = 77;

class CMainFrame : public CFrameWndEx {
public:
  CMFCRibbonBar m_wndRibbon;
  CMFCRibbonApplicationButton m_MainButton;
  CMFCRibbonStatusBar m_wndStatusBar;
  CMFCRibbonCategory* m_pHome;
  CMFCRibbonCategory* m_pView;
  CMFCRibbonCategory* m_pPicture;
  BOOL m_bRuler;
  CMainFrame() : m_pHome(NULL), m_pView(NULL), m_pPicture(NULL), m_bRuler(FALSE) {}

protected:
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
  afx_msg void OnCmd(UINT nID) {
    g_nCmd[nID - ID_CMD_FIRST]++;
    if (nID == ID_RULER) m_bRuler = !m_bRuler;
  }
  afx_msg void OnUpdateCmd(CCmdUI* pCmdUI) {
    switch (pCmdUI->m_nID) {
      case ID_COPY: pCmdUI->Enable(FALSE); break;
      case ID_RULER: pCmdUI->SetCheck(m_bRuler); break;
      case ID_PANE1: pCmdUI->SetText(_T("Line 1")); break;
      default: pCmdUI->Enable(TRUE); break;
    }
  }
  afx_msg void OnTimer(UINT_PTR nIDEvent) {
    if (nIDEvent != kTimerID) return;
    KillTimer(kTimerID);
    void (*pfn)() = g_pfnTimer;
    g_pfnTimer = NULL;
    if (pfn != NULL) pfn();
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWndEx)
ON_WM_CREATE()
ON_WM_TIMER()
ON_COMMAND_RANGE(ID_CMD_FIRST, ID_CMD_LAST, OnCmd)
ON_UPDATE_COMMAND_UI_RANGE(ID_CMD_FIRST, ID_CMD_LAST, OnUpdateCmd)
END_MESSAGE_MAP()

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct) {
  if (CFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
  if (!m_wndRibbon.Create(this)) return -1;

  // The application button and its menu.
  m_MainButton.SetText(_T("\nf"));
  m_MainButton.SetToolTipText(_T("File"));
  m_wndRibbon.SetApplicationButton(&m_MainButton, CSize(45, 45));
  CMFCRibbonMainPanel* pMain =
      m_wndRibbon.AddMainCategory(_T("File"), IDB_SMALL, IDB_LARGE, CSize(16, 15), CSize(32, 30));
  pMain->Add(new CMFCRibbonButton(ID_NEWDOC, _T("&New"), 0, 0));
  pMain->AddRecentFilesList(_T("Recent Documents"));
  pMain->AddToBottom(new CMFCRibbonMainPanelButton(ID_EXIT, _T("E&xit"), 5));

  // Home: the clipboard, the font, options, styles.
  m_pHome = m_wndRibbon.AddCategory(_T("&Home"), IDB_SMALL, IDB_LARGE, CSize(16, 15), CSize(32, 30));
  CMFCRibbonPanel* pClip = m_pHome->AddPanel(_T("Clipboard"));
  CMFCRibbonButton* pPaste = new CMFCRibbonButton(ID_PASTE, _T("Paste\nV"), 5, 5);
  pPaste->SetDefaultCommand(TRUE);
  pPaste->AddSubItem(new CMFCRibbonButton(ID_PASTE, _T("Paste"), 5));
  pPaste->AddSubItem(new CMFCRibbonButton(ID_PASTE_SPECIAL, _T("Paste Special...")));
  pClip->Add(pPaste);
  pClip->Add(new CMFCRibbonButton(ID_CUT, _T("Cut\nX"), 3));
  pClip->Add(new CMFCRibbonButton(ID_COPY, _T("Copy\nC"), 4));
  pClip->EnableLaunchButton(ID_CLIP_LAUNCH);

  CMFCRibbonPanel* pFont = m_pHome->AddPanel(_T("Font"));
  CMFCRibbonComboBox* pSize = new CMFCRibbonComboBox(ID_SIZE, FALSE, 50, _T("Size"));
  pSize->AddItem(_T("8"));
  pSize->AddItem(_T("10"));
  pSize->AddItem(_T("12"));
  pSize->SelectItem(0);
  pFont->Add(pSize);
  CMFCRibbonButtonsGroup* pGroup = new CMFCRibbonButtonsGroup;
  pGroup->AddButton(new CMFCRibbonButton(ID_BOLD, _T(""), 0));
  pGroup->AddButton(new CMFCRibbonButton(ID_ITALIC, _T(""), 1));
  pGroup->AddButton(new CMFCRibbonButton(ID_UNDERLINE, _T(""), 2));
  pFont->Add(pGroup);
  CMFCRibbonColorButton* pColor = new CMFCRibbonColorButton(ID_COLOR, _T("Color"), 4);
  pColor->EnableAutomaticButton(_T("Automatic"), RGB(0, 0, 0));
  pColor->EnableOtherButton(_T("More Colors..."));
  pFont->Add(pColor);

  CMFCRibbonPanel* pOptions = m_pHome->AddPanel(_T("Options"));
  pOptions->Add(new CMFCRibbonCheckBox(ID_RULER, _T("Ruler")));
  CMFCRibbonEdit* pName = new CMFCRibbonEdit(ID_NAME, 70, _T("Name"));
  pName->SetEditText(_T("one"));
  pOptions->Add(pName);
  CMFCRibbonEdit* pCount = new CMFCRibbonEdit(ID_COUNT, 40, _T("Count"));
  pCount->EnableSpinButtons(0, 10);
  pCount->SetEditText(_T("5"));
  pOptions->Add(pCount);

  CMFCRibbonPanel* pStyles = m_pHome->AddPanel(_T("Styles"));
  CMFCRibbonGallery* pGallery = new CMFCRibbonGallery(ID_STYLES, _T("Styles"), 0, 0, IDB_SMALL, 16);
  pGallery->SetIconsInRow(3);
  pStyles->Add(pGallery);

  // View: a slider, a progress bar, a link, an undo button, a label.
  m_pView = m_wndRibbon.AddCategory(_T("&View"), IDB_SMALL, IDB_LARGE, CSize(16, 15), CSize(32, 30));
  CMFCRibbonPanel* pZoom = m_pView->AddPanel(_T("Zoom"));
  CMFCRibbonSlider* pSlider = new CMFCRibbonSlider(ID_ZOOM, 120);
  pSlider->SetZoomButtons();
  pSlider->SetRange(0, 200);
  pSlider->SetPos(100);
  pZoom->Add(pSlider);
  CMFCRibbonProgressBar* pProgress = new CMFCRibbonProgressBar(ID_PROGRESS, 120);
  pProgress->SetPos(40);
  pZoom->Add(pProgress);
  pZoom->Add(new CMFCRibbonLabel(_T("Zoom in and out")));
  CMFCRibbonPanel* pMore = m_pView->AddPanel(_T("More"));
  CMFCRibbonUndoButton* pUndo = new CMFCRibbonUndoButton(ID_UNDO, _T("Undo"), 1, 1);
  pUndo->AddUndoAction(_T("Typing"));
  pUndo->AddUndoAction(_T("Paste"));
  pMore->Add(pUndo);
  pMore->Add(new CMFCRibbonLinkCtrl(ID_LINK, _T("Help"), _T("")));

  // A context category, hidden until its context comes.
  m_pPicture = m_wndRibbon.AddContextCategory(_T("Format"), _T("Picture Tools"), ID_CONTEXT_PICTURE,
                                              AFX_CategoryColor_Orange, IDB_SMALL, IDB_LARGE, CSize(16, 15),
                                              CSize(32, 30));
  m_pPicture->AddPanel(_T("Size"))->Add(new CMFCRibbonButton(ID_PICTURE_CROP, _T("Crop"), 3, 3));

  m_wndRibbon.AddToTabs(new CMFCRibbonButton(ID_ABOUT, _T(""), 2));

  CMFCRibbonQuickAccessToolBarDefaultState qat;
  qat.AddCommand(ID_NEWDOC);
  qat.AddCommand(ID_CUT);
  qat.AddCommand(ID_PASTE, FALSE);
  m_wndRibbon.SetQuickAccessDefaultState(qat);

  // The status bar: a pane at the left, a button and a slider at the right.
  if (!m_wndStatusBar.Create(this)) return -1;
  m_wndStatusBar.AddElement(new CMFCRibbonStatusBarPane(ID_PANE1, _T("Pane 1"), TRUE), _T("Pane 1"));
  m_wndStatusBar.AddExtendedElement(new CMFCRibbonStatusBarPane(ID_PANE2, _T("Pane 2"), FALSE), _T("Pane 2"));
  CMFCRibbonSlider* pSbZoom = new CMFCRibbonSlider(ID_SBZOOM, 80);
  pSbZoom->SetZoomButtons();
  m_wndStatusBar.AddExtendedElement(pSbZoom, _T("Zoom"));
  return 0;
}

// ---------------------------------------------------------------------

static void Click(CWnd* pWnd, CPoint pt) {
  pWnd->SendMessage(WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
  pWnd->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
  pWnd->SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
}

static void ClickElement(CMFCRibbonBaseElement* pElem) {
  CWnd* pWnd = pElem->GetParentWnd();
  if (pWnd != NULL) Click(pWnd, pElem->GetRect().CenterPoint());
}

static CRect WindowRectIn(CWnd* pWnd, CWnd* pFrame) {
  CRect rect;
  pWnd->GetWindowRect(rect);
  pFrame->ScreenToClient(rect);
  return rect;
}

static void IdleUpdate(CFrameWnd* pFrame) {
  pFrame->SendMessageToDescendants(WM_IDLEUPDATECMDUI, (WPARAM)TRUE, 0, TRUE, TRUE);
}

// The popup the ribbon dropped down, owned by the frame.
static BOOL CALLBACK FindPopupProc(HWND hWnd, LPARAM lParam) {
  TCHAR sz[64];
  ::GetClassName(hWnd, sz, 64);
  if (::IsWindowVisible(hWnd) && (::GetWindowLong(hWnd, GWL_STYLE) & WS_POPUP) && _tcsncmp(sz, _T("Afx"), 3) == 0 &&
      ::GetWindow(hWnd, GW_OWNER) != NULL) {
    *(HWND*)lParam = hWnd;
    return FALSE;
  }
  return TRUE;
}

static HWND FindPopup() {
  HWND hWnd = NULL;
  ::EnumThreadWindows(::GetCurrentThreadId(), FindPopupProc, (LPARAM)&hWnd);
  return hWnd;
}

static CMainFrame* g_pFrame;
static HWND g_hPopup;
static BOOL g_bPopupHosted;
static CMFCRibbonBaseElement* g_pPopupElem;

// In a collapsed panel's popup: its elements are in the popup; a click
// on one runs its command and closes the popup.
static void OnPanelPopup() {
  g_hPopup = FindPopup();
  g_bPopupHosted = g_pPopupElem != NULL && g_pPopupElem->GetParentWnd() != NULL &&
                   g_pPopupElem->GetParentWnd()->m_hWnd == g_hPopup && !g_pPopupElem->GetRect().IsRectEmpty();
  if (g_hPopup != NULL) TestSaveWindowBitmap(g_hPopup, _T("fpribbon-panel.bmp"));
  if (g_bPopupHosted) {
    ClickElement(g_pPopupElem);
  } else {
    TestLog("no panel popup");
    g_pFrame->PostMessage(WM_KEYDOWN, VK_ESCAPE);
  }
}

// In a gallery's popup: a click on the third picture picks it.
static void OnGalleryPopup() {
  g_hPopup = FindPopup();
  if (g_hPopup == NULL) {
    TestLog("no gallery popup");
    g_pFrame->PostMessage(WM_KEYDOWN, VK_ESCAPE);
    return;
  }
  TestSaveWindowBitmap(g_hPopup, _T("fpribbon-gallery.bmp"));
  // The cells are 20 wide, from 4 in; the first row is 4 down.
  CPoint pt(4 + 2 * 20 + 10, 4 + 9);
  ::SendMessage(g_hPopup, WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
  ::SendMessage(g_hPopup, WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
}

// In a minimized ribbon's category popup: its panels are there; Escape
// closes it.
static void OnCategoryPopup() {
  g_hPopup = FindPopup();
  g_bPopupHosted = g_pPopupElem != NULL && g_pPopupElem->GetParentWnd() != NULL &&
                   g_pPopupElem->GetParentWnd()->m_hWnd == g_hPopup;
  if (g_hPopup != NULL) TestSaveWindowBitmap(g_hPopup, _T("fpribbon-category.bmp"));
  g_pFrame->PostMessage(WM_KEYDOWN, VK_ESCAPE);
}

// The application button's menu, a popup menu: it closes.
static void OnMainMenuPopup() {
  g_hPopup = ::FindWindow(_T("#32768"), NULL);
  ::EndMenu();
}

// Sends a button's click to its dialog.
static void ClickButton(CWnd* pDlg, UINT nID) {
  pDlg->SendMessage(WM_COMMAND, MAKEWPARAM(nID, BN_CLICKED), (LPARAM)pDlg->GetDlgItem(nID)->GetSafeHwnd());
}

// Selects an item of a list box and tells its dialog.
static void SelectListItem(CWnd* pDlg, CListBox& wndList, int nItem) {
  wndList.SetCurSel(nItem);
  pDlg->SendMessage(WM_COMMAND, MAKEWPARAM(wndList.GetDlgCtrlID(), LBN_SELCHANGE), (LPARAM)wndList.m_hWnd);
}

// The modal window with this caption, as the window object MFC made.
static CWnd* FindDialog(LPCTSTR lpszCaption) {
  HWND hWnd = ::FindWindow(NULL, lpszCaption);
  return hWnd != NULL ? CWnd::FromHandlePermanent(hWnd) : NULL;
}

static int g_nKeyboardKeys = -1;

// In the keyboard dialog: Ctrl+K for Cut.
static void OnKeyboardDialog() {
  CMFCRibbonKeyboardCustomizeDialog* pDlg = (CMFCRibbonKeyboardCustomizeDialog*)FindDialog(_T("Customize Keyboard"));
  if (pDlg == NULL) {
    TestLog("no keyboard dialog");
    return;
  }
  int nCut = pDlg->m_wndCommandsList.GetCommandIndex(ID_CUT);
  CHECK(nCut >= 0 && pDlg->m_wndCommandsList.GetCount() > 10);
  SelectListItem(pDlg, pDlg->m_wndCommandsList, nCut);
  pDlg->m_wndNewKey.SetHotKey('K', HOTKEYF_CONTROL);
  pDlg->SendMessage(WM_COMMAND, MAKEWPARAM(CMFCRibbonKeyboardCustomizeDialog::IDC_NEW_KEY, EN_CHANGE),
                    (LPARAM)pDlg->m_wndNewKey.m_hWnd);
  CHECK(pDlg->GetDlgItem(CMFCRibbonKeyboardCustomizeDialog::IDC_ASSIGN)->IsWindowEnabled());
  ClickButton(pDlg, CMFCRibbonKeyboardCustomizeDialog::IDC_ASSIGN);
  g_nKeyboardKeys = pDlg->m_wndCurrentKeysList.GetCount();
  CString strKey;
  if (g_nKeyboardKeys > 0) pDlg->m_wndCurrentKeysList.GetText(0, strKey);
  TestLog("Cut keys: %d %s", g_nKeyboardKeys, (LPCSTR)CStringA(strKey));
  CHECK(strKey.Find(_T("K")) >= 0);
  // A modal dialog shows when its loop is idle: now, for its picture.
  pDlg->ShowWindow(SW_SHOW);
  TestSnapWindow(pDlg->m_hWnd, _T("fpribbon-keyboard.bmp"));
  pDlg->EndDialog(IDCANCEL);
}

// In the Customize window: Cut added to the quick access toolbar and
// moved to the top, the toolbar below the ribbon, a key for Cut.
static void OnCustomizeDialog() {
  CMFCRibbonCustomizeDialog* pSheet = (CMFCRibbonCustomizeDialog*)FindDialog(_T("Options"));
  if (pSheet == NULL || pSheet->GetPage()->GetSafeHwnd() == NULL) {
    TestLog("no customize window");
    return;
  }
  CMFCRibbonCustomizePropertyPage* pPage = pSheet->GetPage();
  CHECK(pPage->m_wndCategoryCombo.GetCount() >= 4);
  CHECK(pPage->m_wndQATList.GetCount() == 1);
  // The Home category.
  for (int i = 0; i < pPage->m_wndCategoryCombo.GetCount(); i++) {
    CString str;
    pPage->m_wndCategoryCombo.GetLBText(i, str);
    if (str == _T("Home")) pPage->m_wndCategoryCombo.SetCurSel(i);
  }
  pPage->SendMessage(WM_COMMAND, MAKEWPARAM(CMFCRibbonCustomizePropertyPage::IDC_CATEGORIES, CBN_SELENDOK),
                     (LPARAM)pPage->m_wndCategoryCombo.m_hWnd);
  int nCut = pPage->m_wndCommandsList.GetCommandIndex(ID_CUT);
  CHECK(nCut >= 0 && pPage->m_wndCommandsList.GetCommandIndex(ID_ZOOM) < 0);
  SelectListItem(pPage, pPage->m_wndCommandsList, nCut);
  ClickButton(pPage, CMFCRibbonCustomizePropertyPage::IDC_ADD);
  CHECK(pPage->m_wndQATList.GetCount() == 2 && pPage->m_wndQATList.GetCurSel() == 1);
  ClickButton(pPage, CMFCRibbonCustomizePropertyPage::IDC_UP);
  CHECK(pPage->m_wndQATList.GetCommand(0) != NULL && pPage->m_wndQATList.GetCommand(0)->GetID() == ID_CUT);
  pPage->CheckDlgButton(CMFCRibbonCustomizePropertyPage::IDC_QAT_BELOW, BST_CHECKED);
  TestSnapWindow(pSheet->m_hWnd, _T("fpribbon-customize.bmp"));
  // The keyboard dialog, from its button.
  g_pfnTimer = OnKeyboardDialog;
  g_pFrame->SetTimer(kTimerID, 100, NULL);
  ClickButton(pPage, CMFCRibbonCustomizePropertyPage::IDC_KEYBOARD);
  pSheet->PostMessage(WM_COMMAND, IDOK);
}

// Sends a key, as the message loop gives it to the frame first.
static BOOL Key(CFrameWnd* pFrame, UINT message, WPARAM vk) {
  MSG msg = {pFrame->m_hWnd, message, vk, (message == WM_SYSKEYDOWN || message == WM_SYSKEYUP) ? 0x20000000 : 0};
  if (message == WM_SYSKEYUP || message == WM_KEYUP) msg.lParam |= 0xC0000000;
  return pFrame->PreTranslateMessage(&msg);
}

// Alt pressed and released alone.
static void AltTap(CFrameWnd* pFrame) {
  Key(pFrame, WM_SYSKEYDOWN, VK_MENU);
  Key(pFrame, WM_SYSKEYUP, VK_MENU);
}

// The key tips: Alt shows them on the tabs, the application button and the
// quick access toolbar; a tab's key shows its commands' key tips; a
// command's key runs it; Escape goes back a level.
static void TestKeyTips(CMainFrame* pFrame) {
  TestLog("key tips...");
  CMFCRibbonBar& ribbon = pFrame->m_wndRibbon;
  CHECK(ribbon.GetKeyboardNavigationLevel() == -1);
  AltTap(pFrame);
  TestPump();
  CHECK(ribbon.GetKeyboardNavigationLevel() == 0);
  CHECK(ribbon.GetKeyTipCount() == 5);
  CMFCRibbonKeyTip* pHome = ribbon.FindKeyTip(_T("H"));
  CMFCRibbonKeyTip* pView = ribbon.FindKeyTip(_T("V"));
  CMFCRibbonKeyTip* pApp = ribbon.FindKeyTip(_T("F"));
  CMFCRibbonKeyTip* pQat = ribbon.FindKeyTip(_T("1"));
  CHECK(pHome != NULL && pHome->GetElement() == &pFrame->m_pHome->GetTab());
  CHECK(pView != NULL && pView->GetElement() == &pFrame->m_pView->GetTab());
  CHECK(pApp != NULL && pApp->GetElement() == &pFrame->m_MainButton);
  CHECK(pQat != NULL && pQat->GetElement()->GetID() == ID_PASTE);
  CHECK(pHome != NULL && pHome->GetSafeHwnd() != NULL && pHome->IsWindowVisible());
  TestSaveWindowBitmap(::GetDesktopWindow(), _T("fpribbon-keytips.bmp"));

  // A tab's key: its category, and the key tips of its commands.
  CHECK(Key(pFrame, WM_KEYDOWN, 'V'));
  TestPump();
  CHECK(ribbon.GetActiveCategory() == pFrame->m_pView);
  CHECK(ribbon.GetKeyboardNavigationLevel() == 1);
  CMFCRibbonKeyTip* pUndo = NULL;
  for (int i = 0; i < ribbon.GetKeyTipCount(); i++)
    if (ribbon.GetKeyTip(i)->GetElement()->GetID() == ID_UNDO) pUndo = ribbon.GetKeyTip(i);
  CHECK(pUndo != NULL && !pUndo->GetKeys().IsEmpty());
  // Escape: back to the tabs, then away.
  CHECK(Key(pFrame, WM_KEYDOWN, VK_ESCAPE));
  CHECK(ribbon.GetKeyboardNavigationLevel() == 0);
  CHECK(Key(pFrame, WM_KEYDOWN, VK_ESCAPE));
  CHECK(ribbon.GetKeyboardNavigationLevel() == -1 && ribbon.GetKeyTipCount() == 0);

  // Alt, H, X: the Home tab's Cut.
  int nCut = Cmd(ID_CUT);
  AltTap(pFrame);
  Key(pFrame, WM_KEYDOWN, 'H');
  TestPump();
  CHECK(ribbon.GetActiveCategory() == pFrame->m_pHome);
  CMFCRibbonKeyTip* pCut = ribbon.FindKeyTip(_T("X"));
  CHECK(pCut != NULL && pCut->GetElement()->GetID() == ID_CUT);
  CMFCRibbonKeyTip* pPaste = ribbon.FindKeyTip(_T("V"));
  CHECK(pPaste != NULL && pPaste->GetElement()->GetID() == ID_PASTE);
  TestSaveWindowBitmap(::GetDesktopWindow(), _T("fpribbon-keytips-home.bmp"));
  Key(pFrame, WM_KEYDOWN, 'X');
  TestPump();
  CHECK(Cmd(ID_CUT) == nCut + 1);
  CHECK(ribbon.GetKeyboardNavigationLevel() == -1);

  // Alt, F: the application button's menu; Escape closes it.
  g_hPopup = NULL;
  g_pfnTimer = OnMainMenuPopup;
  pFrame->SetTimer(kTimerID, 200, NULL);
  AltTap(pFrame);
  Key(pFrame, WM_KEYDOWN, 'F');
  TestPump();
  CHECK(g_hPopup != NULL && !::IsWindowVisible(g_hPopup));
  CHECK(ribbon.GetKeyboardNavigationLevel() == -1);

  // A second Alt, or a click, hides them.
  AltTap(pFrame);
  CHECK(ribbon.GetKeyboardNavigationLevel() == 0);
  AltTap(pFrame);
  CHECK(ribbon.GetKeyboardNavigationLevel() == -1);
  AltTap(pFrame);
  Key(pFrame, WM_LBUTTONDOWN, 0);
  CHECK(ribbon.GetKeyboardNavigationLevel() == -1);
  // Alt held with another key is no tap.
  Key(pFrame, WM_SYSKEYDOWN, VK_MENU);
  Key(pFrame, WM_SYSKEYDOWN, 'Q');
  Key(pFrame, WM_SYSKEYUP, VK_MENU);
  CHECK(ribbon.GetKeyboardNavigationLevel() == -1);
}

// The mini toolbar: copies of ribbon commands near the mouse; a click
// runs one and closes the toolbar.
static void TestMiniToolBar(CMainFrame* pFrame) {
  TestLog("mini toolbar...");
  CMFCRibbonBar& ribbon = pFrame->m_wndRibbon;
  CList<UINT, UINT> lstCmds;
  lstCmds.AddTail(ID_CUT);
  lstCmds.AddTail(ID_COPY);
  lstCmds.AddTail(ID_BOLD);
  lstCmds.AddTail(ID_SIZE);
  CMFCRibbonMiniToolBar* pMini = new CMFCRibbonMiniToolBar;
  pMini->SetCommands(&ribbon, lstCmds);
  CRect rcFrame;
  pFrame->GetWindowRect(rcFrame);
  CPoint pt(rcFrame.left + 300, rcFrame.top + 300);
  ::SetCursorPos(pt.x, pt.y);
  CHECK(pMini->Show(pt.x, pt.y));
  TestPump();
  CHECK(CMFCRibbonMiniToolBar::GetActiveMiniToolBar() == pMini);
  CHECK(pMini->GetElementCount() == 4);
  CMFCRibbonBaseElement* pCut = pMini->GetElement(0);
  CHECK(pCut != NULL && pCut->GetID() == ID_CUT && pCut != ribbon.FindByID(ID_CUT, FALSE, TRUE));
  CHECK(pCut != NULL && pCut->GetParentWnd() == pMini && !pCut->GetRect().IsRectEmpty());
  CHECK(pMini->IsWindowVisible());
  CRect rcMini;
  pMini->GetWindowRect(rcMini);
  CHECK(rcMini.bottom <= pt.y + 2);
  TestSaveWindowBitmap(pMini->m_hWnd, _T("fpribbon-mini.bmp"));
  int nCut = Cmd(ID_CUT);
  HWND hMini = pMini->m_hWnd;
  if (pCut != NULL) ClickElement(pCut);
  TestPump();
  CHECK(Cmd(ID_CUT) == nCut + 1);
  CHECK(!::IsWindow(hMini) && CMFCRibbonMiniToolBar::GetActiveMiniToolBar() == NULL);

  // A click elsewhere closes it too.
  pMini = new CMFCRibbonMiniToolBar;
  pMini->SetCommands(&ribbon, lstCmds);
  CHECK(pMini->Show(pt.x, pt.y));
  hMini = pMini->m_hWnd;
  TestPump();
  pFrame->PostMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(500, 400));
  TestPump();
  CHECK(!::IsWindow(hMini));
}

// The Customize window and the keyboard dialog, from the ribbon's
// context menu command.
static void TestCustomize(CMainFrame* pFrame) {
  TestLog("customize...");
  CMFCRibbonBar& ribbon = pFrame->m_wndRibbon;
  g_pfnTimer = OnCustomizeDialog;
  pFrame->SetTimer(kTimerID, 200, NULL);
  ribbon.OnCustomizeQAT();
  TestPump();
  CList<UINT, UINT> lstQAT;
  ribbon.GetQuickAccessCommands(lstQAT);
  CHECK(lstQAT.GetCount() == 2 && lstQAT.GetHead() == ID_CUT && lstQAT.GetTail() == ID_PASTE);
  CHECK(!ribbon.IsQuickAccessToolbarOnTop());
  CHECK(g_nKeyboardKeys == 1);
  // The frame has the key now.
  BOOL bKey = FALSE;
  int nSize = pFrame->m_hAccelTable != NULL ? ::CopyAcceleratorTable(pFrame->m_hAccelTable, NULL, 0) : 0;
  CArray<ACCEL, ACCEL&> arAccel;
  arAccel.SetSize(nSize);
  if (nSize > 0) ::CopyAcceleratorTable(pFrame->m_hAccelTable, arAccel.GetData(), nSize);
  for (int i = 0; i < nSize; i++)
    if (arAccel[i].cmd == ID_CUT && arAccel[i].key == 'K' && (arAccel[i].fVirt & FCONTROL)) bKey = TRUE;
  CHECK(bKey);
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-qatbelow.bmp"));
  ribbon.SetQuickAccessToolbarOnTop(TRUE);
}

// The caption: with a visual manager that draws captions, the ribbon
// takes the frame's caption and draws the title and the frame's buttons.
static void TestCaption(CMainFrame* pFrame) {
  TestLog("caption...");
  CMFCRibbonBar& ribbon = pFrame->m_wndRibbon;
  CHECK(!ribbon.IsReplaceFrameCaption() && ribbon.GetCaptionHeight() == 0);
  CHECK((pFrame->GetStyle() & WS_CAPTION) == WS_CAPTION);
  CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerOffice2007));
  ribbon.RecalcLayout();
  pFrame->RecalcLayout();
  TestPump();
  CHECK(ribbon.IsReplaceFrameCaption());
  CHECK((pFrame->GetStyle() & WS_CAPTION) != WS_CAPTION);
  int cyCaption = ribbon.GetCaptionHeight();
  CHECK(cyCaption >= ::GetSystemMetrics(SM_CYCAPTION));
  CHECK(WindowRectIn(&ribbon, pFrame).Height() == cyCaption + ribbon.GetTabsHeight() + ribbon.GetCategoryHeight());
  CHECK(ribbon._GetCategoryRect().top == cyCaption + ribbon.GetTabsHeight());
  // The tabs are under the caption; the quick access toolbar is in it.
  CHECK(pFrame->m_pHome->GetTab().GetRect().top >= cyCaption);
  CMFCRibbonBaseElement* pQAT = ribbon.GetQuickAccessElement(0);
  CHECK(pQAT != NULL && pQAT->GetRect().bottom <= cyCaption);
  CMFCRibbonCaptionButton* pMax = ribbon.GetCaptionButton(1);
  CMFCRibbonCaptionButton* pClose = ribbon.GetCaptionButton(2);
  CRect rcClient;
  ribbon.GetClientRect(rcClient);
  CHECK(pClose->GetCommand() == SC_CLOSE && pClose->GetRect().right > rcClient.right - 10);
  CHECK(pMax->GetCommand() == SC_MAXIMIZE && pMax->GetRect().right <= pClose->GetRect().left);
  CHECK(pMax->GetRect().bottom <= cyCaption);
  pFrame->SetWindowText(_T("Caption Test"));
  TestPump();
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-caption.bmp"));

  // A context that shows puts its name over its tab, in the caption; a
  // click on the name shows the context's category.
  ribbon.ShowContextCategories(ID_CONTEXT_PICTURE);
  ribbon.RecalcLayout();
  TestPump();
  CRect rcTab = pFrame->m_pPicture->GetTab().GetRect();
  CPoint ptName(rcTab.CenterPoint().x, cyCaption / 2);
  CMFCRibbonContextCaption* pName = DYNAMIC_DOWNCAST(CMFCRibbonContextCaption, ribbon.HitTest(ptName));
  CHECK(pName != NULL);
  if (pName != NULL) {
    CRect rcName = pName->GetRect();
    TestLog("context name %d..%d over tab %d..%d", rcName.left, rcName.right, rcTab.left, rcTab.right);
    CHECK(pName->GetContextId() == ID_CONTEXT_PICTURE && CString(pName->GetText()) == _T("Picture Tools"));
    CHECK(rcName.left == rcTab.left && rcName.right == rcTab.right && rcName.bottom == cyCaption);
    CRect rcOverlap;
    CHECK(!rcOverlap.IntersectRect(rcName, ribbon._GetCaptionTextRect()));
    pFrame->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-caption-context.bmp"));
    ClickElement(pName);
    TestPump();
    CHECK(ribbon.GetActiveCategory() == pFrame->m_pPicture);
  }
  ribbon.SetActiveCategory(pFrame->m_pHome);
  ribbon.HideAllContextCategories();
  ribbon.RecalcLayout();
  TestPump();
  CHECK(DYNAMIC_DOWNCAST(CMFCRibbonContextCaption, ribbon.HitTest(ptName)) == NULL);

  // The maximize button maximizes the frame, then restores it.
  ClickElement(pMax);
  TestPump();
  CHECK(pFrame->IsZoomed() && pMax->GetCommand() == SC_RESTORE);
  ClickElement(pMax);
  TestPump();
  CHECK(!pFrame->IsZoomed());
  // A double-click on the empty caption does the same.
  CRect rcText = ribbon._GetCaptionRect();
  CPoint ptEmpty(rcText.CenterPoint().x, rcText.CenterPoint().y);
  CHECK(ribbon.HitTest(ptEmpty) == NULL);
  ribbon.SendMessage(WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(ptEmpty.x, ptEmpty.y));
  TestPump();
  CHECK(pFrame->IsZoomed());
  pFrame->SendMessage(WM_SYSCOMMAND, SC_RESTORE);
  TestPump();

  // Back to the default look: the frame gets its caption again.
  CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManager));
  ribbon.RecalcLayout();
  TestPump();
  CHECK(!ribbon.IsReplaceFrameCaption() && ribbon.GetCaptionHeight() == 0);
  CHECK((pFrame->GetStyle() & WS_CAPTION) == WS_CAPTION);
  CHECK(ribbon._GetCategoryRect().top == ribbon.GetTabsHeight());
}

static void TestRibbon() {
  TestLog("ribbon frame...");
  CMainFrame* pFrame = new CMainFrame;
  g_pFrame = pFrame;
  if (!pFrame->LoadFrame(IDR_MAINFRAME, WS_OVERLAPPEDWINDOW)) {
    TestLog("LoadFrame failed");
    g_nFailures++;
    return;
  }
  AfxGetApp()->m_pMainWnd = pFrame;
  pFrame->SetWindowPos(NULL, 0, 0, 900, 480, SWP_NOZORDER | SWP_NOACTIVATE);
  pFrame->ShowWindow(SW_SHOW);
  pFrame->UpdateWindow();
  pFrame->RecalcLayout();
  TestPump();
  CMFCRibbonBar& ribbon = pFrame->m_wndRibbon;

  // The ribbon takes the menu's place, and the top of the frame.
  CHECK(::GetMenu(pFrame->m_hWnd) == NULL);
  CHECK(ribbon._GetSavedMenu() != NULL);
  CHECK(pFrame->GetRibbonBar() == &ribbon);
  CRect rcClient;
  pFrame->GetClientRect(rcClient);
  CRect rcRibbon = WindowRectIn(&ribbon, pFrame), rcStatus = WindowRectIn(&pFrame->m_wndStatusBar, pFrame);
  TestLog("ribbon %d,%d-%d,%d status %d,%d-%d,%d", rcRibbon.left, rcRibbon.top, rcRibbon.right, rcRibbon.bottom,
          rcStatus.left, rcStatus.top, rcStatus.right, rcStatus.bottom);
  CHECK(rcRibbon.top == 0 && rcRibbon.left == 0 && rcRibbon.right == rcClient.right);
  CHECK(rcRibbon.Height() == ribbon.GetTabsHeight() + ribbon.GetCategoryHeight());
  CHECK(rcStatus.bottom == rcClient.bottom && rcStatus.Height() > 10);
  CHECK(ribbon.GetCategoryCount() == 3);
  CHECK(ribbon.GetVisibleCategoryCount() == 2);
  CHECK(ribbon.GetActiveCategory() == pFrame->m_pHome);
  CHECK(ribbon.GetMainCategory() != NULL);

  // The elements are laid out in the category.
  CMFCRibbonBaseElement* pCut = ribbon.FindByID(ID_CUT, FALSE, TRUE);
  CMFCRibbonButton* pPaste = DYNAMIC_DOWNCAST(CMFCRibbonButton, ribbon.FindByID(ID_PASTE, FALSE, TRUE));
  CHECK(pCut != NULL && pPaste != NULL);
  if (pCut == NULL || pPaste == NULL) return;
  CRect rcCategory = ribbon._GetCategoryRect();
  CHECK(rcCategory.top == ribbon.GetTabsHeight());
  CHECK(!pCut->GetRect().IsRectEmpty() && rcCategory.PtInRect(pCut->GetRect().CenterPoint()));
  CHECK(pPaste->IsLargeMode() && pPaste->GetRect().Height() > pCut->GetRect().Height() * 2);
  CHECK(_tcscmp(pPaste->GetKeys(), _T("V")) == 0 && _tcscmp(pPaste->GetText(), _T("Paste")) == 0);

  // The frame's handlers set the elements' state.
  IdleUpdate(pFrame);
  CMFCRibbonBaseElement* pCopy = ribbon.FindByID(ID_COPY, FALSE, TRUE);
  CMFCRibbonBaseElement* pRuler = ribbon.FindByID(ID_RULER, FALSE, TRUE);
  CHECK(pCopy != NULL && pCopy->IsDisabled());
  CHECK(!pCut->IsDisabled());
  CHECK(pRuler != NULL && !pRuler->IsChecked());
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-home.bmp"));

  // A click runs the command on the frame; a disabled one runs nothing.
  ClickElement(pCut);
  ClickElement(pCopy);
  TestPump();
  CHECK(Cmd(ID_CUT) == 1);
  CHECK(Cmd(ID_COPY) == 0);
  ClickElement(pRuler);
  TestPump();
  IdleUpdate(pFrame);
  CHECK(pFrame->m_bRuler && pRuler->IsChecked());
  // The launch button at the panel's name.
  CMFCRibbonPanel* pClip = pFrame->m_pHome->GetPanel(0);
  CHECK(pClip->HasLaunchButton() && !pClip->GetLaunchButton().GetRect().IsRectEmpty());
  ClickElement(&pClip->GetLaunchButton());
  TestPump();
  CHECK(Cmd(ID_CLIP_LAUNCH) == 1);
  // The buttons group's buttons, side by side.
  CMFCRibbonBaseElement* pBold = ribbon.FindByID(ID_BOLD, FALSE, TRUE);
  CMFCRibbonBaseElement* pItalic = ribbon.FindByID(ID_ITALIC, FALSE, TRUE);
  CHECK(pBold != NULL && pItalic != NULL && pItalic->GetRect().left >= pBold->GetRect().right &&
        pItalic->GetRect().top == pBold->GetRect().top);
  if (pItalic != NULL) ClickElement(pItalic);
  TestPump();
  CHECK(Cmd(ID_ITALIC) == 1);

  // The quick access toolbar: its commands run as the originals do.
  CHECK(ribbon.GetQuickAccessElementCount() == 2);
  CMFCRibbonBaseElement* pQATCut = ribbon.GetQuickAccessElement(1);
  CHECK(pQATCut != NULL && pQATCut->GetOriginal() == pCut && pQATCut->GetRect().bottom <= ribbon.GetTabsHeight());
  if (pQATCut != NULL) ClickElement(pQATCut);
  TestPump();
  CHECK(Cmd(ID_CUT) == 2);
  CList<UINT, UINT> lstQAT;
  lstQAT.AddTail(ID_PASTE);
  ribbon.SetQuickAccessCommands(lstQAT);
  CHECK(ribbon.GetQuickAccessElementCount() == 1);
  ribbon.GetQuickAccessCommands(lstQAT);
  CHECK(lstQAT.GetCount() == 1 && lstQAT.GetHead() == ID_PASTE);

  // The combo box: a real one, in the ribbon; a pick runs the command.
  CMFCRibbonComboBox* pSize = DYNAMIC_DOWNCAST(CMFCRibbonComboBox, ribbon.FindByID(ID_SIZE, FALSE, TRUE));
  CHECK(pSize != NULL && pSize->GetCount() == 3 && pSize->GetCurSel() == 0);
  CComboBox* pCombo = pSize != NULL ? pSize->GetComboBoxCtrl() : NULL;
  CHECK(pCombo != NULL && pCombo->GetSafeHwnd() != NULL && pCombo->IsWindowVisible());
  if (pCombo != NULL && pCombo->GetSafeHwnd() != NULL) {
    CHECK(pCombo->GetParent() == &ribbon && pCombo->GetCount() == 3);
    pCombo->SetCurSel(2);
    ribbon.SendMessage(WM_COMMAND, MAKEWPARAM(ID_SIZE, CBN_SELENDOK), (LPARAM)pCombo->m_hWnd);
    TestPump();
    CHECK(Cmd(ID_SIZE) == 1);
    CHECK(pSize->GetCurSel() == 2 && pSize->GetEditText() == _T("12"));
  }

  // The edit box: typing changes its text, Enter runs the command.
  CMFCRibbonEdit* pName = DYNAMIC_DOWNCAST(CMFCRibbonEdit, ribbon.FindByID(ID_NAME, FALSE, TRUE));
  CEdit* pEdit = pName != NULL ? pName->GetEditCtrl() : NULL;
  CHECK(pEdit != NULL && pEdit->GetSafeHwnd() != NULL && pEdit->IsWindowVisible());
  if (pEdit != NULL && pEdit->GetSafeHwnd() != NULL) {
    CString s;
    pEdit->GetWindowText(s);
    CHECK(s == _T("one"));
    pEdit->SetWindowText(_T("two"));
    CHECK(pName->GetEditText() == _T("two"));
    MSG msg = {pEdit->m_hWnd, WM_KEYDOWN, VK_RETURN, 0, 0, {0, 0}};
    CHECK(AfxGetApp()->PreTranslateMessage(&msg));
    TestPump();
    CHECK(Cmd(ID_NAME) == 1);
  }
  // The spin buttons step the number.
  CMFCRibbonEdit* pCount = DYNAMIC_DOWNCAST(CMFCRibbonEdit, ribbon.FindByID(ID_COUNT, FALSE, TRUE));
  CHECK(pCount != NULL && pCount->HasSpinButtons());
  if (pCount != NULL) {
    Click(&ribbon, pCount->_SpinRect(TRUE).CenterPoint());
    Click(&ribbon, pCount->_SpinRect(TRUE).CenterPoint());
    Click(&ribbon, pCount->_SpinRect(FALSE).CenterPoint());
    TestPump();
    CHECK(pCount->GetEditText() == _T("6"));
    CHECK(Cmd(ID_COUNT) == 3);
  }

  // The gallery: a picture clicked in place is picked.
  CMFCRibbonGallery* pGallery = DYNAMIC_DOWNCAST(CMFCRibbonGallery, ribbon.FindByID(ID_STYLES, FALSE, TRUE));
  CHECK(pGallery != NULL && pGallery->GetCount() == 6);
  if (pGallery != NULL) {
    CHECK(!pGallery->_IconRect(1).IsRectEmpty());
    Click(&ribbon, pGallery->_IconRect(1).CenterPoint());
    TestPump();
    CHECK(pGallery->GetSelectedItem() == 1);
    CHECK(CMFCRibbonGallery::GetLastSelectedItem(ID_STYLES) == 1);
    CHECK(Cmd(ID_STYLES) == 1);
    // All of them drop down; a click there picks one.
    g_hPopup = NULL;
    g_pfnTimer = OnGalleryPopup;
    pFrame->SetTimer(kTimerID, 200, NULL);
    Click(&ribbon, pGallery->_ScrollButtonRect(2).CenterPoint());
    TestPump();
    CHECK(g_hPopup != NULL && !::IsWindow(g_hPopup));
    CHECK(pGallery->GetSelectedItem() == 2);
    CHECK(Cmd(ID_STYLES) == 2);
  }

  // The color button: a pick from its palette is its color.
  CMFCRibbonColorButton* pColor =
      DYNAMIC_DOWNCAST(CMFCRibbonColorButton, ribbon.FindByID(ID_COLOR, FALSE, TRUE));
  CHECK(pColor != NULL && pColor->GetColorCount() == 40 && pColor->GetColor() == RGB(0, 0, 0));
  if (pColor != NULL) {
    pColor->OnClickPaletteIcon(17);
    TestPump();
    CHECK(pColor->GetColor() == pColor->GetColorAt(17) && pColor->GetColor() == RGB(255, 0, 0));
    CHECK(Cmd(ID_COLOR) == 1);
    pColor->_OnPopupTop();
    CHECK(pColor->GetColor() == (COLORREF)-1);
    pColor->SetColor(RGB(0, 0, 255));
  }

  // The status bar: panes, the frame's prompts across it.
  CMFCRibbonStatusBar& status = pFrame->m_wndStatusBar;
  CHECK(status.GetCount() == 1 && status.GetExCount() == 2);
  CMFCRibbonStatusBarPane* pPane1 = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, status.FindElement(ID_PANE1));
  CMFCRibbonStatusBarPane* pPane2 = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, status.FindElement(ID_PANE2));
  CHECK(pPane1 != NULL && pPane2 != NULL);
  if (pPane1 != NULL && pPane2 != NULL) {
    CHECK(_tcscmp(pPane1->GetText(), _T("Line 1")) == 0);
    CHECK(!pPane1->GetRect().IsRectEmpty() && pPane2->GetRect().left > pPane1->GetRect().right);
    CHECK(status.IsExtendedElement(pPane2) && _tcscmp(status.GetLabel(pPane2), _T("Pane 2")) == 0);
    CRect rcEx;
    CHECK(status.GetExtendedArea(rcEx) && rcEx.left <= pPane2->GetRect().left);
    ClickElement(pPane2);
    ClickElement(pPane1);  // static: nothing
    TestPump();
    CHECK(Cmd(ID_PANE2) == 1 && Cmd(ID_PANE1) == 0);
  }
  pFrame->SetMessageText(_T("Copy the selection"));
  CHECK(status.IsInformationMode());
  CString strStatus;
  status.GetWindowText(strStatus);
  CHECK(strStatus == _T("Copy the selection"));
  TestSaveWindowBitmap(status.m_hWnd, _T("fpribbon-status-info.bmp"));
  pFrame->SetMessageText(AFX_IDS_IDLEMESSAGE);
  CHECK(!status.IsInformationMode());
  CMFCRibbonSlider* pSbZoom = DYNAMIC_DOWNCAST(CMFCRibbonSlider, status.FindElement(ID_SBZOOM));
  if (pSbZoom != NULL) {
    int nPos = pSbZoom->GetPos();
    Click(&status, pSbZoom->_ZoomRect(TRUE).CenterPoint());
    TestPump();
    CHECK(pSbZoom->GetPos() == nPos + pSbZoom->GetZoomIncrement());
    CHECK(Cmd(ID_SBZOOM) == 1);
  }

  // The View tab: its slider, its undo button.
  CMFCRibbonTab& tabView = pFrame->m_pView->GetTab();
  ClickElement(&tabView);
  TestPump();
  CHECK(ribbon.GetActiveCategory() == pFrame->m_pView);
  // The boxes of the category left behind hide.
  CHECK(pCombo == NULL || pCombo->GetSafeHwnd() == NULL || !pCombo->IsWindowVisible());
  CMFCRibbonSlider* pZoom = DYNAMIC_DOWNCAST(CMFCRibbonSlider, ribbon.FindByID(ID_ZOOM, FALSE, TRUE));
  CHECK(pZoom != NULL && !pZoom->GetRect().IsRectEmpty() && pZoom->GetPos() == 100);
  if (pZoom != NULL) {
    CRect rcChannel = pZoom->_ChannelRect();
    Click(&ribbon, CPoint(rcChannel.left + rcChannel.Width() / 4, rcChannel.CenterPoint().y));
    TestPump();
    CHECK(pZoom->GetPos() > 40 && pZoom->GetPos() < 60);
    CHECK(Cmd(ID_ZOOM) >= 1);
  }
  CMFCRibbonUndoButton* pUndo = DYNAMIC_DOWNCAST(CMFCRibbonUndoButton, ribbon.FindByID(ID_UNDO, FALSE, TRUE));
  CHECK(pUndo != NULL && pUndo->GetActionCount() == 2 && pUndo->HasMenu());
  if (pUndo != NULL) {
    CRect rc = pUndo->GetRect();
    Click(&ribbon, CPoint(rc.CenterPoint().x, rc.top + 8));
    TestPump();
    CHECK(Cmd(ID_UNDO) == 1 && pUndo->GetActionNumber() == -1);
  }
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-view.bmp"));

  // The context category: shown with its context, picked, hidden again.
  ribbon.ShowContextCategories(ID_CONTEXT_PICTURE);
  CHECK(ribbon.GetVisibleCategoryCount() == 3);
  CHECK(ribbon.ActivateContextCategory(ID_CONTEXT_PICTURE));
  CHECK(ribbon.GetActiveCategory() == pFrame->m_pPicture);
  TestPump();
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-context.bmp"));
  CMFCRibbonBaseElement* pCrop = ribbon.FindByID(ID_PICTURE_CROP, FALSE, TRUE);
  CHECK(pCrop != NULL && !pCrop->GetRect().IsRectEmpty());
  CHECK(ribbon.HideAllContextCategories());
  CHECK(ribbon.GetVisibleCategoryCount() == 2);
  CHECK(ribbon.GetActiveCategory() != pFrame->m_pPicture);
  ribbon.SetActiveCategory(pFrame->m_pHome);
  TestPump();
  CHECK(pCombo == NULL || pCombo->GetSafeHwnd() == NULL || pCombo->IsWindowVisible());

  // Narrow, the panels give way: the last ones collapse to a button.
  pFrame->SetWindowPos(NULL, 0, 0, 340, 480, SWP_NOZORDER | SWP_NOACTIVATE);
  pFrame->RecalcLayout();
  TestPump();
  // A collapsed panel, and a button in it to click once it drops down.
  CMFCRibbonPanel* pCollapsed = NULL;
  CMFCRibbonBaseElement* pElem = NULL;
  int nCollapsed = 0;
  for (int i = 0; i < pFrame->m_pHome->GetPanelCount(); i++) {
    CMFCRibbonPanel* pPanel = pFrame->m_pHome->GetPanel(i);
    if (!pPanel->IsCollapsed()) continue;
    nCollapsed++;
    for (int j = 0; j < pPanel->GetCount() && pElem == NULL; j++) {
      CMFCRibbonBaseElement* p = pPanel->GetElement(j);
      CMFCRibbonButtonsGroup* pGroup = DYNAMIC_DOWNCAST(CMFCRibbonButtonsGroup, p);
      if (pGroup != NULL && pGroup->GetCount() > 0) {
        pElem = pGroup->GetButton(0);
      } else if (p->IsKindOf(RUNTIME_CLASS(CMFCRibbonButton)) && !p->IsKindOf(RUNTIME_CLASS(CMFCRibbonEdit)) &&
                 !p->IsKindOf(RUNTIME_CLASS(CMFCRibbonGallery))) {
        pElem = p;
      }
      if (pElem != NULL) pCollapsed = pPanel;
    }
  }
  TestLog("%d panels collapsed", nCollapsed);
  CHECK(nCollapsed > 0 && pCollapsed != NULL);
  CHECK(!pFrame->m_pHome->GetPanel(0)->IsCollapsed());
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-narrow.bmp"));
  if (pCollapsed != NULL) {
    TestLog("dropping down: %s", (LPCSTR)CStringA(pCollapsed->GetName()));
    g_pPopupElem = pElem;
    g_hPopup = NULL;
    g_bPopupHosted = FALSE;
    UINT nID = pElem->GetID();
    int nBefore = Cmd(nID);
    g_pfnTimer = OnPanelPopup;
    pFrame->SetTimer(kTimerID, 200, NULL);
    ClickElement(&pCollapsed->_GetDefaultButton());
    TestPump();
    CHECK(g_hPopup != NULL && g_bPopupHosted);
    CHECK(g_hPopup == NULL || !::IsWindow(g_hPopup));
    CHECK(Cmd(nID) == nBefore + 1);
    // Back in the ribbon, collapsed again.
    CHECK(pCollapsed->IsCollapsed() && pElem->GetRect().IsRectEmpty());
  }
  pFrame->SetWindowPos(NULL, 0, 0, 900, 480, SWP_NOZORDER | SWP_NOACTIVATE);
  pFrame->RecalcLayout();
  TestPump();
  for (int i = 0; i < pFrame->m_pHome->GetPanelCount(); i++) CHECK(!pFrame->m_pHome->GetPanel(i)->IsCollapsed());

  // Minimized, only the tabs show; a tab drops its category down.
  ribbon.ToggleMimimizeState();
  TestPump();
  CHECK(ribbon.IsMinimized());
  rcRibbon = WindowRectIn(&ribbon, pFrame);
  CHECK(rcRibbon.Height() == ribbon.GetTabsHeight());
  CHECK(pCombo == NULL || pCombo->GetSafeHwnd() == NULL || !pCombo->IsWindowVisible());
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbon-minimized.bmp"));
  g_pPopupElem = ribbon.FindByID(ID_ZOOM, FALSE, TRUE);
  g_hPopup = NULL;
  g_bPopupHosted = FALSE;
  g_pfnTimer = OnCategoryPopup;
  pFrame->SetTimer(kTimerID, 200, NULL);
  ClickElement(&tabView);
  TestPump();
  CHECK(ribbon.GetActiveCategory() == pFrame->m_pView);
  CHECK(g_hPopup != NULL && g_bPopupHosted && !::IsWindow(g_hPopup));
  ribbon.ToggleMimimizeState();
  TestPump();
  CHECK(!ribbon.IsMinimized());
  CHECK(WindowRectIn(&ribbon, pFrame).Height() == ribbon.GetTabsHeight() + ribbon.GetCategoryHeight());

  TestKeyTips(pFrame);
  TestMiniToolBar(pFrame);
  TestCustomize(pFrame);
  TestCaption(pFrame);

  pFrame->DestroyWindow();
  AfxGetApp()->m_pMainWnd = NULL;
  TestPump();
}

// ---------------------------------------------------------------------

class CTestApp : public CWinAppEx {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("fpribbontest.log"));
    CWinAppEx::InitInstance();
    ::InitCommonControls();
    TestRibbon();
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinAppEx::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
