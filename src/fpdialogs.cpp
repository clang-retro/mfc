// fpdialogs.cpp - the Feature Pack's own dialogs: the Windows dialog of
// an MDI frame, the key map, the mouse property page and the image
// editor. Each builds its template in memory.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxwinappex.h>
#include <afxmdiframewndex.h>
#include <afxtoolbarbutton.h>
#include <afxtoolbarscustomizedialog.h>
#include <afxcolorbar.h>
#include <afxwindowsmanagerdialog.h>
#include <afxkeymapdialog.h>
#include <afxmousepropertypage.h>
#include <afximageeditordialog.h>

// The text of a menu command without its mnemonic and its key.
static CString _AfxPlainCommandText(const CString& strText) {
  CString str = strText;
  str.Remove(_T('&'));
  int iTab = str.Find(_T('\t'));
  return iTab >= 0 ? str.Left(iTab) : str;
}

// The status bar prompt of a command: its string before the tooltip.
static CString _AfxCommandPrompt(UINT nID) {
  CString str;
  if (nID == 0 || !str.LoadString(nID)) return CString();
  int iNewLine = str.Find(_T('\n'));
  return iNewLine >= 0 ? str.Left(iNewLine) : str;
}

// Puts text on the clipboard, owned by pWnd.
static BOOL _AfxCopyTextToClipboard(CWnd* pWnd, const CString& str) {
  if (!pWnd->OpenClipboard()) return FALSE;
  ::EmptyClipboard();
  SIZE_T nBytes = ((SIZE_T)str.GetLength() + 1) * sizeof(TCHAR);
  HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, nBytes);
  if (hMem != NULL) {
    memcpy(::GlobalLock(hMem), (LPCTSTR)str, nBytes);
    ::GlobalUnlock(hMem);
#ifdef _UNICODE
    ::SetClipboardData(CF_UNICODETEXT, hMem);
#else
    ::SetClipboardData(CF_TEXT, hMem);
#endif
  }
  ::CloseClipboard();
  return hMem != NULL;
}

// ---------------------------------------------------------------------
// CMFCWindowsManagerDialog

enum {
  kWindowsListID = 100,
  kWindowsActivateID = 101,
  kWindowsSaveID = 102,
  kWindowsCloseID = 103,
  kWindowsCascadeID = 104,
  kWindowsTileHorzID = 105,
  kWindowsTileVertID = 106,
  kWindowsMinimizeID = 107
};

BEGIN_MESSAGE_MAP(CMFCWindowsManagerDialog, CDialogEx)
  ON_BN_CLICKED(kWindowsActivateID, CMFCWindowsManagerDialog::OnActivate)
  ON_BN_CLICKED(kWindowsSaveID, CMFCWindowsManagerDialog::OnSave)
  ON_BN_CLICKED(kWindowsCloseID, CMFCWindowsManagerDialog::OnCloseWindows)
  ON_BN_CLICKED(kWindowsCascadeID, CMFCWindowsManagerDialog::OnCascade)
  ON_BN_CLICKED(kWindowsTileHorzID, CMFCWindowsManagerDialog::OnTileHorz)
  ON_BN_CLICKED(kWindowsTileVertID, CMFCWindowsManagerDialog::OnTileVert)
  ON_BN_CLICKED(kWindowsMinimizeID, CMFCWindowsManagerDialog::OnMinimize)
  ON_BN_CLICKED(ID_HELP, CMFCWindowsManagerDialog::OnWindowHelp)
  ON_LBN_SELCHANGE(kWindowsListID, CMFCWindowsManagerDialog::OnSelChange)
  ON_LBN_DBLCLK(kWindowsListID, CMFCWindowsManagerDialog::OnDblClkList)
END_MESSAGE_MAP()

CMFCWindowsManagerDialog::CMFCWindowsManagerDialog(CMDIFrameWndEx* pMDIFrame, BOOL bHelpButton)
    : m_pMDIFrame(pMDIFrame), m_bHelpButton(bHelpButton) {
  static const struct {
    UINT nID;
    LPCWSTR lpszText;
  } buttons[] = {{kWindowsActivateID, L"&Activate"},        {IDOK, L"OK"},
                 {kWindowsSaveID, L"&Save"},                {kWindowsCloseID, L"&Close Window(s)"},
                 {kWindowsCascadeID, L"Casca&de"},          {kWindowsTileHorzID, L"Tile &Horizontally"},
                 {kWindowsTileVertID, L"&Tile Vertically"}, {kWindowsMinimizeID, L"&Minimize"}};
  const int nButtons = sizeof(buttons) / sizeof(buttons[0]);
  int cy = 14 + 17 * (nButtons + (bHelpButton ? 1 : 0));
  CAfxDlgTemplate dt(DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_CENTER, 270, cy, L"Windows");
  dt.AddItem(0x82, SS_LEFT, 7, 7, 180, 8, (WORD)-1, L"Select &window:");
  dt.AddItem(0x83, LBS_NOTIFY | LBS_EXTENDEDSEL | WS_VSCROLL | WS_BORDER | WS_TABSTOP | LBS_NOINTEGRALHEIGHT, 7, 17,
             182, cy - 24, kWindowsListID, L"");
  for (int i = 0; i < nButtons; i++)
    dt.AddItem(0x80, (buttons[i].nID == IDOK ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON) | WS_TABSTOP, 196, 7 + 17 * i, 67, 14,
               (WORD)buttons[i].nID, buttons[i].lpszText);
  if (bHelpButton) dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 196, 7 + 17 * nButtons, 67, 14, ID_HELP, L"&Help");
  _AfxInitModalTemplate(this, dt, m_template, pMDIFrame);
}

CMFCWindowsManagerDialog::~CMFCWindowsManagerDialog() {}

BOOL CMFCWindowsManagerDialog::OnInitDialog() {
  CDialogEx::OnInitDialog();
  m_wndList.SubclassDlgItem(kWindowsListID, this);
  FillWindowList();
  SelActive();
  UpdateButtons();
  return TRUE;
}

int CMFCWindowsManagerDialog::GetWindowCount() const {
  return m_wndList.m_hWnd != NULL ? m_wndList.GetCount() : 0;
}

CWnd* CMFCWindowsManagerDialog::GetWindow(int iIndex) const {
  if (iIndex < 0 || iIndex >= GetWindowCount()) return NULL;
  return CWnd::FromHandle((HWND)m_wndList.GetItemData(iIndex));
}

void CMFCWindowsManagerDialog::FillWindowList() {
  m_wndList.ResetContent();
  if (m_pMDIFrame == NULL) return;
  for (HWND h = ::GetWindow(m_pMDIFrame->m_hWndMDIClient, GW_CHILD); h != NULL; h = ::GetWindow(h, GW_HWNDNEXT)) {
    // The MDI tabs' stand-ins and other helpers are not child frames.
    CWnd* pWnd = CWnd::FromHandlePermanent(h);
    if (pWnd == NULL || !pWnd->IsKindOf(RUNTIME_CLASS(CMDIChildWnd))) continue;
    CString strTitle;
    pWnd->GetWindowText(strTitle);
    int i = m_wndList.AddString(strTitle);
    m_wndList.SetItemData(i, (DWORD_PTR)h);
  }
}

void CMFCWindowsManagerDialog::SelActive() {
  if (m_pMDIFrame == NULL) return;
  CMDIChildWnd* pActive = m_pMDIFrame->MDIGetActive();
  m_wndList.SetSel(-1, FALSE);
  for (int i = 0; i < m_wndList.GetCount(); i++)
    if (pActive != NULL && (HWND)m_wndList.GetItemData(i) == pActive->m_hWnd) {
      m_wndList.SetSel(i, TRUE);
      m_wndList.SetCaretIndex(i);
    }
}

void CMFCWindowsManagerDialog::UpdateButtons() {
  int nSel = m_wndList.GetSelCount();
  GetDlgItem(kWindowsActivateID)->EnableWindow(nSel == 1);
  GetDlgItem(IDOK)->EnableWindow(nSel == 1);
  GetDlgItem(kWindowsSaveID)->EnableWindow(nSel > 0);
  GetDlgItem(kWindowsCloseID)->EnableWindow(nSel > 0);
  GetDlgItem(kWindowsMinimizeID)->EnableWindow(nSel > 0);
  BOOL bAny = m_wndList.GetCount() > 0;
  GetDlgItem(kWindowsCascadeID)->EnableWindow(bAny);
  GetDlgItem(kWindowsTileHorzID)->EnableWindow(bAny);
  GetDlgItem(kWindowsTileVertID)->EnableWindow(bAny);
}

void CMFCWindowsManagerDialog::MDIMessage(UINT msg, WPARAM wParam) {
  if (m_pMDIFrame != NULL) ::SendMessage(m_pMDIFrame->m_hWndMDIClient, msg, wParam, 0);
}

void CMFCWindowsManagerDialog::OnActivate() {
  if (m_wndList.GetSelCount() != 1) return;
  int iSel;
  m_wndList.GetSelItems(1, &iSel);
  CWnd* pChild = GetWindow(iSel);
  if (pChild == NULL) return;
  if (pChild->IsIconic()) pChild->ShowWindow(SW_RESTORE);
  ::SendMessage(m_pMDIFrame->m_hWndMDIClient, WM_MDIACTIVATE, (WPARAM)pChild->m_hWnd, 0);
  EndDialog(IDOK);
}

void CMFCWindowsManagerDialog::OnOK() { OnActivate(); }

void CMFCWindowsManagerDialog::OnSave() {
  for (int i = 0; i < m_wndList.GetCount(); i++) {
    if (m_wndList.GetSel(i) <= 0) continue;
    CFrameWnd* pFrame = DYNAMIC_DOWNCAST(CFrameWnd, GetWindow(i));
    CDocument* pDoc = pFrame != NULL ? pFrame->GetActiveDocument() : NULL;
    if (pDoc != NULL) pDoc->DoFileSave();
  }
}

void CMFCWindowsManagerDialog::OnCloseWindows() {
  // The list changes while the windows close: collect them first.
  CArray<HWND, HWND> arWnds;
  for (int i = 0; i < m_wndList.GetCount(); i++)
    if (m_wndList.GetSel(i) > 0) arWnds.Add((HWND)m_wndList.GetItemData(i));
  for (INT_PTR i = 0; i < arWnds.GetSize(); i++)
    if (::IsWindow(arWnds[i])) ::SendMessage(arWnds[i], WM_CLOSE, 0, 0);
  FillWindowList();
  SelActive();
  UpdateButtons();
}

void CMFCWindowsManagerDialog::OnCascade() { MDIMessage(WM_MDICASCADE, 0); }

void CMFCWindowsManagerDialog::OnTileHorz() { MDIMessage(WM_MDITILE, MDITILE_HORIZONTAL); }

void CMFCWindowsManagerDialog::OnTileVert() { MDIMessage(WM_MDITILE, MDITILE_VERTICAL); }

void CMFCWindowsManagerDialog::OnMinimize() {
  for (int i = 0; i < m_wndList.GetCount(); i++) {
    CWnd* pChild = m_wndList.GetSel(i) > 0 ? GetWindow(i) : NULL;
    if (pChild != NULL) pChild->ShowWindow(SW_MINIMIZE);
  }
}

void CMFCWindowsManagerDialog::OnSelChange() { UpdateButtons(); }

void CMFCWindowsManagerDialog::OnDblClkList() { OnActivate(); }

void CMFCWindowsManagerDialog::OnWindowHelp() {
  if (m_pMDIFrame != NULL) m_pMDIFrame->SendMessage(WM_COMMAND, ID_HELP);
}

// ---------------------------------------------------------------------
// CMFCKeyMapDialog

enum { kKeyMapCategoryID = 101, kKeyMapListID = 102, kKeyMapPrintID = 103, kKeyMapCopyID = 104 };

BEGIN_MESSAGE_MAP(CMFCKeyMapDialog, CDialogEx)
  ON_CBN_SELCHANGE(kKeyMapCategoryID, CMFCKeyMapDialog::OnSelChangeCategory)
  ON_BN_CLICKED(kKeyMapCopyID, CMFCKeyMapDialog::OnCopy)
  ON_BN_CLICKED(kKeyMapPrintID, CMFCKeyMapDialog::OnPrint)
  ON_NOTIFY(LVN_COLUMNCLICK, kKeyMapListID, CMFCKeyMapDialog::OnColumnClick)
END_MESSAGE_MAP()

CMFCKeyMapDialog::CMFCKeyMapDialog(CFrameWnd* pWndParentFrame, BOOL bEnablePrint)
    : m_pWndParentFrame(pWndParentFrame), m_bEnablePrint(bEnablePrint), m_nSortedCol(0), m_bSortAscending(TRUE),
      m_hAccelTable(NULL), m_lpAccel(NULL), m_nAccelSize(0), m_pDlgCust(NULL) {
  CAfxDlgTemplate dt(DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_CENTER, 320, 200, L"Keyboard Map");
  dt.AddItem(0x82, SS_LEFT, 7, 9, 40, 8, (WORD)-1, L"&Category:");
  dt.AddItem(0x85, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 50, 7, 150, 120, kKeyMapCategoryID, L"");
  if (bEnablePrint) dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 149, 179, 50, 14, kKeyMapPrintID, L"&Print...");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 206, 179, 50, 14, kKeyMapCopyID, L"C&opy");
  dt.AddItem(0x80, BS_DEFPUSHBUTTON | WS_TABSTOP, 263, 179, 50, 14, IDCANCEL, L"Close");
  _AfxInitModalTemplate(this, dt, m_template, pWndParentFrame);
}

CMFCKeyMapDialog::~CMFCKeyMapDialog() {
  delete[] m_lpAccel;
  delete m_pDlgCust;
}

BOOL CMFCKeyMapDialog::OnInitDialog() {
  CDialogEx::OnInitDialog();
  m_wndCategoryList.SubclassDlgItem(kKeyMapCategoryID, this);
  // The list control, under the category box and above the buttons.
  CRect rectList(7, 26, 313, 172);
  MapDialogRect(rectList);
  m_KeymapList.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                      rectList, this, kKeyMapListID);
  m_KeymapList.SetFont(GetFont());
  m_KeymapList.SetExtendedStyle(LVS_EX_FULLROWSELECT);
  m_KeymapList.SetWindowPos(GetDlgItem(kKeyMapCategoryID), 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

  // The keys: the frame's accelerators (the main window's when it has none).
  CFrameWnd* pFrame = m_pWndParentFrame != NULL ? m_pWndParentFrame : DYNAMIC_DOWNCAST(CFrameWnd, AfxGetMainWnd());
  m_hAccelTable = pFrame != NULL ? pFrame->m_hAccelTable : NULL;
  if (m_hAccelTable != NULL) {
    m_nAccelSize = ::CopyAcceleratorTable(m_hAccelTable, NULL, 0);
    m_lpAccel = new ACCEL[m_nAccelSize > 0 ? m_nAccelSize : 1];
    ::CopyAcceleratorTable(m_hAccelTable, m_lpAccel, m_nAccelSize);
  }

  // The categories: the commands of the frame's menus, as the Customize
  // window shows them.
  m_pDlgCust = new CMFCToolBarsCustomizeDialog(pFrame, TRUE);
  m_pDlgCust->_AddDefaultCategories();
  m_pDlgCust->FillCategoriesComboBox(m_wndCategoryList, FALSE);
  OnSetColumns();
  SetColumnsWidth();
  if (m_wndCategoryList.GetCount() > 0) {
    m_wndCategoryList.SetCurSel(0);
    OnSelChangeCategory();
  }
  return TRUE;
}

void CMFCKeyMapDialog::OnSetColumns() {
  m_KeymapList.InsertColumn(0, _T("Command"));
  m_KeymapList.InsertColumn(1, _T("Keys"));
  m_KeymapList.InsertColumn(2, _T("Description"));
}

void CMFCKeyMapDialog::SetColumnsWidth() {
  CRect rect;
  m_KeymapList.GetClientRect(rect);
  int cx = rect.Width() - ::GetSystemMetrics(SM_CXVSCROLL);
  m_KeymapList.SetColumnWidth(0, cx * 3 / 10);
  m_KeymapList.SetColumnWidth(1, cx * 2 / 10);
  m_KeymapList.SetColumnWidth(2, cx - cx * 3 / 10 - cx * 2 / 10);
}

void CMFCKeyMapDialog::OnSelChangeCategory() {
  m_KeymapList.DeleteAllItems();
  int iCategory = m_wndCategoryList.GetCurSel();
  CObList* pList = iCategory >= 0 ? (CObList*)m_wndCategoryList.GetItemDataPtr(iCategory) : NULL;
  if (pList == NULL || pList == (void*)-1) return;
  int nItem = 0;
  for (POSITION pos = pList->GetHeadPosition(); pos != NULL;) {
    CMFCToolBarButton* pButton = (CMFCToolBarButton*)pList->GetNext(pos);
    if (pButton->m_nID == 0 || pButton->m_nID == (UINT)-1) continue;
    OnInsertItem(pButton, nItem++);
  }
}

void CMFCKeyMapDialog::OnInsertItem(CMFCToolBarButton* pButton, int nItem) {
  CString strText = pButton->m_strText;
  if (strText.IsEmpty() && m_pDlgCust != NULL) m_pDlgCust->GetCommandName(pButton->m_nID, strText);
  int i = m_KeymapList.InsertItem(nItem, _AfxPlainCommandText(strText));
  m_KeymapList.SetItemData(i, pButton->m_nID);
  m_KeymapList.SetItemText(i, 1, GetCommandKeys(pButton->m_nID));
  m_KeymapList.SetItemText(i, 2, _AfxCommandPrompt(pButton->m_nID));
}

CString CMFCKeyMapDialog::GetCommandKeys(UINT uiCmdID) const {
  CString str;
  for (int i = 0; i < m_nAccelSize; i++) {
    if (m_lpAccel[i].cmd != uiCmdID) continue;
    if (!str.IsEmpty()) str += CKeyboardManager::m_strDelimiter;
    str += CKeyboardManager::GetKeyName(m_lpAccel[i]);
  }
  return str;
}

CString CMFCKeyMapDialog::FormatItem(int nItem) const {
  CListCtrl& list = const_cast<CListCtrl&>(m_KeymapList);
  return list.GetItemText(nItem, 0) + _T("\t") + list.GetItemText(nItem, 1) + _T("\t") + list.GetItemText(nItem, 2);
}

void CMFCKeyMapDialog::CopyKeyMap() {
  CString str = _T("Command\tKeys\tDescription\r\n");
  for (int i = 0; i < m_KeymapList.GetItemCount(); i++) str += FormatItem(i) + _T("\r\n");
  _AfxCopyTextToClipboard(this, str);
}

void CMFCKeyMapDialog::OnCopy() { CopyKeyMap(); }

void CMFCKeyMapDialog::OnPrint() { PrintKeyMap(); }

// The left edges of the three columns on a page cx wide.
static void _AfxKeyMapColumns(int cx, int x[4]) {
  x[0] = 0;
  x[1] = cx * 3 / 10;
  x[2] = cx / 2;
  x[3] = cx;
}

int CMFCKeyMapDialog::OnPrintHeader(CDC& dc, int nPage, int cx) const {
  static const LPCTSTR titles[] = {_T("Command"), _T("Keys"), _T("Description")};
  int x[4];
  _AfxKeyMapColumns(cx, x);
  TEXTMETRIC tm;
  dc.GetTextMetrics(&tm);
  int cyLine = tm.tmHeight + tm.tmExternalLeading;
  CString strPage;
  strPage.Format(_T("Page %d"), nPage);
  dc.TextOut(0, 0, strPage);
  for (int i = 0; i < 3; i++) dc.TextOut(x[i], cyLine * 2, titles[i]);
  int y = cyLine * 3 + cyLine / 2;
  dc.MoveTo(0, y - cyLine / 4);
  dc.LineTo(cx, y - cyLine / 4);
  return y;
}

int CMFCKeyMapDialog::OnPrintItem(CDC& dc, int nItem, int y, int cx, BOOL bCalcOnly) const {
  int x[4];
  _AfxKeyMapColumns(cx, x);
  CListCtrl& list = const_cast<CListCtrl&>(m_KeymapList);
  int cyItem = 0;
  for (int i = 0; i < 3; i++) {
    CString str = list.GetItemText(nItem, i);
    CRect rect(x[i], y, x[i + 1] - 8, y);
    dc.DrawText(str, rect, DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
    rect.right = x[i + 1] - 8;
    if (!bCalcOnly) dc.DrawText(str, rect, DT_WORDBREAK | DT_NOPREFIX);
    cyItem = max(cyItem, rect.Height());
  }
  TEXTMETRIC tm;
  dc.GetTextMetrics(&tm);
  return max(cyItem, (int)tm.tmHeight) + tm.tmExternalLeading;
}

void CMFCKeyMapDialog::PrintKeyMap() {
  CPrintDialog dlg(FALSE, PD_ALLPAGES | PD_NOPAGENUMS | PD_NOSELECTION | PD_RETURNDC, this);
  if (dlg.DoModal() != IDOK || dlg.GetPrinterDC() == NULL) return;
  CDC dc;
  dc.Attach(dlg.GetPrinterDC());
  DOCINFO di;
  memset(&di, 0, sizeof(di));
  di.cbSize = sizeof(di);
  di.lpszDocName = _T("Keyboard Map");
  // A margin of a half inch on each side.
  int cxMargin = dc.GetDeviceCaps(LOGPIXELSX) / 2, cyMargin = dc.GetDeviceCaps(LOGPIXELSY) / 2;
  int cx = dc.GetDeviceCaps(HORZRES) - 2 * cxMargin, cy = dc.GetDeviceCaps(VERTRES) - 2 * cyMargin;
  if (dc.StartDoc(&di) > 0) {
    int nItems = m_KeymapList.GetItemCount();
    for (int nItem = 0, nPage = 1; nItem < nItems || nPage == 1; nPage++) {
      dc.StartPage();
      dc.SetViewportOrg(cxMargin, cyMargin);
      int y = OnPrintHeader(dc, nPage, cx);
      // Each page takes the items that fit, and at least one.
      for (BOOL bFirst = TRUE; nItem < nItems; nItem++, bFirst = FALSE) {
        int cyItem = OnPrintItem(dc, nItem, y, cx, TRUE);
        if (!bFirst && y + cyItem > cy) break;
        y += OnPrintItem(dc, nItem, y, cx, FALSE);
      }
      dc.EndPage();
    }
    dc.EndDoc();
  }
  dc.DeleteDC();
}

// The sort of the key map's rows: the column and its direction.
struct AFX_KEYMAP_SORT {
  CListCtrl* pList;
  int nCol;
  BOOL bAscending;
};

static int CALLBACK _AfxCompareKeyMapItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort) {
  AFX_KEYMAP_SORT* pSort = (AFX_KEYMAP_SORT*)lParamSort;
  int n = pSort->pList->GetItemText((int)lParam1, pSort->nCol).CompareNoCase(
      pSort->pList->GetItemText((int)lParam2, pSort->nCol));
  return pSort->bAscending ? n : -n;
}

void CMFCKeyMapDialog::OnColumnClick(NMHDR* pNMHDR, LRESULT* pResult) {
  NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;
  int nCol = pNMListView->iSubItem;
  m_bSortAscending = nCol == m_nSortedCol ? !m_bSortAscending : TRUE;
  m_nSortedCol = nCol;
  AFX_KEYMAP_SORT sort = {&m_KeymapList, nCol, m_bSortAscending};
  m_KeymapList.SortItemsEx(_AfxCompareKeyMapItems, (DWORD_PTR)&sort);
  *pResult = 0;
}

// ---------------------------------------------------------------------
// CMFCMousePropertyPage

IMPLEMENT_DYNCREATE(CMFCMousePropertyPage, CMFCPropertyPage)

enum { kMouseViewsID = 101, kMouseCommandsID = 102, kMouseDescriptionID = 103 };

BEGIN_MESSAGE_MAP(CMFCMousePropertyPage, CMFCPropertyPage)
  ON_LBN_SELCHANGE(kMouseViewsID, CMFCMousePropertyPage::OnSelChangeListOfViews)
  ON_LBN_SELCHANGE(kMouseCommandsID, CMFCMousePropertyPage::OnSelChangeListOfCommands)
END_MESSAGE_MAP()

CMFCMousePropertyPage::CMFCMousePropertyPage() : m_iCurrViewId(-1), m_pParentFrame(NULL), m_pDlgCust(NULL) {
  CAfxDlgTemplate dt(WS_CHILD | WS_DISABLED | WS_CAPTION, 230, 150, L"Mouse");
  dt.AddItem(0x82, SS_LEFT, 7, 7, 100, 8, (WORD)-1, L"&Select view:");
  dt.AddItem(0x83, LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP | LBS_NOINTEGRALHEIGHT, 7, 17, 100, 80,
             kMouseViewsID, L"");
  dt.AddItem(0x82, SS_LEFT, 115, 7, 108, 8, (WORD)-1, L"Double-click &action:");
  dt.AddItem(0x83, LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP | LBS_NOINTEGRALHEIGHT, 115, 17, 108, 80,
             kMouseCommandsID, L"");
  dt.AddItem(0x82, SS_LEFT, 7, 103, 216, 8, (WORD)-1, L"Description:");
  dt.AddItem(0x82, SS_LEFT | WS_BORDER, 7, 113, 216, 30, kMouseDescriptionID, L"");
  m_template.SetSize(dt.GetSize());
  memcpy(m_template.GetData(), dt.GetTemplate(), (size_t)dt.GetSize());
  m_psp.dwFlags |= PSP_DLGINDIRECT;
  m_psp.pResource = (LPCDLGTEMPLATE)m_template.GetData();
}

CMFCMousePropertyPage::~CMFCMousePropertyPage() { delete m_pDlgCust; }

BOOL CMFCMousePropertyPage::OnInitDialog() {
  CMFCPropertyPage::OnInitDialog();
  m_wndListOfViews.SubclassDlgItem(kMouseViewsID, this);
  m_wndListOfCommands.SubclassDlgItem(kMouseCommandsID, this);
  m_wndCommandDescription.SubclassDlgItem(kMouseDescriptionID, this);
  if (afxMouseManager != NULL) {
    CStringList lstViews;
    afxMouseManager->GetViewNames(lstViews);
    for (POSITION pos = lstViews.GetHeadPosition(); pos != NULL;) {
      const CString& strView = lstViews.GetNext(pos);
      int i = m_wndListOfViews.AddString(strView);
      m_wndListOfViews.SetItemData(i, (DWORD_PTR)afxMouseManager->GetViewIdByName(strView));
    }
  }
  // The commands: each command of the frame's menus once.
  CFrameWnd* pFrame = m_pParentFrame != NULL ? m_pParentFrame : DYNAMIC_DOWNCAST(CFrameWnd, AfxGetMainWnd());
  m_pDlgCust = new CMFCToolBarsCustomizeDialog(pFrame, TRUE);
  m_pDlgCust->_AddDefaultCategories();
  m_pDlgCust->FillAllCommandsList(m_wndListOfCommands);
  int i = m_wndListOfCommands.InsertString(0, _T("<None>"));
  m_wndListOfCommands.SetItemData(i, 0);
  if (m_wndListOfViews.GetCount() > 0) {
    m_wndListOfViews.SetCurSel(0);
    OnSelChangeListOfViews();
  }
  return TRUE;
}

int CMFCMousePropertyPage::GetSelectedViewId() const {
  int i = m_wndListOfViews.GetCurSel();
  return i >= 0 ? (int)m_wndListOfViews.GetItemData(i) : -1;
}

void CMFCMousePropertyPage::OnSelChangeListOfViews() {
  m_iCurrViewId = GetSelectedViewId();
  SelectCommand();
}

void CMFCMousePropertyPage::SelectCommand() {
  UINT uiCmd = afxMouseManager != NULL && m_iCurrViewId >= 0 ? afxMouseManager->GetViewDblClickCommand(m_iCurrViewId) : 0;
  int iSel = 0;
  for (int i = 0; i < m_wndListOfCommands.GetCount(); i++)
    if ((UINT)m_wndListOfCommands.GetItemData(i) == uiCmd) iSel = i;
  m_wndListOfCommands.SetCurSel(iSel);
  m_strCommandDescription = _AfxCommandPrompt(uiCmd);
  m_wndCommandDescription.SetWindowText(m_strCommandDescription);
}

void CMFCMousePropertyPage::OnSelChangeListOfCommands() {
  int i = m_wndListOfCommands.GetCurSel();
  if (i < 0 || m_iCurrViewId < 0 || afxMouseManager == NULL) return;
  UINT uiCmd = (UINT)m_wndListOfCommands.GetItemData(i);
  afxMouseManager->SetCommandForDblClk(m_iCurrViewId, uiCmd);
  m_strCommandDescription = _AfxCommandPrompt(uiCmd);
  m_wndCommandDescription.SetWindowText(m_strCommandDescription);
}

// ---------------------------------------------------------------------
// CMFCImageEditorDialog

enum {
  kImagePenID = 110,  // the tools, in IMAGE_EDIT_MODE's order
  kImagePaletteID = 120,
  kImageClearID = 130,
  kImageCopyID = 131,
  kImagePasteID = 132,
  kImagePaintAreaID = 140
};

// The color of a new or cleared image: the color that toolbars draw as
// the background.
static const COLORREF _afxImageBackground = RGB(192, 192, 192);

// Calls fn(pDC) with a memory DC that holds bmp.
template <class TFn>
static void _AfxWithBitmapDC(CBitmap& bmp, TFn fn) {
  CWindowDC dcScreen(NULL);
  CDC dc;
  dc.CreateCompatibleDC(&dcScreen);
  CBitmap* pOld = dc.SelectObject(&bmp);
  fn(&dc);
  dc.SelectObject(pOld);
}

// The large grid of the image's pixels; the mouse draws with the tool.
class CMFCImagePaintArea : public CWnd {
public:
  CMFCImagePaintArea(CMFCImageEditorDialog* pDlg) : m_pDlg(pDlg), m_nCell(1), m_ptStart(-1, -1), m_ptEnd(-1, -1) {}

  // The size of a pixel's cell, to fit the image in the area.
  void CalcCellSize() {
    CRect rect;
    GetClientRect(rect);
    CSize size = m_pDlg->m_sizeImage;
    m_nCell = max(1, min(rect.Width() / max(1, (int)size.cx), rect.Height() / max(1, (int)size.cy)));
  }
  CPoint PixelToPoint(int x, int y) const { return CPoint(x * m_nCell + m_nCell / 2, y * m_nCell + m_nCell / 2); }

protected:
  // The pixel under a client point, or (-1, -1) outside the image.
  CPoint PointToPixel(CPoint point) const {
    CPoint pt(point.x / m_nCell, point.y / m_nCell);
    if (point.x < 0 || point.y < 0 || pt.x >= m_pDlg->m_sizeImage.cx || pt.y >= m_pDlg->m_sizeImage.cy)
      return CPoint(-1, -1);
    return pt;
  }

  // Draws the shape tool's figure from start to end on pDC (in pixels).
  void DrawShape(CDC* pDC, CPoint ptStart, CPoint ptEnd) {
    CPen pen(PS_SOLID, 1, m_pDlg->m_color);
    CPen* pOldPen = pDC->SelectObject(&pen);
    CGdiObject* pOldBrush = pDC->SelectStockObject(NULL_BRUSH);
    CRect rect(ptStart, ptEnd);
    rect.NormalizeRect();
    rect.InflateRect(0, 0, 1, 1);  // the end pixel is part of the figure
    switch (m_pDlg->m_Mode) {
      case CMFCImageEditorDialog::IMAGE_EDIT_MODE_LINE:
        pDC->MoveTo(ptStart);
        pDC->LineTo(ptEnd);
        pDC->SetPixel(ptEnd, m_pDlg->m_color);  // LineTo leaves out the last pixel
        break;
      case CMFCImageEditorDialog::IMAGE_EDIT_MODE_RECT:
        pDC->Rectangle(rect);
        break;
      case CMFCImageEditorDialog::IMAGE_EDIT_MODE_ELLIPSE:
        pDC->Ellipse(rect);
        break;
      default:
        break;
    }
    pDC->SelectObject(pOldBrush);
    pDC->SelectObject(pOldPen);
  }

  // Fills the area of pixels with the color of pt with the current color.
  void FloodFill(CDC* pDC, CPoint pt) {
    COLORREF colorOld = pDC->GetPixel(pt);
    COLORREF colorNew = m_pDlg->m_color;
    if (colorOld == colorNew) return;
    CSize size = m_pDlg->m_sizeImage;
    CArray<CPoint, CPoint> stack;
    stack.Add(pt);
    while (stack.GetSize() > 0) {
      CPoint p = stack[stack.GetSize() - 1];
      stack.SetSize(stack.GetSize() - 1);
      if (p.x < 0 || p.y < 0 || p.x >= size.cx || p.y >= size.cy || pDC->GetPixel(p) != colorOld) continue;
      pDC->SetPixel(p, colorNew);
      stack.Add(CPoint(p.x + 1, p.y));
      stack.Add(CPoint(p.x - 1, p.y));
      stack.Add(CPoint(p.x, p.y + 1));
      stack.Add(CPoint(p.x, p.y - 1));
    }
  }

  afx_msg void OnPaint() {
    CPaintDC dc(this);
    CRect rectClient;
    GetClientRect(rectClient);
    dc.FillSolidRect(rectClient, ::GetSysColor(COLOR_APPWORKSPACE));
    CSize size = m_pDlg->m_sizeImage;
    _AfxWithBitmapDC(m_pDlg->m_bitmap, [&](CDC* pDC) {
      // The shape that the mouse drags shows before it goes in the image.
      CBitmap bmpTemp;
      CDC dcTemp;
      dcTemp.CreateCompatibleDC(pDC);
      bmpTemp.CreateCompatibleBitmap(pDC, size.cx, size.cy);
      CBitmap* pOld = dcTemp.SelectObject(&bmpTemp);
      dcTemp.BitBlt(0, 0, size.cx, size.cy, pDC, 0, 0, SRCCOPY);
      if (m_ptStart.x >= 0 && m_ptEnd.x >= 0) DrawShape(&dcTemp, m_ptStart, m_ptEnd);
      dc.StretchBlt(0, 0, size.cx * m_nCell, size.cy * m_nCell, &dcTemp, 0, 0, size.cx, size.cy, SRCCOPY);
      dcTemp.SelectObject(pOld);
    });
    // The grid, when the cells are large enough to show it.
    if (m_nCell >= 4) {
      CPen pen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
      CPen* pOldPen = dc.SelectObject(&pen);
      for (int x = 0; x <= size.cx; x++) {
        dc.MoveTo(x * m_nCell, 0);
        dc.LineTo(x * m_nCell, size.cy * m_nCell);
      }
      for (int y = 0; y <= size.cy; y++) {
        dc.MoveTo(0, y * m_nCell);
        dc.LineTo(size.cx * m_nCell, y * m_nCell);
      }
      dc.SelectObject(pOldPen);
    }
  }

  afx_msg void OnLButtonDown(UINT, CPoint point) {
    CPoint pt = PointToPixel(point);
    if (pt.x < 0) return;
    switch (m_pDlg->m_Mode) {
      case CMFCImageEditorDialog::IMAGE_EDIT_MODE_PEN:
        _AfxWithBitmapDC(m_pDlg->m_bitmap, [&](CDC* pDC) { pDC->SetPixel(pt, m_pDlg->m_color); });
        m_ptEnd = pt;
        SetCapture();
        m_pDlg->Changed();
        break;
      case CMFCImageEditorDialog::IMAGE_EDIT_MODE_FILL:
        _AfxWithBitmapDC(m_pDlg->m_bitmap, [&](CDC* pDC) { FloodFill(pDC, pt); });
        m_pDlg->Changed();
        break;
      case CMFCImageEditorDialog::IMAGE_EDIT_MODE_COLOR:
        m_pDlg->OnPickColor(m_pDlg->GetPixel(pt.x, pt.y));
        break;
      default:  // the shapes
        m_ptStart = m_ptEnd = pt;
        SetCapture();
        Invalidate(FALSE);
        break;
    }
  }

  afx_msg void OnMouseMove(UINT nFlags, CPoint point) {
    if (GetCapture() != this || !(nFlags & MK_LBUTTON)) return;
    CPoint pt = PointToPixel(point);
    if (pt.x < 0 || pt == m_ptEnd) return;
    if (m_pDlg->m_Mode == CMFCImageEditorDialog::IMAGE_EDIT_MODE_PEN) {
      // A line from the last pixel, so that a fast mouse leaves no gaps.
      CPoint ptFrom = m_ptEnd;
      _AfxWithBitmapDC(m_pDlg->m_bitmap, [&](CDC* pDC) {
        CPen pen(PS_SOLID, 1, m_pDlg->m_color);
        CPen* pOld = pDC->SelectObject(&pen);
        pDC->MoveTo(ptFrom);
        pDC->LineTo(pt);
        pDC->SetPixel(pt, m_pDlg->m_color);
        pDC->SelectObject(pOld);
      });
      m_ptEnd = pt;
      m_pDlg->Changed();
      return;
    }
    m_ptEnd = pt;
    Invalidate(FALSE);
  }

  afx_msg void OnLButtonUp(UINT, CPoint) {
    if (GetCapture() != this) return;
    ReleaseCapture();
    if (m_ptStart.x >= 0) {
      CPoint ptStart = m_ptStart, ptEnd = m_ptEnd;
      _AfxWithBitmapDC(m_pDlg->m_bitmap, [&](CDC* pDC) { DrawShape(pDC, ptStart, ptEnd); });
    }
    m_ptStart = m_ptEnd = CPoint(-1, -1);
    m_pDlg->Changed();
  }

  afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
  DECLARE_MESSAGE_MAP()

  CMFCImageEditorDialog* m_pDlg;
  int m_nCell;
  CPoint m_ptStart, m_ptEnd;  // the shape that the mouse drags
};

BEGIN_MESSAGE_MAP(CMFCImagePaintArea, CWnd)
  ON_WM_PAINT()
  ON_WM_LBUTTONDOWN()
  ON_WM_MOUSEMOVE()
  ON_WM_LBUTTONUP()
  ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CMFCImageEditorDialog, CDialogEx)
  ON_WM_PAINT()
END_MESSAGE_MAP()

CMFCImageEditorDialog::CMFCImageEditorDialog(CBitmap* pBitmap, CWnd* pParent, int)
    : m_pBitmap(pBitmap), m_sizeImage(0, 0), m_pPaintArea(NULL), m_pPalette(NULL), m_Mode(IMAGE_EDIT_MODE_PEN),
      m_color(RGB(0, 0, 0)) {
  static const LPCWSTR tools[] = {L"&Pen", L"&Fill", L"&Line", L"&Rectangle", L"&Ellipse", L"Pic&k"};
  CAfxDlgTemplate dt(DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_CENTER, 260, 200, L"Image Editor");
  dt.AddItem(0x82, SS_LEFT, 165, 7, 60, 8, (WORD)-1, L"Preview:");
  for (int i = 0; i < 6; i++)
    dt.AddItem(0x80, BS_AUTORADIOBUTTON | BS_PUSHLIKE | WS_TABSTOP | (i == 0 ? WS_GROUP : 0), 165 + (i % 2) * 44,
               50 + (i / 2) * 16, 42, 14, (WORD)(kImagePenID + i), tools[i]);
  dt.AddItem(0x82, SS_LEFT, 165, 100, 60, 8, (WORD)-1, L"Colors:");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP | WS_GROUP, 7, 179, 44, 14, kImageClearID, L"Clea&r");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 55, 179, 44, 14, kImageCopyID, L"&Copy");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 103, 179, 44, 14, kImagePasteID, L"P&aste");
  dt.AddItem(0x80, BS_DEFPUSHBUTTON | WS_TABSTOP, 160, 179, 44, 14, IDOK, L"OK");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 209, 179, 44, 14, IDCANCEL, L"Cancel");
  _AfxInitModalTemplate(this, dt, m_template, pParent);
}

CMFCImageEditorDialog::~CMFCImageEditorDialog() {
  delete m_pPaintArea;
  delete m_pPalette;
}

BOOL CMFCImageEditorDialog::OnInitDialog() {
  CDialogEx::OnInitDialog();
  // The copy that the dialog edits.
  BITMAP bm;
  memset(&bm, 0, sizeof(bm));
  if (m_pBitmap != NULL && m_pBitmap->GetSafeHandle() != NULL) m_pBitmap->GetBitmap(&bm);
  m_sizeImage = CSize(bm.bmWidth > 0 ? bm.bmWidth : 16, bm.bmHeight > 0 ? bm.bmHeight : 16);
  CWindowDC dcScreen(NULL);
  m_bitmap.CreateCompatibleBitmap(&dcScreen, m_sizeImage.cx, m_sizeImage.cy);
  _AfxWithBitmapDC(m_bitmap, [&](CDC* pDC) {
    pDC->FillSolidRect(0, 0, m_sizeImage.cx, m_sizeImage.cy, _afxImageBackground);
    if (bm.bmWidth > 0)
      _AfxWithBitmapDC(*m_pBitmap, [&](CDC* pSrc) { pDC->BitBlt(0, 0, bm.bmWidth, bm.bmHeight, pSrc, 0, 0, SRCCOPY); });
  });

  CRect rectArea(7, 7, 157, 172);
  MapDialogRect(rectArea);
  m_pPaintArea = new CMFCImagePaintArea(this);
  m_pPaintArea->Create(NULL, _T(""), WS_CHILD | WS_VISIBLE | WS_BORDER, rectArea, this, kImagePaintAreaID);
  m_pPaintArea->CalcCellSize();

  m_rectPreview = CRect(165, 17, 253, 46);
  MapDialogRect(m_rectPreview);

  CRect rectPalette(165, 110, 253, 172);
  MapDialogRect(rectPalette);
  m_pPalette = new CMFCColorBar;
  m_pPalette->CreateControl(this, rectPalette, kImagePaletteID, 8);
  m_pPalette->SetColor(m_color);
  CheckRadioButton(kImagePenID, kImagePenID + 5, kImagePenID + m_Mode);
  return TRUE;
}

void CMFCImageEditorDialog::SetMode(IMAGE_EDIT_MODE mode) {
  m_Mode = mode;
  if (m_hWnd != NULL) CheckRadioButton(kImagePenID, kImagePenID + 5, kImagePenID + mode);
}

void CMFCImageEditorDialog::SetColor(COLORREF color) {
  m_color = color;
  if (m_pPalette != NULL && m_pPalette->m_hWnd != NULL) m_pPalette->SetColor(color);
}

COLORREF CMFCImageEditorDialog::GetPixel(int x, int y) const {
  COLORREF color = CLR_INVALID;
  CBitmap& bmp = const_cast<CBitmap&>(m_bitmap);
  if (bmp.GetSafeHandle() != NULL) _AfxWithBitmapDC(bmp, [&](CDC* pDC) { color = pDC->GetPixel(x, y); });
  return color;
}

CPoint CMFCImageEditorDialog::PixelToPoint(int x, int y) const {
  return m_pPaintArea != NULL ? m_pPaintArea->PixelToPoint(x, y) : CPoint(-1, -1);
}

BOOL CMFCImageEditorDialog::OnPickColor(COLORREF color) {
  if (color == CLR_INVALID) return FALSE;
  SetColor(color);
  return TRUE;
}

BOOL CMFCImageEditorDialog::OnCommand(WPARAM wParam, LPARAM lParam) {
  UINT nID = LOWORD(wParam);
  if (nID >= kImagePenID && nID <= kImagePenID + 5) {
    if (HIWORD(wParam) == BN_CLICKED) SetMode((IMAGE_EDIT_MODE)(nID - kImagePenID));
    return TRUE;
  }
  switch (nID) {
    case kImagePaletteID:
      // The palette's "automatic" color is no color; it keeps the old one.
      if (m_pPalette != NULL && m_pPalette->GetColor() != (COLORREF)-1) m_color = m_pPalette->GetColor();
      return TRUE;
    case kImageClearID:
      OnClear();
      return TRUE;
    case kImageCopyID:
      OnCopy();
      return TRUE;
    case kImagePasteID:
      OnPaste();
      return TRUE;
  }
  return CDialogEx::OnCommand(wParam, lParam);
}

void CMFCImageEditorDialog::OnClear() {
  _AfxWithBitmapDC(m_bitmap, [&](CDC* pDC) { pDC->FillSolidRect(0, 0, m_sizeImage.cx, m_sizeImage.cy, _afxImageBackground); });
  Changed();
}

void CMFCImageEditorDialog::OnCopy() {
  // The clipboard takes its own copy of the image.
  CWindowDC dcScreen(NULL);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&dcScreen, m_sizeImage.cx, m_sizeImage.cy);
  _AfxWithBitmapDC(bmp, [&](CDC* pDC) {
    _AfxWithBitmapDC(m_bitmap, [&](CDC* pSrc) { pDC->BitBlt(0, 0, m_sizeImage.cx, m_sizeImage.cy, pSrc, 0, 0, SRCCOPY); });
  });
  if (!OpenClipboard()) return;
  ::EmptyClipboard();
  ::SetClipboardData(CF_BITMAP, bmp.Detach());
  ::CloseClipboard();
}

void CMFCImageEditorDialog::OnPaste() {
  if (!OpenClipboard()) return;
  HBITMAP hBitmap = (HBITMAP)::GetClipboardData(CF_BITMAP);
  if (hBitmap != NULL) {
    // The clipboard keeps its bitmap: this only reads it.
    CBitmap* pSrcBmp = CBitmap::FromHandle(hBitmap);
    BITMAP bm;
    pSrcBmp->GetBitmap(&bm);
    _AfxWithBitmapDC(m_bitmap, [&](CDC* pDC) {
      _AfxWithBitmapDC(*pSrcBmp, [&](CDC* pSrc) {
        pDC->BitBlt(0, 0, min((int)bm.bmWidth, (int)m_sizeImage.cx), min((int)bm.bmHeight, (int)m_sizeImage.cy), pSrc, 0, 0,
                    SRCCOPY);
      });
    });
  }
  ::CloseClipboard();
  Changed();
}

void CMFCImageEditorDialog::Changed() {
  if (m_pPaintArea != NULL) m_pPaintArea->Invalidate(FALSE);
  InvalidateRect(m_rectPreview, FALSE);
}

void CMFCImageEditorDialog::DrawPreview(CDC* pDC) {
  pDC->FillSolidRect(m_rectPreview, ::GetSysColor(COLOR_BTNFACE));
  pDC->DrawEdge(CRect(m_rectPreview), EDGE_SUNKEN, BF_RECT);
  int x = m_rectPreview.left + (m_rectPreview.Width() - m_sizeImage.cx) / 2;
  int y = m_rectPreview.top + (m_rectPreview.Height() - m_sizeImage.cy) / 2;
  _AfxWithBitmapDC(m_bitmap, [&](CDC* pSrc) { pDC->BitBlt(x, y, m_sizeImage.cx, m_sizeImage.cy, pSrc, 0, 0, SRCCOPY); });
}

void CMFCImageEditorDialog::OnPaint() {
  CPaintDC dc(this);
  DrawPreview(&dc);
}

void CMFCImageEditorDialog::OnOK() {
  if (m_pBitmap != NULL) {
    if (m_pBitmap->GetSafeHandle() == NULL) {
      CWindowDC dcScreen(NULL);
      m_pBitmap->CreateCompatibleBitmap(&dcScreen, m_sizeImage.cx, m_sizeImage.cy);
    }
    _AfxWithBitmapDC(*m_pBitmap, [&](CDC* pDC) {
      _AfxWithBitmapDC(m_bitmap, [&](CDC* pSrc) { pDC->BitBlt(0, 0, m_sizeImage.cx, m_sizeImage.cy, pSrc, 0, 0, SRCCOPY); });
    });
  }
  CDialogEx::OnOK();
}
