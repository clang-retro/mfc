// fpribboncustomize.cpp - the ribbon's customize dialogs: the commands
// list box, the Customize window (the quick access toolbar's commands and
// place) and the keyboard dialog. Each dialog builds its template in
// memory.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#include "afximpl.h"
#include <afxwinappex.h>
#include <afxribbonbar.h>
#include <afxribbonbutton.h>
#include <afxribboncategory.h>
#include <afxribbonpanel.h>
#include <afxribboncustomizedialog.h>
#include <afxribbonkeyboardcustomizedialog.h>
#include "afxribbonimpl.h"

// The "Choose commands from" categories that are not ribbon categories.
static const DWORD_PTR kPopularCommands = (DWORD_PTR)-2;
static const DWORD_PTR kAllCommands = (DWORD_PTR)-3;
static const DWORD_PTR kCustomBase = 0x10000;

// Fills a box of categories: the popular commands (the quick access
// toolbar's defaults, when there are some), each category with its main
// category first, all the commands, and the custom categories. An item's
// data is its category, or one of the k constants, or kCustomBase + the
// index of a custom category.
static void _AfxFillRibbonCategories(CComboBox& wndCombo, CMFCRibbonBar* pRibbonBar, const CStringArray* pCustom) {
  wndCombo.ResetContent();
  int nItem = wndCombo.AddString(_T("Popular Commands"));
  wndCombo.SetItemData(nItem, kPopularCommands);
  CMFCRibbonCategory* pMain = pRibbonBar->GetMainCategory();
  if (pMain != NULL) {
    nItem = wndCombo.AddString(pRibbonBar->GetApplicationButton() != NULL &&
                                       !pRibbonBar->GetApplicationButton()->GetToolTipText().IsEmpty()
                                   ? pRibbonBar->GetApplicationButton()->GetToolTipText()
                                   : CString(pMain->GetName()));
    wndCombo.SetItemData(nItem, (DWORD_PTR)pMain);
  }
  for (int i = 0; i < pRibbonBar->GetCategoryCount(); i++) {
    CMFCRibbonCategory* pCategory = pRibbonBar->GetCategory(i);
    if (pCategory == pMain) continue;
    CString strName = pCategory->GetName();
    strName.Remove(_T('&'));
    nItem = wndCombo.AddString(strName);
    wndCombo.SetItemData(nItem, (DWORD_PTR)pCategory);
  }
  nItem = wndCombo.AddString(_T("All Commands"));
  wndCombo.SetItemData(nItem, kAllCommands);
  for (INT_PTR i = 0; pCustom != NULL && i < pCustom->GetSize(); i++) {
    nItem = wndCombo.AddString(pCustom->GetAt(i));
    wndCombo.SetItemData(nItem, kCustomBase + (DWORD_PTR)i);
  }
  wndCombo.SetCurSel(0);
}

// Fills the commands list for the category that the box selects.
static void _AfxFillRibbonCommands(CComboBox& wndCombo, CMFCRibbonCommandsListBox& wndList, CMFCRibbonBar* pRibbonBar,
                                   const CArray<CList<UINT, UINT>*, CList<UINT, UINT>*>* pCustom) {
  int nSel = wndCombo.GetCurSel();
  if (nSel < 0) return;
  DWORD_PTR dw = wndCombo.GetItemData(nSel);
  if (dw == kPopularCommands) {
    CList<UINT, UINT> lstIDs;
    const CMFCRibbonQuickAccessToolBarDefaultState& state = pRibbonBar->_GetQATDefaultState();
    for (int i = 0; i < state.m_arCommands.GetSize(); i++) lstIDs.AddTail(state.m_arCommands[i]);
    wndList.FillFromIDs(lstIDs, FALSE);
  } else if (dw == kAllCommands) {
    wndList.FillAll();
  } else if (dw >= kCustomBase && dw < kCustomBase + 0x10000) {
    if (pCustom != NULL && (INT_PTR)(dw - kCustomBase) < pCustom->GetSize())
      wndList.FillFromIDs(*pCustom->GetAt((INT_PTR)(dw - kCustomBase)), FALSE);
  } else {
    wndList.FillFromCategory((CMFCRibbonCategory*)dw);
  }
  if (wndList.GetCount() > 0) wndList.SetCurSel(0);
}

// ---------------------------------------------------------------------
// CMFCRibbonCommandsListBox

IMPLEMENT_DYNAMIC(CMFCRibbonCommandsListBox, CListBox)

CMFCRibbonCommandsListBox::CMFCRibbonCommandsListBox(CMFCRibbonBar* pRibbonBar, BOOL bIncludeSeparator,
                                                     BOOL bDrawDefaultIcon, BOOL bCommandsOnly)
    : m_pRibbonBar(pRibbonBar),
      m_bIncludeSeparator(bIncludeSeparator),
      m_bDrawDefaultIcon(bDrawDefaultIcon),
      m_bCommandsOnly(bCommandsOnly) {}

CMFCRibbonCommandsListBox::~CMFCRibbonCommandsListBox() {}

CString AFXAPI CMFCRibbonCommandsListBox::GetCommandText(CMFCRibbonBaseElement* pElem) {
  CString strText = pElem->GetText();
  if (strText.IsEmpty()) strText = pElem->GetToolTipText();
  strText.Remove(_T('&'));
  int iNewLine = strText.Find(_T('\n'));
  return iNewLine >= 0 ? strText.Left(iNewLine) : strText;
}

CMFCRibbonBaseElement* CMFCRibbonCommandsListBox::GetCommand(int nIndex) const {
  if (m_hWnd == NULL || nIndex < 0 || nIndex >= GetCount()) return NULL;
  return (CMFCRibbonBaseElement*)GetItemDataPtr(nIndex);
}

CMFCRibbonBaseElement* CMFCRibbonCommandsListBox::GetSelected() const { return GetCommand(GetCurSel()); }

int CMFCRibbonCommandsListBox::GetCommandIndex(UINT uiID) const {
  for (int i = 0; i < GetCount(); i++) {
    CMFCRibbonBaseElement* p = GetCommand(i);
    if (p != NULL && p->GetID() == uiID) return i;
  }
  return -1;
}

BOOL CMFCRibbonCommandsListBox::CanAdd(CMFCRibbonBaseElement* pElem) const {
  if (pElem == NULL || pElem->IsSeparator()) return FALSE;
  UINT nID = pElem->GetID();
  if (m_bCommandsOnly && (nID == 0 || nID == (UINT)-1)) return FALSE;
  // A command the quick access toolbar can hold, with a name to show.
  return pElem->CanBeAddedToQuickAccessToolBar() && !GetCommandText(pElem).IsEmpty();
}

BOOL CMFCRibbonCommandsListBox::AddCommand(CMFCRibbonBaseElement* pCmd, BOOL bSelect, BOOL bDeep) {
  BOOL bAdded = FALSE;
  if (CanAdd(pCmd) && GetCommandIndex(pCmd->GetID()) < 0) {
    int nItem = AddString(GetCommandText(pCmd));
    SetItemDataPtr(nItem, pCmd);
    if (bSelect) SetCurSel(nItem);
    bAdded = TRUE;
  }
  CMFCRibbonButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonButton, pCmd);
  if (bDeep && pButton != NULL)
    for (int i = 0; i < pButton->GetSubItems().GetSize(); i++) AddCommand(pButton->GetSubItems()[i], FALSE, TRUE);
  return bAdded;
}

void CMFCRibbonCommandsListBox::FillFromArray(const CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arElements,
                                              BOOL bDeep, BOOL) {
  SetRedraw(FALSE);
  ResetContent();
  for (int i = 0; i < arElements.GetSize(); i++) AddCommand(arElements[i], FALSE, bDeep);
  SetRedraw(TRUE);
  Invalidate();
}

void CMFCRibbonCommandsListBox::FillFromCategory(CMFCRibbonCategory* pCategory) {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  if (pCategory != NULL) pCategory->GetElements(ar);
  FillFromArray(ar, TRUE, TRUE);
}

void CMFCRibbonCommandsListBox::FillFromIDs(const CList<UINT, UINT>& lstCommands, BOOL bDeep) {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  for (POSITION pos = lstCommands.GetHeadPosition(); pos != NULL;) {
    CMFCRibbonBaseElement* p = m_pRibbonBar->FindByID(lstCommands.GetNext(pos), FALSE, TRUE);
    if (p != NULL) ar.Add(p);
  }
  FillFromArray(ar, bDeep, TRUE);
}

void CMFCRibbonCommandsListBox::FillAll() {
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
  if (m_pRibbonBar->GetMainCategory() != NULL) m_pRibbonBar->GetMainCategory()->GetElements(ar);
  for (int i = 0; i < m_pRibbonBar->GetCategoryCount(); i++)
    if (m_pRibbonBar->GetCategory(i) != m_pRibbonBar->GetMainCategory()) m_pRibbonBar->GetCategory(i)->GetElements(ar);
  FillFromArray(ar, TRUE, TRUE);
  // In the order of their names.
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> arSorted;
  for (int i = 0; i < GetCount(); i++) arSorted.Add(GetCommand(i));
  for (int i = 1; i < arSorted.GetSize(); i++)
    for (int j = i; j > 0 && GetCommandText(arSorted[j]).CompareNoCase(GetCommandText(arSorted[j - 1])) < 0; j--) {
      CMFCRibbonBaseElement* p = arSorted[j];
      arSorted[j] = arSorted[j - 1];
      arSorted[j - 1] = p;
    }
  FillFromArray(arSorted, FALSE, TRUE);
}

void CMFCRibbonCommandsListBox::MeasureItem(LPMEASUREITEMSTRUCT lpMIS) { lpMIS->itemHeight = 20; }

void CMFCRibbonCommandsListBox::DrawItem(LPDRAWITEMSTRUCT lpDIS) {
  if (lpDIS->itemID == (UINT)-1) return;
  CDC* pDC = CDC::FromHandle(lpDIS->hDC);
  CRect rect = lpDIS->rcItem;
  BOOL bSelected = (lpDIS->itemState & ODS_SELECTED) != 0;
  pDC->FillSolidRect(rect, ::GetSysColor(bSelected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
  CMFCRibbonBaseElement* pElem = (CMFCRibbonBaseElement*)lpDIS->itemData;
  // The small picture at the left, then the name.
  CRect rectImage(rect.left + 2, rect.top + 2, rect.left + 18, rect.bottom - 2);
  CMFCRibbonButton* pButton = DYNAMIC_DOWNCAST(CMFCRibbonButton, pElem);
  BOOL bImage = pButton != NULL && pButton->DrawImage(pDC, CMFCRibbonButton::RibbonImageSmall, rectImage);
  if (!bImage && m_bDrawDefaultIcon) pDC->Draw3dRect(rectImage, ::GetSysColor(COLOR_3DSHADOW), ::GetSysColor(COLOR_3DSHADOW));
  CString strText;
  GetText((int)lpDIS->itemID, strText);
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(::GetSysColor(bSelected ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
  CRect rectText(rect.left + 22, rect.top, rect.right - 2, rect.bottom);
  pDC->DrawText(strText, rectText, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
  if (lpDIS->itemState & ODS_FOCUS) pDC->DrawFocusRect(rect);
}

// ---------------------------------------------------------------------
// CMFCRibbonCustomizePropertyPage

IMPLEMENT_DYNCREATE(CMFCRibbonCustomizePropertyPage, CMFCPropertyPage)

BEGIN_MESSAGE_MAP(CMFCRibbonCustomizePropertyPage, CMFCPropertyPage)
ON_CBN_SELENDOK(IDC_CATEGORIES, OnSelendokCategoryCombo)
ON_BN_CLICKED(IDC_ADD, OnAdd)
ON_BN_CLICKED(IDC_REMOVE, OnRemove)
ON_BN_CLICKED(IDC_UP, OnUp)
ON_BN_CLICKED(IDC_DOWN, OnDown)
ON_BN_CLICKED(IDC_RESET, OnToolbarReset)
ON_BN_CLICKED(IDC_KEYBOARD, OnKeyboard)
ON_LBN_SELCHANGE(IDC_COMMANDS, OnSelChange)
ON_LBN_SELCHANGE(IDC_QAT, OnSelChange)
ON_LBN_DBLCLK(IDC_COMMANDS, OnAdd)
ON_LBN_DBLCLK(IDC_QAT, OnRemove)
END_MESSAGE_MAP()

// The list box style of the commands lists.
static const DWORD kCommandsListStyle = LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT |
                                        WS_VSCROLL | WS_BORDER | WS_TABSTOP;

CMFCRibbonCustomizePropertyPage::CMFCRibbonCustomizePropertyPage(CMFCRibbonBar* pRibbonBar)
    : m_wndCommandsList(pRibbonBar), m_wndQATList(pRibbonBar), m_bQATonBottom(FALSE), m_pRibbonBar(pRibbonBar) {
  CAfxDlgTemplate dt(WS_CHILD | WS_DISABLED | WS_CAPTION, 320, 196, L"Customize");
  dt.AddItem(0x82, SS_LEFT, 7, 7, 120, 8, (WORD)-1, L"&Choose commands from:");
  dt.AddItem(0x85, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 7, 17, 125, 120, IDC_CATEGORIES, L"");
  dt.AddItem(0x83, kCommandsListStyle, 7, 35, 125, 118, IDC_COMMANDS, L"");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 137, 70, 46, 14, IDC_ADD, L"&Add >>");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 137, 90, 46, 14, IDC_REMOVE, L"<< &Remove");
  dt.AddItem(0x82, SS_LEFT, 188, 7, 125, 8, (WORD)-1, L"&Quick Access Toolbar:");
  dt.AddItem(0x83, kCommandsListStyle, 188, 17, 125, 118, IDC_QAT, L"");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 188, 139, 40, 14, IDC_UP, L"Move &Up");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 231, 139, 44, 14, IDC_DOWN, L"Move &Down");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 278, 139, 35, 14, IDC_RESET, L"Re&set");
  dt.AddItem(0x80, BS_AUTOCHECKBOX | WS_TABSTOP, 7, 160, 200, 10, IDC_QAT_BELOW,
             L"Show Quick Access Toolbar &below the Ribbon");
  dt.AddItem(0x82, SS_LEFT, 7, 178, 80, 8, (WORD)-1, L"Keyboard shortcuts:");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 88, 175, 50, 14, IDC_KEYBOARD, L"Cus&tomize...");
  m_template.SetSize(dt.GetSize());
  memcpy(m_template.GetData(), dt.GetTemplate(), (size_t)dt.GetSize());
  m_psp.dwFlags |= PSP_DLGINDIRECT;
  m_psp.pResource = (LPCDLGTEMPLATE)m_template.GetData();
}

CMFCRibbonCustomizePropertyPage::~CMFCRibbonCustomizePropertyPage() {
  for (INT_PTR i = 0; i < m_arCustomIDs.GetSize(); i++) delete m_arCustomIDs[i];
}

void CMFCRibbonCustomizePropertyPage::AddCustomCategory(LPCTSTR lpszName, const CList<UINT, UINT>& lstIDS) {
  CList<UINT, UINT>* pList = new CList<UINT, UINT>;
  pList->AddTail((CList<UINT, UINT>*)&lstIDS);
  m_arCustomNames.Add(lpszName);
  m_arCustomIDs.Add(pList);
}

BOOL CMFCRibbonCustomizePropertyPage::OnInitDialog() {
  CMFCPropertyPage::OnInitDialog();
  m_wndCategoryCombo.SubclassDlgItem(IDC_CATEGORIES, this);
  m_wndCommandsList.SubclassDlgItem(IDC_COMMANDS, this);
  m_wndQATList.SubclassDlgItem(IDC_QAT, this);
  if (m_pRibbonBar == NULL) return TRUE;
  _AfxFillRibbonCategories(m_wndCategoryCombo, m_pRibbonBar, &m_arCustomNames);
  OnSelendokCategoryCombo();
  CList<UINT, UINT> lstQAT;
  m_pRibbonBar->GetQuickAccessCommands(lstQAT);
  m_wndQATList.FillFromIDs(lstQAT, FALSE);
  if (m_wndQATList.GetCount() > 0) m_wndQATList.SetCurSel(0);
  m_bQATonBottom = !m_pRibbonBar->IsQuickAccessToolbarOnTop();
  CheckDlgButton(IDC_QAT_BELOW, m_bQATonBottom ? BST_CHECKED : BST_UNCHECKED);
  UpdateButtons();
  return TRUE;
}

void CMFCRibbonCustomizePropertyPage::OnSelendokCategoryCombo() {
  _AfxFillRibbonCommands(m_wndCategoryCombo, m_wndCommandsList, m_pRibbonBar, &m_arCustomIDs);
  UpdateButtons();
}

void CMFCRibbonCustomizePropertyPage::UpdateButtons() {
  CMFCRibbonBaseElement* pCmd = m_wndCommandsList.GetSelected();
  int nQAT = m_wndQATList.GetCurSel();
  GetDlgItem(IDC_ADD)->EnableWindow(pCmd != NULL && m_wndQATList.GetCommandIndex(pCmd->GetID()) < 0);
  GetDlgItem(IDC_REMOVE)->EnableWindow(nQAT >= 0);
  GetDlgItem(IDC_UP)->EnableWindow(nQAT > 0);
  GetDlgItem(IDC_DOWN)->EnableWindow(nQAT >= 0 && nQAT < m_wndQATList.GetCount() - 1);
}

void CMFCRibbonCustomizePropertyPage::OnSelChange() { UpdateButtons(); }

void CMFCRibbonCustomizePropertyPage::OnAdd() {
  CMFCRibbonBaseElement* pCmd = m_wndCommandsList.GetSelected();
  if (pCmd != NULL) m_wndQATList.AddCommand(pCmd, TRUE, FALSE);
  UpdateButtons();
}

void CMFCRibbonCustomizePropertyPage::OnRemove() {
  int nSel = m_wndQATList.GetCurSel();
  if (nSel < 0) return;
  m_wndQATList.DeleteString(nSel);
  if (m_wndQATList.GetCount() > 0) m_wndQATList.SetCurSel(min(nSel, m_wndQATList.GetCount() - 1));
  UpdateButtons();
}

void CMFCRibbonCustomizePropertyPage::MoveItem(int nStep) {
  int nSel = m_wndQATList.GetCurSel();
  int nNew = nSel + nStep;
  if (nSel < 0 || nNew < 0 || nNew >= m_wndQATList.GetCount()) return;
  CMFCRibbonBaseElement* pCmd = m_wndQATList.GetCommand(nSel);
  CString strText;
  m_wndQATList.GetText(nSel, strText);
  m_wndQATList.DeleteString(nSel);
  m_wndQATList.InsertString(nNew, strText);
  m_wndQATList.SetItemDataPtr(nNew, pCmd);
  m_wndQATList.SetCurSel(nNew);
  UpdateButtons();
}

void CMFCRibbonCustomizePropertyPage::OnUp() { MoveItem(-1); }

void CMFCRibbonCustomizePropertyPage::OnDown() { MoveItem(1); }

void CMFCRibbonCustomizePropertyPage::OnToolbarReset() {
  // The default commands that are checked in the default state.
  const CMFCRibbonQuickAccessToolBarDefaultState& state = m_pRibbonBar->_GetQATDefaultState();
  CList<UINT, UINT> lstIDs;
  for (int i = 0; i < state.m_arCommands.GetSize(); i++)
    if (state.m_arVisibleState[i]) lstIDs.AddTail(state.m_arCommands[i]);
  m_wndQATList.FillFromIDs(lstIDs, FALSE);
  if (m_wndQATList.GetCount() > 0) m_wndQATList.SetCurSel(0);
  UpdateButtons();
}

void CMFCRibbonCustomizePropertyPage::OnKeyboard() {
  CMFCRibbonKeyboardCustomizeDialog dlg(m_pRibbonBar, this);
  dlg.DoModal();
}

void CMFCRibbonCustomizePropertyPage::OnOK() {
  if (m_hWnd != NULL && m_pRibbonBar != NULL) {
    CList<UINT, UINT> lstQAT;
    for (int i = 0; i < m_wndQATList.GetCount(); i++) lstQAT.AddTail(m_wndQATList.GetCommand(i)->GetID());
    m_bQATonBottom = IsDlgButtonChecked(IDC_QAT_BELOW) == BST_CHECKED;
    m_pRibbonBar->SetQuickAccessCommands(lstQAT, FALSE);
    m_pRibbonBar->SetQuickAccessToolbarOnTop(!m_bQATonBottom);
    m_pRibbonBar->RecalcLayout();
    m_pRibbonBar->RedrawWindow();
  }
  CMFCPropertyPage::OnOK();
}

// ---------------------------------------------------------------------
// CMFCRibbonCustomizeDialog

IMPLEMENT_DYNAMIC(CMFCRibbonCustomizeDialog, CMFCPropertySheet)

CMFCRibbonCustomizeDialog::CMFCRibbonCustomizeDialog(CWnd* pWndParent, CMFCRibbonBar* pRibbon)
    : CMFCPropertySheet(_T("Options"), pWndParent) {
  m_pPage = new CMFCRibbonCustomizePropertyPage(pRibbon);
  AddPage(m_pPage);
  m_psh.dwFlags |= PSH_NOAPPLYNOW;
}

CMFCRibbonCustomizeDialog::~CMFCRibbonCustomizeDialog() { delete m_pPage; }

// ---------------------------------------------------------------------
// CMFCRibbonKeyboardCustomizeDialog

BEGIN_MESSAGE_MAP(CMFCRibbonKeyboardCustomizeDialog, CDialogEx)
ON_CBN_SELCHANGE(IDC_CATEGORIES, OnSelchangeCategory)
ON_LBN_SELCHANGE(IDC_COMMANDS, OnSelchangeCommandsList)
ON_LBN_SELCHANGE(IDC_CURRENT_KEYS, OnSelchangeCurrentKeysList)
ON_EN_CHANGE(IDC_NEW_KEY, OnUpdateNewShortcutKey)
ON_BN_CLICKED(IDC_ASSIGN, OnAssign)
ON_BN_CLICKED(IDC_REMOVE, OnRemove)
ON_BN_CLICKED(IDC_RESET_ALL, OnResetAll)
END_MESSAGE_MAP()

CMFCRibbonKeyboardCustomizeDialog::CMFCRibbonKeyboardCustomizeDialog(CMFCRibbonBar* pRibbonBar, CWnd* pParent)
    : m_wndCommandsList(pRibbonBar, FALSE, TRUE, TRUE), m_pRibbonBar(pRibbonBar), m_pParentFrame(NULL) {
  CAfxDlgTemplate dt(DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_CENTER, 300, 200,
                     L"Customize Keyboard");
  dt.AddItem(0x82, SS_LEFT, 7, 7, 140, 8, (WORD)-1, L"&Categories:");
  dt.AddItem(0x85, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 7, 17, 140, 120, IDC_CATEGORIES, L"");
  dt.AddItem(0x82, SS_LEFT, 7, 35, 140, 8, (WORD)-1, L"Co&mmands:");
  dt.AddItem(0x83, kCommandsListStyle, 7, 45, 140, 100, IDC_COMMANDS, L"");
  dt.AddItem(0x82, SS_LEFT, 155, 7, 138, 8, (WORD)-1, L"C&urrent keys:");
  dt.AddItem(0x83, LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP | LBS_NOINTEGRALHEIGHT, 155, 17, 138, 46,
             IDC_CURRENT_KEYS, L"");
  dt.AddItem(0x82, SS_LEFT, 155, 68, 138, 8, (WORD)-1, L"Press &new shortcut key:");
  dt.AddItem(0x82, SS_LEFT, 155, 96, 138, 8, IDC_ASSIGNED_TO, L"");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 155, 110, 44, 14, IDC_ASSIGN, L"&Assign");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 202, 110, 44, 14, IDC_REMOVE, L"&Remove");
  dt.AddItem(0x80, BS_PUSHBUTTON | WS_TABSTOP, 249, 110, 44, 14, IDC_RESET_ALL, L"Reset A&ll");
  dt.AddItem(0x82, SS_LEFT, 7, 150, 286, 8, (WORD)-1, L"Description:");
  dt.AddItem(0x82, SS_LEFT | WS_BORDER, 7, 160, 286, 16, IDC_DESCRIPTION, L"");
  dt.AddItem(0x80, BS_DEFPUSHBUTTON | WS_TABSTOP, 243, 181, 50, 14, IDCANCEL, L"Close");
  _AfxInitModalTemplate(this, dt, m_template, pParent);
}

CMFCRibbonKeyboardCustomizeDialog::~CMFCRibbonKeyboardCustomizeDialog() {}

void CMFCRibbonKeyboardCustomizeDialog::LoadAccelTable() {
  m_arAccel.RemoveAll();
  HACCEL hAccel = m_pParentFrame != NULL ? m_pParentFrame->m_hAccelTable : NULL;
  int nSize = hAccel != NULL ? ::CopyAcceleratorTable(hAccel, NULL, 0) : 0;
  if (nSize <= 0) return;
  m_arAccel.SetSize(nSize);
  ::CopyAcceleratorTable(hAccel, m_arAccel.GetData(), nSize);
}

void CMFCRibbonKeyboardCustomizeDialog::ApplyAccelTable() {
  if (m_pParentFrame == NULL) return;
  if (m_arAccel.GetSize() == 0) {
    // No keys: the frame gets no table.
    if (m_pParentFrame->m_hAccelTable != NULL) ::DestroyAcceleratorTable(m_pParentFrame->m_hAccelTable);
    m_pParentFrame->m_hAccelTable = NULL;
    return;
  }
  CKeyboardManager manager;
  manager.UpdateAccelTable(NULL, m_arAccel.GetData(), (int)m_arAccel.GetSize(), m_pParentFrame);
}

BOOL CMFCRibbonKeyboardCustomizeDialog::OnInitDialog() {
  CDialogEx::OnInitDialog();
  m_pParentFrame = m_pRibbonBar != NULL ? m_pRibbonBar->_GetFrame() : NULL;
  if (m_pParentFrame == NULL) m_pParentFrame = DYNAMIC_DOWNCAST(CFrameWnd, AfxGetMainWnd());
  m_wndCategoryList.SubclassDlgItem(IDC_CATEGORIES, this);
  m_wndCommandsList.SubclassDlgItem(IDC_COMMANDS, this);
  m_wndCurrentKeysList.SubclassDlgItem(IDC_CURRENT_KEYS, this);
  m_wndAssignedTo.SubclassDlgItem(IDC_ASSIGNED_TO, this);
  m_wndCommandDescription.SubclassDlgItem(IDC_DESCRIPTION, this);
  // The key box, under its label.
  CRect rectKey(155, 78, 293, 92);
  MapDialogRect(rectKey);
  m_wndNewKey.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, rectKey, this, IDC_NEW_KEY);
  m_wndNewKey.SetFont(GetFont());
  m_wndNewKey.SetWindowPos(GetDlgItem(IDC_CURRENT_KEYS), 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  LoadAccelTable();
  if (m_pRibbonBar != NULL) {
    _AfxFillRibbonCategories(m_wndCategoryList, m_pRibbonBar, NULL);
    // All the commands first: a key is for a command, wherever it is.
    for (int i = 0; i < m_wndCategoryList.GetCount(); i++)
      if (m_wndCategoryList.GetItemData(i) == kAllCommands) m_wndCategoryList.SetCurSel(i);
  }
  OnSelchangeCategory();
  return TRUE;
}

void CMFCRibbonKeyboardCustomizeDialog::OnSelchangeCategory() {
  if (m_pRibbonBar != NULL) _AfxFillRibbonCommands(m_wndCategoryList, m_wndCommandsList, m_pRibbonBar, NULL);
  OnSelchangeCommandsList();
}

void CMFCRibbonKeyboardCustomizeDialog::FillKeysList() {
  m_wndCurrentKeysList.ResetContent();
  CMFCRibbonBaseElement* pCmd = m_wndCommandsList.GetSelected();
  if (pCmd == NULL) return;
  for (int i = 0; i < m_arAccel.GetSize(); i++) {
    if (m_arAccel[i].cmd != pCmd->GetID()) continue;
    int nItem = m_wndCurrentKeysList.AddString(CKeyboardManager::GetKeyName(m_arAccel[i]));
    m_wndCurrentKeysList.SetItemData(nItem, (DWORD_PTR)i);
  }
}

void CMFCRibbonKeyboardCustomizeDialog::OnSelchangeCommandsList() {
  FillKeysList();
  CMFCRibbonBaseElement* pCmd = m_wndCommandsList.GetSelected();
  CString strDescr;
  if (pCmd != NULL) {
    strDescr = pCmd->GetDescription();
    if (strDescr.IsEmpty()) {
      CString strPrompt, strTip;
      _AfxCommandStrings(pCmd->GetID(), strPrompt, strTip);
      strDescr = strPrompt;
    }
  }
  m_wndCommandDescription.SetWindowText(strDescr);
  OnSelchangeCurrentKeysList();
  OnUpdateNewShortcutKey();
}

void CMFCRibbonKeyboardCustomizeDialog::OnSelchangeCurrentKeysList() {
  GetDlgItem(IDC_REMOVE)->EnableWindow(m_wndCurrentKeysList.GetCurSel() >= 0);
}

BOOL CMFCRibbonKeyboardCustomizeDialog::GetNewKey(ACCEL& accel, UINT uiCmd) const {
  WORD wVk = 0, wMods = 0;
  m_wndNewKey.GetHotKey(wVk, wMods);
  if (wVk == 0) return FALSE;
  accel.fVirt = FVIRTKEY | ((wMods & HOTKEYF_SHIFT) ? FSHIFT : 0) | ((wMods & HOTKEYF_CONTROL) ? FCONTROL : 0) |
                ((wMods & HOTKEYF_ALT) ? FALT : 0);
  accel.key = wVk;
  accel.cmd = (WORD)uiCmd;
  return TRUE;
}

// The index of the entry with the same key, or -1.
static int _AfxFindAccel(const CArray<ACCEL, ACCEL&>& arAccel, const ACCEL& accel) {
  BYTE fMask = FVIRTKEY | FSHIFT | FCONTROL | FALT;
  for (int i = 0; i < arAccel.GetSize(); i++)
    if (arAccel[i].key == accel.key && (arAccel[i].fVirt & fMask) == (accel.fVirt & fMask)) return i;
  return -1;
}

void CMFCRibbonKeyboardCustomizeDialog::OnUpdateNewShortcutKey() {
  CMFCRibbonBaseElement* pCmd = m_wndCommandsList.GetSelected();
  ACCEL accel;
  BOOL bKey = pCmd != NULL && GetNewKey(accel, pCmd->GetID());
  CString strAssigned;
  if (bKey) {
    // The command that has the key now, if any.
    int i = _AfxFindAccel(m_arAccel, accel);
    if (i >= 0) {
      CMFCRibbonBaseElement* pOld = m_pRibbonBar->FindByID(m_arAccel[i].cmd, FALSE, TRUE);
      strAssigned = _T("Assigned to: ");
      strAssigned += pOld != NULL ? CMFCRibbonCommandsListBox::GetCommandText(pOld) : CString(_T("another command"));
    }
  }
  m_wndAssignedTo.SetWindowText(strAssigned);
  GetDlgItem(IDC_ASSIGN)->EnableWindow(bKey);
}

void CMFCRibbonKeyboardCustomizeDialog::OnAssign() {
  CMFCRibbonBaseElement* pCmd = m_wndCommandsList.GetSelected();
  ACCEL accel;
  if (pCmd == NULL || !GetNewKey(accel, pCmd->GetID())) return;
  // The key leaves the command that had it.
  int i = _AfxFindAccel(m_arAccel, accel);
  if (i >= 0)
    m_arAccel[i] = accel;
  else
    m_arAccel.Add(accel);
  ApplyAccelTable();
  m_wndNewKey.SetHotKey(0, 0);
  FillKeysList();
  OnUpdateNewShortcutKey();
}

void CMFCRibbonKeyboardCustomizeDialog::OnRemove() {
  int nSel = m_wndCurrentKeysList.GetCurSel();
  if (nSel < 0) return;
  m_arAccel.RemoveAt((INT_PTR)m_wndCurrentKeysList.GetItemData(nSel));
  ApplyAccelTable();
  FillKeysList();
  OnSelchangeCurrentKeysList();
}

void CMFCRibbonKeyboardCustomizeDialog::OnResetAll() {
  if (AfxMessageBox(_T("Reset all the shortcut keys to their first state?"), MB_YESNO | MB_ICONQUESTION) != IDYES)
    return;
  if (m_pParentFrame != NULL && m_pParentFrame->m_nIDHelp != 0) {
    LPCTSTR lpszName = MAKEINTRESOURCE(m_pParentFrame->m_nIDHelp);
    HACCEL hAccel = ::LoadAccelerators(AfxFindResourceHandle(lpszName, RT_ACCELERATOR), lpszName);
    if (hAccel != NULL) {
      if (m_pParentFrame->m_hAccelTable != NULL) ::DestroyAcceleratorTable(m_pParentFrame->m_hAccelTable);
      m_pParentFrame->m_hAccelTable = hAccel;
    }
  }
  LoadAccelTable();
  FillKeysList();
  OnSelchangeCurrentKeysList();
}
