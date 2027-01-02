// fpcustpages.cpp - the Keyboard, Menu, Mouse and Options pages of
// CMFCToolBarsCustomizeDialog, and the controls of each page.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxwinappex.h>
#include <afxmenubar.h>
#include <afxpopupmenu.h>
#include <afxdockingmanager.h>
#include <afxtoolbarscustomizedialog.h>
#include "afxcustomizeimpl.h"

// The controls of each page, in the order of the page enum.
static const UINT _afxCommandsPageIDs[] = {kCategoriesLabelID, kCategoriesID, kCommandsLabelID, kCommandsID,
                                           kCommandsHintID};
static const UINT _afxToolbarsPageIDs[] = {kToolbarsLabelID, kListID,  kNewID,   kRenameID,
                                           kDeleteID,        kResetID, kLabelsID};
static const UINT _afxToolsPageIDs[] = {kToolsLabelID,         kToolsListID,     kToolCommandLabelID, kToolCommandID,
                                        kToolArgumentsLabelID, kToolArgumentsID, kToolDirLabelID,     kToolDirID};
static const UINT _afxKeyboardPageIDs[] = {kKeyCategoryLabelID, kKeyCategoryID, kKeyCommandsLabelID, kKeyCommandsID,
                                           kKeyCurrentLabelID,  kKeyCurrentID,  kKeyNewLabelID,      kKeyNewID,
                                           kKeyAssignID,        kKeyRemoveID,   kKeyResetAllID};
static const UINT _afxMenuPageIDs[] = {kMenuFrameLabelID,   kMenuFrameResetID, kMenuContextLabelID, kMenuContextID,
                                       kMenuContextResetID, kMenuAnimLabelID,  kMenuAnimID,         kMenuShadowsID};
static const UINT _afxMousePageIDs[] = {kMouseViewsLabelID, kMouseViewsID, kMouseCommandLabelID, kMouseCommandID};
static const UINT _afxOptionsPageIDs[] = {kOptMenusLabelID, kOptFullMenusID, kOptResetUsageID, kOptOtherLabelID,
                                          kOptLargeIconsID, kOptTipsID,      kOptTipKeysID};

#define AFX_PAGE_IDS(a) {a, (int)(sizeof(a) / sizeof(a[0]))}

int AFXAPI CMFCToolBarsCustomizeDialog::_PageControls(int iPage, const UINT** ppIDs) {
  static const struct {
    const UINT* pIDs;
    int nIDs;
  } pages[kPageCount] = {
      AFX_PAGE_IDS(_afxCommandsPageIDs), AFX_PAGE_IDS(_afxToolbarsPageIDs), AFX_PAGE_IDS(_afxToolsPageIDs),
      AFX_PAGE_IDS(_afxKeyboardPageIDs), AFX_PAGE_IDS(_afxMenuPageIDs),     AFX_PAGE_IDS(_afxMousePageIDs),
      AFX_PAGE_IDS(_afxOptionsPageIDs),
  };
  if (iPage < 0 || iPage >= kPageCount) {
    *ppIDs = NULL;
    return 0;
  }
  *ppIDs = pages[iPage].pIDs;
  return pages[iPage].nIDs;
}

// The menu animations, in the order of the Menu page's list.
static const LPCTSTR _afxAnimationNames[] = {_T("(None)"), _T("Unfold"), _T("Slide"), _T("Fade"),
                                             _T("(System default)")};

void AFXAPI CMFCToolBarsCustomizeDialog::_AddMorePages(CAfxDlgTemplate& dt) {
  const DWORD dwList = LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP | LBS_NOINTEGRALHEIGHT;
  const DWORD dwCombo = CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP;
  const DWORD dwPush = BS_PUSHBUTTON | WS_TABSTOP;
  const DWORD dwCheck = BS_AUTOCHECKBOX | WS_TABSTOP;

  // Keyboard. The new key's hotkey control is made in _InitMorePages.
  dt.AddItem(0x82, SS_LEFT, 12, 24, 100, 8, kKeyCategoryLabelID, L"Cate&gory:");
  dt.AddItem(0x85, dwCombo, 12, 34, 100, 100, kKeyCategoryID, L"");
  dt.AddItem(0x82, SS_LEFT, 12, 52, 100, 8, kKeyCommandsLabelID, L"Co&mmands:");
  dt.AddItem(0x83, dwList, 12, 62, 100, 80, kKeyCommandsID, L"");
  dt.AddItem(0x82, SS_LEFT, 120, 24, 114, 8, kKeyCurrentLabelID, L"Current &keys:");
  dt.AddItem(0x83, dwList, 120, 34, 114, 40, kKeyCurrentID, L"");
  dt.AddItem(0x82, SS_LEFT, 120, 78, 114, 8, kKeyNewLabelID, L"Press &new shortcut key:");
  dt.AddItem(0x80, dwPush, 120, 106, 36, 14, kKeyAssignID, L"&Assign");
  dt.AddItem(0x80, dwPush, 159, 106, 36, 14, kKeyRemoveID, L"&Remove");
  dt.AddItem(0x80, dwPush, 198, 106, 36, 14, kKeyResetAllID, L"Reset A&ll");

  // Menu.
  dt.AddItem(0x82, SS_LEFT, 12, 26, 150, 8, kMenuFrameLabelID, L"Application frame menus:");
  dt.AddItem(0x80, dwPush, 170, 24, 65, 14, kMenuFrameResetID, L"&Reset");
  dt.AddItem(0x82, SS_LEFT, 12, 48, 150, 8, kMenuContextLabelID, L"&Context menus:");
  dt.AddItem(0x85, dwCombo, 12, 58, 150, 100, kMenuContextID, L"");
  dt.AddItem(0x80, dwPush, 170, 57, 65, 14, kMenuContextResetID, L"R&eset");
  dt.AddItem(0x82, SS_LEFT, 12, 82, 150, 8, kMenuAnimLabelID, L"Menu &animations:");
  dt.AddItem(0x85, dwCombo, 12, 92, 150, 100, kMenuAnimID, L"");
  dt.AddItem(0x80, dwCheck, 12, 112, 150, 10, kMenuShadowsID, L"Menu &shadows");

  // Mouse.
  dt.AddItem(0x82, SS_LEFT, 12, 24, 100, 8, kMouseViewsLabelID, L"&Views:");
  dt.AddItem(0x83, dwList, 12, 34, 100, 108, kMouseViewsID, L"");
  dt.AddItem(0x82, SS_LEFT, 120, 24, 114, 8, kMouseCommandLabelID, L"&Double-click runs:");
  dt.AddItem(0x83, dwList, 120, 34, 114, 108, kMouseCommandID, L"");

  // Options.
  dt.AddItem(0x82, SS_LEFT, 12, 24, 222, 8, kOptMenusLabelID, L"Personalized menus and toolbars");
  dt.AddItem(0x80, dwCheck, 20, 36, 200, 10, kOptFullMenusID, L"Always show &full menus");
  dt.AddItem(0x80, dwPush, 20, 50, 130, 14, kOptResetUsageID, L"&Reset menu and toolbar usage data");
  dt.AddItem(0x82, SS_LEFT, 12, 74, 222, 8, kOptOtherLabelID, L"Other");
  dt.AddItem(0x80, dwCheck, 20, 86, 200, 10, kOptLargeIconsID, L"&Large icons");
  dt.AddItem(0x80, dwCheck, 20, 100, 200, 10, kOptTipsID, L"Show Screen&Tips on toolbars");
  dt.AddItem(0x80, dwCheck, 30, 114, 190, 10, kOptTipKeysID, L"Show shortcut &keys in ScreenTips");
}

void CMFCToolBarsCustomizeDialog::_InitMorePages() {
  if (afxKeyboardManager != NULL) {
    m_pTabs->InsertItem((int)m_arTabPages.GetSize(), _T("Keyboard"));
    m_arTabPages.Add(kPageKeyboard);
    CRect rect(120, 88, 234, 100);
    MapDialogRect(rect);
    m_pHotKey = new CWnd;
    m_pHotKey->CreateEx(WS_EX_CLIENTEDGE, HOTKEY_CLASS, NULL, WS_CHILD | WS_TABSTOP, rect, this, kKeyNewID);
    m_pHotKey->SetFont(GetFont());
    CComboBox* pCategory = (CComboBox*)GetDlgItem(kKeyCategoryID);
    FillCategoriesComboBox(*pCategory, FALSE);
    pCategory->SetCurSel(0);
    _FillKeyCommands();
  }

  m_pTabs->InsertItem((int)m_arTabPages.GetSize(), _T("Menu"));
  m_arTabPages.Add(kPageMenu);
  CComboBox* pContext = (CComboBox*)GetDlgItem(kMenuContextID);
  if (afxContextMenuManager != NULL) {
    CStringList lstNames;
    afxContextMenuManager->GetMenuNames(lstNames);
    for (POSITION pos = lstNames.GetHeadPosition(); pos != NULL;) pContext->AddString(lstNames.GetNext(pos));
    pContext->SetCurSel(0);
  }
  pContext->EnableWindow(pContext->GetCount() > 0);
  GetDlgItem(kMenuContextResetID)->EnableWindow(pContext->GetCount() > 0);
  CDockingManager* pManager = m_pParentFrame != NULL ? CBasePane::GetDockingManagerOf(m_pParentFrame) : NULL;
  GetDlgItem(kMenuFrameResetID)->EnableWindow(pManager != NULL && pManager->GetMenuBar() != NULL);
  CComboBox* pAnim = (CComboBox*)GetDlgItem(kMenuAnimID);
  for (int i = 0; i < (int)(sizeof(_afxAnimationNames) / sizeof(_afxAnimationNames[0])); i++)
    pAnim->AddString(_afxAnimationNames[i]);
  pAnim->SetCurSel((int)CMFCPopupMenu::GetAnimationType());
  pAnim->EnableWindow((m_uiFlags & AFX_CUSTOMIZE_MENU_ANIMATIONS) != 0);
  GetDlgItem(kMenuAnimLabelID)->EnableWindow((m_uiFlags & AFX_CUSTOMIZE_MENU_ANIMATIONS) != 0);
  CheckDlgButton(kMenuShadowsID, CMFCMenuBar::IsMenuShadows());
  GetDlgItem(kMenuShadowsID)->EnableWindow((m_uiFlags & AFX_CUSTOMIZE_MENU_SHADOWS) != 0);

  if (afxMouseManager != NULL) {
    m_pTabs->InsertItem((int)m_arTabPages.GetSize(), _T("Mouse"));
    m_arTabPages.Add(kPageMouse);
    CListBox* pViews = (CListBox*)GetDlgItem(kMouseViewsID);
    CStringList lstNames;
    afxMouseManager->GetViewNames(lstNames);
    for (POSITION pos = lstNames.GetHeadPosition(); pos != NULL;) pViews->AddString(lstNames.GetNext(pos));
    pViews->SetCurSel(0);
    CListBox* pCommands = (CListBox*)GetDlgItem(kMouseCommandID);
    FillAllCommandsList(*pCommands);
    pCommands->SetItemData(pCommands->InsertString(0, _T("(None)")), 0);
    _ShowMouseCommand();
  }

  m_pTabs->InsertItem((int)m_arTabPages.GetSize(), _T("Options"));
  m_arTabPages.Add(kPageOptions);
  CheckDlgButton(kOptFullMenusID, !CMFCMenuBar::IsRecentlyUsedMenus());
  CheckDlgButton(kOptLargeIconsID, CMFCToolBar::IsLargeIcons());
  GetDlgItem(kOptLargeIconsID)->EnableWindow(!(m_uiFlags & AFX_CUSTOMIZE_NO_LARGE_ICONS));
  CheckDlgButton(kOptTipsID, CMFCToolBar::GetShowTooltips());
  CheckDlgButton(kOptTipKeysID, CMFCToolBar::m_bShowShortcutKeys);
  GetDlgItem(kOptTipKeysID)->EnableWindow(CMFCToolBar::GetShowTooltips());
}

// The keys of the frame's accelerator table.
static void _AfxFrameAccels(CFrameWnd* pFrame, CArray<ACCEL, ACCEL&>& arAccels) {
  arAccels.RemoveAll();
  HACCEL hAccel = pFrame != NULL ? pFrame->m_hAccelTable : NULL;
  int nCount = hAccel != NULL ? ::CopyAcceleratorTable(hAccel, NULL, 0) : 0;
  if (nCount <= 0) return;
  arAccels.SetSize(nCount);
  ::CopyAcceleratorTable(hAccel, arAccels.GetData(), nCount);
}

// The command selected in a list whose item data are command IDs; 0 for none.
static UINT _AfxSelectedCommand(CListBox* pList) {
  int i = pList != NULL ? pList->GetCurSel() : LB_ERR;
  return i >= 0 ? (UINT)pList->GetItemData(i) : 0;
}

void CMFCToolBarsCustomizeDialog::_FillKeyCommands() {
  CComboBox* pCategory = (CComboBox*)GetDlgItem(kKeyCategoryID);
  CListBox* pCommands = (CListBox*)GetDlgItem(kKeyCommandsID);
  pCommands->ResetContent();
  int iCategory = pCategory->GetCurSel();
  CObList* pList = iCategory >= 0 ? (CObList*)pCategory->GetItemDataPtr(iCategory) : NULL;
  for (POSITION pos = pList != NULL ? pList->GetHeadPosition() : NULL; pos != NULL;) {
    CMFCToolBarButton* p = (CMFCToolBarButton*)pList->GetNext(pos);
    if (p->m_nID == 0 || p->m_nID == (UINT)-1) continue;
    CString strText = p->m_strText;
    if (strText.IsEmpty()) GetCommandName(p->m_nID, strText);
    if (strText.IsEmpty()) strText.Format(_T("Command %u"), p->m_nID);
    strText.Remove(_T('&'));
    pCommands->SetItemData(pCommands->AddString(strText), p->m_nID);
  }
  pCommands->SetCurSel(0);
  _FillKeys();
}

void CMFCToolBarsCustomizeDialog::_FillKeys() {
  CListBox* pCurrent = (CListBox*)GetDlgItem(kKeyCurrentID);
  pCurrent->ResetContent();
  UINT uiCmd = _AfxSelectedCommand((CListBox*)GetDlgItem(kKeyCommandsID));
  CArray<ACCEL, ACCEL&> arAccels;
  _AfxFrameAccels(m_pParentFrame, arAccels);
  for (int i = 0; uiCmd != 0 && i < arAccels.GetSize(); i++) {
    if (arAccels[i].cmd != uiCmd) continue;
    // The item data keeps the key: its flags and its code.
    DWORD dwKey = MAKELONG(arAccels[i].key, arAccels[i].fVirt);
    pCurrent->SetItemData(pCurrent->AddString(CKeyboardManager::GetKeyName(arAccels[i])), dwKey);
  }
  pCurrent->SetCurSel(0);
  GetDlgItem(kKeyAssignID)->EnableWindow(uiCmd != 0);
  GetDlgItem(kKeyRemoveID)->EnableWindow(pCurrent->GetCount() > 0);
}

void CMFCToolBarsCustomizeDialog::_AssignKey() {
  UINT uiCmd = _AfxSelectedCommand((CListBox*)GetDlgItem(kKeyCommandsID));
  WORD wHotKey = m_pHotKey != NULL ? (WORD)m_pHotKey->SendMessage(HKM_GETHOTKEY) : 0;
  if (uiCmd == 0 || LOBYTE(wHotKey) == 0) return;
  BYTE bMods = HIBYTE(wHotKey);
  ACCEL accel;
  accel.fVirt = (BYTE)(FVIRTKEY | ((bMods & HOTKEYF_SHIFT) ? FSHIFT : 0) | ((bMods & HOTKEYF_CONTROL) ? FCONTROL : 0) |
                       ((bMods & HOTKEYF_ALT) ? FALT : 0));
  accel.key = LOBYTE(wHotKey);
  accel.cmd = (WORD)uiCmd;
  if (!OnAssignKey(&accel)) return;
  // A key sends one command: the new one takes it from any other.
  CArray<ACCEL, ACCEL&> arAccels;
  _AfxFrameAccels(m_pParentFrame, arAccels);
  for (int i = (int)arAccels.GetSize() - 1; i >= 0; i--)
    if (arAccels[i].key == accel.key && (arAccels[i].fVirt & ~FNOINVERT) == (accel.fVirt & ~FNOINVERT))
      arAccels.RemoveAt(i);
  arAccels.Add(accel);
  afxKeyboardManager->UpdateAccelTable(NULL, arAccels.GetData(), (int)arAccels.GetSize(), m_pParentFrame);
  m_pHotKey->SendMessage(HKM_SETHOTKEY, 0);
  _FillKeys();
}

void CMFCToolBarsCustomizeDialog::_RemoveKey() {
  CListBox* pCurrent = (CListBox*)GetDlgItem(kKeyCurrentID);
  int iKey = pCurrent->GetCurSel();
  UINT uiCmd = _AfxSelectedCommand((CListBox*)GetDlgItem(kKeyCommandsID));
  if (iKey < 0 || uiCmd == 0) return;
  DWORD dwKey = (DWORD)pCurrent->GetItemData(iKey);
  ACCEL accel;
  accel.key = LOWORD(dwKey);
  accel.fVirt = (BYTE)HIWORD(dwKey);
  accel.cmd = (WORD)uiCmd;
  if (!OnRemoveKey(&accel)) return;
  CArray<ACCEL, ACCEL&> arAccels;
  _AfxFrameAccels(m_pParentFrame, arAccels);
  for (int i = (int)arAccels.GetSize() - 1; i >= 0; i--)
    if (arAccels[i].key == accel.key && arAccels[i].fVirt == accel.fVirt && arAccels[i].cmd == accel.cmd)
      arAccels.RemoveAt(i);
  if (arAccels.GetSize() > 0) {
    afxKeyboardManager->UpdateAccelTable(NULL, arAccels.GetData(), (int)arAccels.GetSize(), m_pParentFrame);
  } else if (m_pParentFrame != NULL && m_pParentFrame->m_hAccelTable != NULL) {
    // No key is left: the frame has no table.
    ::DestroyAcceleratorTable(m_pParentFrame->m_hAccelTable);
    m_pParentFrame->m_hAccelTable = NULL;
  }
  _FillKeys();
}

void CMFCToolBarsCustomizeDialog::_ShowMouseCommand() {
  CListBox* pViews = (CListBox*)GetDlgItem(kMouseViewsID);
  CListBox* pCommands = (CListBox*)GetDlgItem(kMouseCommandID);
  int iView = pViews->GetCurSel();
  CString strView;
  if (iView >= 0) pViews->GetText(iView, strView);
  int iViewId = iView >= 0 ? afxMouseManager->GetViewIdByName(strView) : -1;
  UINT uiCmd = iViewId >= 0 ? afxMouseManager->GetViewDblClickCommand(iViewId) : 0;
  int iSel = 0;
  for (int i = 0; i < pCommands->GetCount(); i++)
    if ((UINT)pCommands->GetItemData(i) == uiCmd) iSel = i;
  pCommands->SetCurSel(iSel);
  pCommands->EnableWindow(iViewId >= 0);
}

BOOL CMFCToolBarsCustomizeDialog::_OnMorePagesCommand(UINT nID, UINT nCode) {
  switch (nID) {
    case kKeyCategoryID:
      if (nCode == CBN_SELCHANGE) _FillKeyCommands();
      return TRUE;
    case kKeyCommandsID:
      if (nCode == LBN_SELCHANGE) _FillKeys();
      return TRUE;
    case kKeyCurrentID:
      return TRUE;
    case kKeyAssignID:
      _AssignKey();
      return TRUE;
    case kKeyRemoveID:
      _RemoveKey();
      return TRUE;
    case kKeyResetAllID:
      if (afxKeyboardManager != NULL) afxKeyboardManager->ResetAll();
      _FillKeys();
      return TRUE;
    case kMenuFrameResetID: {
      CDockingManager* pManager = m_pParentFrame != NULL ? CBasePane::GetDockingManagerOf(m_pParentFrame) : NULL;
      CMFCMenuBar* pMenuBar = pManager != NULL ? pManager->GetMenuBar() : NULL;
      if (pMenuBar != NULL) pMenuBar->CreateFromMenu(pMenuBar->GetDefaultMenu(), TRUE, TRUE);
      return TRUE;
    }
    case kMenuContextResetID:
      if (afxContextMenuManager != NULL) afxContextMenuManager->ResetState();
      return TRUE;
    case kMenuAnimID:
      if (nCode == CBN_SELCHANGE) {
        int i = ((CComboBox*)GetDlgItem(kMenuAnimID))->GetCurSel();
        if (i >= 0) CMFCPopupMenu::SetAnimationType((CMFCPopupMenu::ANIMATION_TYPE)i);
      }
      return TRUE;
    case kMenuShadowsID:
      CMFCMenuBar::EnableMenuShadows(IsDlgButtonChecked(kMenuShadowsID));
      return TRUE;
    case kMouseViewsID:
      if (nCode == LBN_SELCHANGE) _ShowMouseCommand();
      return TRUE;
    case kMouseCommandID:
      if (nCode == LBN_SELCHANGE && afxMouseManager != NULL) {
        CListBox* pViews = (CListBox*)GetDlgItem(kMouseViewsID);
        CString strView;
        if (pViews->GetCurSel() >= 0) pViews->GetText(pViews->GetCurSel(), strView);
        int iViewId = afxMouseManager->GetViewIdByName(strView);
        if (iViewId >= 0)
          afxMouseManager->SetCommandForDblClk(iViewId, _AfxSelectedCommand((CListBox*)GetDlgItem(kMouseCommandID)));
      }
      return TRUE;
    case kOptFullMenusID:
      CMFCMenuBar::SetRecentlyUsedMenus(!IsDlgButtonChecked(kOptFullMenusID));
      return TRUE;
    case kOptResetUsageID:
      CMFCToolBar::ResetAllUsageCounts();
      return TRUE;
    case kOptLargeIconsID:
      CMFCToolBar::SetLargeIcons(IsDlgButtonChecked(kOptLargeIconsID));
      if (m_pParentFrame != NULL) {
        m_pParentFrame->RecalcLayout();
        m_pParentFrame->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_FRAME);
      }
      return TRUE;
    case kOptTipsID:
      CMFCToolBar::SetShowTooltips(IsDlgButtonChecked(kOptTipsID));
      GetDlgItem(kOptTipKeysID)->EnableWindow(CMFCToolBar::GetShowTooltips());
      return TRUE;
    case kOptTipKeysID:
      CMFCToolBar::m_bShowShortcutKeys = IsDlgButtonChecked(kOptTipKeysID);
      return TRUE;
  }
  return FALSE;
}
