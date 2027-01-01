// fptbctrls.cpp - the controls of toolbar buttons: CMFCToolBarEditBoxButton,
// CMFCToolBarSpinEditBoxButton, CMFCToolBarFontComboBox,
// CMFCToolBarFontSizeComboBox and CMFCToolBarDateTimeCtrl.
//
// Each button owns a child window of the toolbar that sits in the button's
// place (_AfxPlaceToolBarCtrl). The toolbar passes the window's
// notifications to the button's NotifyCommand, and sends the command when
// it returns TRUE. Buttons of the same command on other toolbars follow.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxtoolbar.h>
#include <afxtoolbareditboxbutton.h>
#include <afxtoolbarspineditboxbutton.h>
#include <afxtoolbarfontcombobox.h>
#include <afxtoolbardatetimectrl.h>
#include <afxvisualmanager.h>

/// Calls fn for each button of a command, on all toolbars, that is a T.
/// uiCmd: the command. fn: called with each button; it returns FALSE to stop.
template <class T, class F>
static void _AfxForEachCmdButton(UINT uiCmd, F fn) {
  CObList lst;
  CMFCToolBar::GetCommandButtons(uiCmd, lst);
  for (POSITION pos = lst.GetHeadPosition(); pos != NULL;) {
    CObject* p = lst.GetNext(pos);
    if (p->IsKindOf(T::GetThisClass()) && !fn((T*)p)) return;
  }
}

/// Gives the focus back to the view of the toolbar's frame (after Esc).
static void _AfxFocusToView(CWnd* pBar) {
  CFrameWnd* pFrame = DYNAMIC_DOWNCAST(CFrameWnd, _AfxBarCommandWnd(pBar));
  if (pFrame == NULL) return;
  CFrameWnd* pActive = pFrame->GetActiveFrame();
  CView* pView = pActive != NULL ? pActive->GetActiveView() : NULL;
  if (pView != NULL)
    pView->SetFocus();
  else
    pFrame->SetFocus();
}

// ---------------------------------------------------------------------
// CMFCToolBarEditCtrl

IMPLEMENT_DYNAMIC(CMFCToolBarEditCtrl, CEdit)

BEGIN_MESSAGE_MAP(CMFCToolBarEditCtrl, CEdit)
  ON_WM_SETFOCUS()
  ON_WM_KILLFOCUS()
END_MESSAGE_MAP()

CMFCToolBarEditCtrl::CMFCToolBarEditCtrl(CMFCToolBarEditBoxButton& edit) : m_buttonEdit(edit) {}

BOOL CMFCToolBarEditCtrl::PreTranslateMessage(MSG* pMsg) {
  if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE) {
    _AfxFocusToView(GetParent());
    return TRUE;
  }
  // The edit keys stay here, not in the frame's accelerators.
  if (pMsg->message == WM_KEYDOWN && (::GetKeyState(VK_CONTROL) & 0x8000)) {
    switch (pMsg->wParam) {
      case 'C': Copy(); return TRUE;
      case 'V': Paste(); return TRUE;
      case 'X': Cut(); return TRUE;
      case 'Z': Undo(); return TRUE;
      case 'A': SetSel(0, -1); return TRUE;
    }
  }
  if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_DELETE) {
    ::TranslateMessage(pMsg);
    ::DispatchMessage(pMsg);
    return TRUE;
  }
  return CEdit::PreTranslateMessage(pMsg);
}

void CMFCToolBarEditCtrl::OnSetFocus(CWnd* pOldWnd) {
  CEdit::OnSetFocus(pOldWnd);
  m_buttonEdit.OnSetFocus();
}

void CMFCToolBarEditCtrl::OnKillFocus(CWnd* pNewWnd) {
  CEdit::OnKillFocus(pNewWnd);
  m_buttonEdit.OnKillFocus();
}

// ---------------------------------------------------------------------
// CMFCToolBarEditBoxButton

IMPLEMENT_SERIAL(CMFCToolBarEditBoxButton, CMFCToolBarButton, VERSIONABLE_SCHEMA | 1)

BOOL CMFCToolBarEditBoxButton::m_bFlat = TRUE;

CMFCToolBarEditBoxButton::CMFCToolBarEditBoxButton()
    : m_dwStyle(ES_AUTOHSCROLL), m_iWidth(150), m_uiMenuResID(0), m_pWndEdit(NULL), m_bChangingText(FALSE) {}

CMFCToolBarEditBoxButton::CMFCToolBarEditBoxButton(UINT uiID, int iImage, DWORD dwStyle, int iWidth)
    : CMFCToolBarEditBoxButton() {
  m_nID = uiID;
  m_iImage = iImage;
  m_dwStyle = dwStyle;
  m_iWidth = iWidth > 0 ? iWidth : 150;
}

CMFCToolBarEditBoxButton::~CMFCToolBarEditBoxButton() {
  if (m_pWndEdit != NULL) {
    if (m_pWndEdit->GetSafeHwnd() != NULL) m_pWndEdit->DestroyWindow();
    delete m_pWndEdit;
  }
}

void CMFCToolBarEditBoxButton::CopyFrom(const CMFCToolBarButton& s) {
  CMFCToolBarButton::CopyFrom(s);
  const CMFCToolBarEditBoxButton* pSrc = DYNAMIC_DOWNCAST(CMFCToolBarEditBoxButton, const_cast<CMFCToolBarButton*>(&s));
  if (pSrc == NULL) return;
  m_dwStyle = pSrc->m_dwStyle;
  m_iWidth = pSrc->m_iWidth;
  m_uiMenuResID = pSrc->m_uiMenuResID;
  m_strContents = pSrc->m_strContents;
  _SetEditText(m_strContents);
}

void CMFCToolBarEditBoxButton::Serialize(CArchive& ar) {
  CMFCToolBarButton::Serialize(ar);
  if (ar.IsStoring()) {
    ar << m_iWidth << m_dwStyle << m_strContents;
  } else {
    ar >> m_iWidth >> m_dwStyle >> m_strContents;
    _SetEditText(m_strContents);
  }
}

void CMFCToolBarEditBoxButton::_SetEditText(const CString& str) {
  if (m_pWndEdit == NULL || m_pWndEdit->GetSafeHwnd() == NULL) return;
  CString strOld;
  m_pWndEdit->GetWindowText(strOld);
  if (strOld == str) return;
  m_bChangingText = TRUE;
  m_pWndEdit->SetWindowText(str);
  m_bChangingText = FALSE;
}

void CMFCToolBarEditBoxButton::SetContents(const CString& sContents) {
  m_strContents = sContents;
  _SetEditText(sContents);
}

void CMFCToolBarEditBoxButton::SetStyle(UINT nStyle) {
  CMFCToolBarButton::SetStyle(nStyle);
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL)
    m_pWndEdit->EnableWindow((nStyle & TBBS_DISABLED) == 0);
}

BOOL CMFCToolBarEditBoxButton::IsWindowVisible() {
  return m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL && m_pWndEdit->IsWindowVisible();
}

BOOL CMFCToolBarEditBoxButton::HasFocus() const { return CMFCToolBarButton::HasFocus(); }

void CMFCToolBarEditBoxButton::EnableWindow(BOOL bEnable) {
  CMFCToolBarButton::EnableWindow(bEnable);
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL && m_pWndEdit->IsWindowEnabled() != bEnable)
    m_pWndEdit->EnableWindow(bEnable);
}

SIZE CMFCToolBarEditBoxButton::OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz) {
  if (!bHorz) return CMFCToolBarButton::OnCalculateSize(pDC, sizeDefault, bHorz);
  int cy = sizeDefault.cy;
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) {
    CRect r;
    m_pWndEdit->GetWindowRect(r);
    cy = max(cy, r.Height() + 2);
  }
  return CSize(m_iWidth, cy);
}

void CMFCToolBarEditBoxButton::OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz,
                                      BOOL bCustomizeMode, BOOL bHighlight, BOOL bDrawBorder,
                                      BOOL bGrayDisabledButtons) {
  if (bHorz && m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) {
    // The edit draws itself; a flat one gets a thin frame around it.
    if (m_bFlat) {
      CRect r;
      m_pWndEdit->GetWindowRect(r);
      m_pWndParent->ScreenToClient(r);
      r.InflateRect(1, 1);
      BOOL bHot = bHighlight || HasFocus();
      pDC->Draw3dRect(r, bHot ? afxGlobalData.clrBarDkShadow : afxGlobalData.clrBarShadow,
                      bHot ? afxGlobalData.clrBarDkShadow : afxGlobalData.clrBarShadow);
    }
    return;
  }
  CMFCToolBarButton::OnDraw(pDC, rect, pImages, bHorz, bCustomizeMode, bHighlight, bDrawBorder,
                            bGrayDisabledButtons);
}

void CMFCToolBarEditBoxButton::OnMove() {
  if (m_pWndEdit == NULL || m_pWndEdit->GetSafeHwnd() == NULL) return;
  CRect rect = m_rect;
  _AfxPlaceToolBarCtrl(this, m_pWndEdit, 0, TRUE);
  // The frame of a flat edit lies in the button, around the edit.
  if (m_bFlat && m_pWndEdit->IsWindowVisible()) {
    CRect r;
    m_pWndEdit->GetWindowRect(r);
    m_pWndParent->ScreenToClient(r);
    m_pWndEdit->SetWindowPos(NULL, rect.left + 2, r.top, rect.Width() - 4, r.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
  }
}

void CMFCToolBarEditBoxButton::OnShow(BOOL bShow) {
  if (m_pWndEdit == NULL || m_pWndEdit->GetSafeHwnd() == NULL) return;
  if (bShow)
    OnMove();
  else
    m_pWndEdit->ShowWindow(SW_HIDE);
}

CEdit* CMFCToolBarEditBoxButton::CreateEdit(CWnd* pWndParent, const CRect& rect) {
  CMFCToolBarEditCtrl* pEdit = new CMFCToolBarEditCtrl(*this);
  DWORD dwStyle = m_dwStyle | WS_CHILD | WS_TABSTOP | (m_bFlat ? 0 : WS_BORDER);
  if (!pEdit->Create(dwStyle, rect, pWndParent, m_nID)) {
    delete pEdit;
    return NULL;
  }
  return pEdit;
}

/// Makes the edit for the toolbar, its height from the font.
void CMFCToolBarEditBoxButton::_CreateControl(CWnd* pWndParent) {
  CFont* pFont = pWndParent->GetFont();
  if (pFont == NULL) pFont = &afxGlobalData.fontRegular;
  CClientDC dc(pWndParent);
  CFont* pOld = dc.SelectObject(pFont);
  TEXTMETRIC tm;
  dc.GetTextMetrics(&tm);
  dc.SelectObject(pOld);
  int cy = tm.tmHeight + (m_bFlat ? 4 : 6);
  m_pWndEdit = CreateEdit(pWndParent, CRect(0, 0, m_iWidth, cy));
  if (m_pWndEdit == NULL) return;
  m_pWndEdit->SetFont(pFont);
  _SetEditText(m_strContents);
  if (m_nStyle & TBBS_DISABLED) m_pWndEdit->EnableWindow(FALSE);
}

void CMFCToolBarEditBoxButton::OnChangeParentWnd(CWnd* pWndParent) {
  CMFCToolBarButton::OnChangeParentWnd(pWndParent);
  if (m_pWndEdit != NULL) {
    if (m_pWndEdit->GetSafeHwnd() != NULL) {
      if (pWndParent != NULL && ::GetParent(m_pWndEdit->m_hWnd) == pWndParent->GetSafeHwnd()) return;
      m_pWndEdit->DestroyWindow();
    }
    delete m_pWndEdit;
    m_pWndEdit = NULL;
  }
  if (pWndParent == NULL || pWndParent->GetSafeHwnd() == NULL) return;
  _CreateControl(pWndParent);
}

BOOL CMFCToolBarEditBoxButton::OnClick(CWnd*, BOOL) { return m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL; }

BOOL CMFCToolBarEditBoxButton::NotifyCommand(int iNotifyCode) {
  if (m_pWndEdit == NULL || m_pWndEdit->GetSafeHwnd() == NULL) return FALSE;
  if (iNotifyCode != EN_UPDATE && iNotifyCode != EN_CHANGE) return FALSE;
  CString str;
  m_pWndEdit->GetWindowText(str);
  // EN_UPDATE then EN_CHANGE come for one change: act on the first.
  if (str == m_strContents && iNotifyCode == EN_CHANGE) return FALSE;
  m_strContents = str;
  _AfxForEachCmdButton<CMFCToolBarEditBoxButton>(m_nID, [&](CMFCToolBarEditBoxButton* p) {
    if (p != this) p->SetContents(str);
    return TRUE;
  });
  return !m_bChangingText;
}

BOOL CMFCToolBarEditBoxButton::OnUpdateToolTip(CWnd* pWndParent, int, CToolTipCtrl& wndToolTip, CString& str) {
  if (m_pWndEdit == NULL || m_pWndEdit->GetSafeHwnd() == NULL || str.IsEmpty()) return FALSE;
  wndToolTip.AddTool(m_pWndEdit, str, NULL, 0);
  (void)pWndParent;
  return TRUE;
}

void CMFCToolBarEditBoxButton::OnGlobalFontsChanged() {
  CMFCToolBarButton::OnGlobalFontsChanged();
  if (m_pWndEdit != NULL && m_pWndEdit->GetSafeHwnd() != NULL) m_pWndEdit->SetFont(&afxGlobalData.fontRegular);
}

CMFCToolBarEditBoxButton* AFXAPI CMFCToolBarEditBoxButton::GetByCmd(UINT uiCmd) {
  CMFCToolBarEditBoxButton* pFound = NULL;
  _AfxForEachCmdButton<CMFCToolBarEditBoxButton>(uiCmd, [&](CMFCToolBarEditBoxButton* p) {
    pFound = p;
    return FALSE;
  });
  return pFound;
}

BOOL AFXAPI CMFCToolBarEditBoxButton::SetContentsAll(UINT uiCmd, const CString& strContents) {
  BOOL bAny = FALSE;
  _AfxForEachCmdButton<CMFCToolBarEditBoxButton>(uiCmd, [&](CMFCToolBarEditBoxButton* p) {
    p->SetContents(strContents);
    bAny = TRUE;
    return TRUE;
  });
  return bAny;
}

CString AFXAPI CMFCToolBarEditBoxButton::GetContentsAll(UINT uiCmd) {
  CMFCToolBarEditBoxButton* p = GetByCmd(uiCmd);
  return p != NULL ? p->GetContents() : CString();
}

// ---------------------------------------------------------------------
// CMFCToolBarSpinEditBoxButton

IMPLEMENT_SERIAL(CMFCToolBarSpinEditBoxButton, CMFCToolBarEditBoxButton, VERSIONABLE_SCHEMA | 1)

CMFCToolBarSpinEditBoxButton::CMFCToolBarSpinEditBoxButton() : m_nMin(0), m_nMax(100) {}

CMFCToolBarSpinEditBoxButton::CMFCToolBarSpinEditBoxButton(UINT uiID, int iImage, DWORD dwStyle, int iWidth)
    : CMFCToolBarEditBoxButton(uiID, iImage, dwStyle, iWidth), m_nMin(0), m_nMax(100) {}

CMFCToolBarSpinEditBoxButton::~CMFCToolBarSpinEditBoxButton() {
  if (m_wndSpin.GetSafeHwnd() != NULL) m_wndSpin.DestroyWindow();
}

void CMFCToolBarSpinEditBoxButton::CopyFrom(const CMFCToolBarButton& s) {
  CMFCToolBarEditBoxButton::CopyFrom(s);
  const CMFCToolBarSpinEditBoxButton* pSrc =
      DYNAMIC_DOWNCAST(CMFCToolBarSpinEditBoxButton, const_cast<CMFCToolBarButton*>(&s));
  if (pSrc != NULL) SetRange(pSrc->m_nMin, pSrc->m_nMax);
}

void CMFCToolBarSpinEditBoxButton::Serialize(CArchive& ar) {
  CMFCToolBarEditBoxButton::Serialize(ar);
  if (ar.IsStoring()) {
    ar << m_nMin << m_nMax;
  } else {
    int nMin, nMax;
    ar >> nMin >> nMax;
    SetRange(nMin, nMax);
  }
}

void CMFCToolBarSpinEditBoxButton::SetRange(int nMin, int nMax) {
  m_nMin = nMin;
  m_nMax = nMax;
  if (m_wndSpin.GetSafeHwnd() != NULL) m_wndSpin.SetRange32(nMin, nMax);
}

/// The edit, then the spin control with the edit as its buddy.
CEdit* CMFCToolBarSpinEditBoxButton::CreateEdit(CWnd* pWndParent, const CRect& rect) {
  CEdit* pEdit = CMFCToolBarEditBoxButton::CreateEdit(pWndParent, rect);
  if (pEdit == NULL) return NULL;
  if (m_wndSpin.GetSafeHwnd() != NULL) m_wndSpin.DestroyWindow();
  if (!m_wndSpin.Create(WS_CHILD | UDS_ARROWKEYS | UDS_SETBUDDYINT | UDS_NOTHOUSANDS, CRect(0, 0, 14, rect.Height()),
                        pWndParent, m_nID)) {
    pEdit->DestroyWindow();
    delete pEdit;
    return NULL;
  }
  m_wndSpin.SetBuddy(pEdit);
  m_wndSpin.SetRange32(m_nMin, m_nMax);
  return pEdit;
}

void CMFCToolBarSpinEditBoxButton::OnMove() {
  CMFCToolBarEditBoxButton::OnMove();
  if (m_pWndEdit == NULL || m_wndSpin.GetSafeHwnd() == NULL) return;
  if (!m_pWndEdit->IsWindowVisible()) {
    m_wndSpin.ShowWindow(SW_HIDE);
    return;
  }
  // The spin takes the right end of the edit's place.
  CRect r;
  m_pWndEdit->GetWindowRect(r);
  m_pWndParent->ScreenToClient(r);
  int cxSpin = ::GetSystemMetrics(SM_CXVSCROLL);
  m_pWndEdit->SetWindowPos(NULL, r.left, r.top, r.Width() - cxSpin, r.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
  m_wndSpin.SetWindowPos(NULL, r.right - cxSpin, r.top, cxSpin, r.Height(), SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void CMFCToolBarSpinEditBoxButton::OnShow(BOOL bShow) {
  CMFCToolBarEditBoxButton::OnShow(bShow);
  if (!bShow && m_wndSpin.GetSafeHwnd() != NULL) m_wndSpin.ShowWindow(SW_HIDE);
}

void CMFCToolBarSpinEditBoxButton::EnableWindow(BOOL bEnable) {
  CMFCToolBarEditBoxButton::EnableWindow(bEnable);
  if (m_wndSpin.GetSafeHwnd() != NULL) m_wndSpin.EnableWindow(bEnable);
}

BOOL CMFCToolBarSpinEditBoxButton::OnUpdateToolTip(CWnd* pWndParent, int iButtonIndex, CToolTipCtrl& wndToolTip,
                                                   CString& str) {
  if (!CMFCToolBarEditBoxButton::OnUpdateToolTip(pWndParent, iButtonIndex, wndToolTip, str)) return FALSE;
  if (m_wndSpin.GetSafeHwnd() != NULL) wndToolTip.AddTool(&m_wndSpin, str, NULL, 0);
  return TRUE;
}

BOOL CMFCToolBarSpinEditBoxButton::NotifyCommand(int iNotifyCode) {
  return CMFCToolBarEditBoxButton::NotifyCommand(iNotifyCode);
}

// ---------------------------------------------------------------------
// CMFCToolBarFontComboBox

// The font list of the button. The button owns the fonts, so the items
// are not freed with the list.
class CMFCToolBarFontComboBoxCtrl_ : public CMFCFontComboBox {
public:
  virtual void DeleteItem(LPDELETEITEMSTRUCT) {}
  virtual void MeasureItem(LPMEASUREITEMSTRUCT lpMIS) {
    CMFCFontComboBox::MeasureItem(lpMIS);
    lpMIS->itemHeight = max((int)lpMIS->itemHeight, CMFCToolBarFontComboBox::m_nFontHeight);
  }
};

IMPLEMENT_SERIAL(CMFCToolBarFontComboBox, CMFCToolBarComboBoxButton, VERSIONABLE_SCHEMA | 1)

int CMFCToolBarFontComboBox::m_nFontHeight = 0;

CMFCToolBarFontComboBox::CMFCToolBarFontComboBox()
    : m_nFontType(DEVICE_FONTTYPE | RASTER_FONTTYPE | TRUETYPE_FONTTYPE), m_nCharSet(DEFAULT_CHARSET),
      m_nPitchAndFamily(DEFAULT_PITCH) {}

CMFCToolBarFontComboBox::CMFCToolBarFontComboBox(UINT uiID, int iImage, int nFontType, BYTE nCharSet, DWORD dwStyle,
                                                 int iWidth, BYTE nPitchAndFamily)
    : CMFCToolBarComboBoxButton(uiID, iImage, dwStyle, iWidth), m_nFontType(nFontType), m_nCharSet(nCharSet),
      m_nPitchAndFamily(nPitchAndFamily) {
  _RebuildFonts();
}

CMFCToolBarFontComboBox::~CMFCToolBarFontComboBox() {
  // The combo box goes first: it points to the fonts.
  if (m_pWndCombo != NULL) {
    if (m_pWndCombo->GetSafeHwnd() != NULL) m_pWndCombo->DestroyWindow();
    delete m_pWndCombo;
    m_pWndCombo = NULL;
  }
  while (!m_lstFonts.IsEmpty()) delete m_lstFonts.RemoveHead();
}

void CMFCToolBarFontComboBox::RemoveAllItems() {
  CMFCToolBarComboBoxButton::RemoveAllItems();
  while (!m_lstFonts.IsEmpty()) delete m_lstFonts.RemoveHead();
}

void CMFCToolBarFontComboBox::CopyFrom(const CMFCToolBarButton& s) {
  const CMFCToolBarFontComboBox* pSrc = DYNAMIC_DOWNCAST(CMFCToolBarFontComboBox, const_cast<CMFCToolBarButton*>(&s));
  if (pSrc == NULL) {
    CMFCToolBarComboBoxButton::CopyFrom(s);
    return;
  }
  // The fonts are made again: each button owns its own.
  CMFCToolBarButton::CopyFrom(s);
  m_dwStyle = pSrc->m_dwStyle;
  m_iWidth = pSrc->m_iWidth;
  m_nDropDownHeight = pSrc->m_nDropDownHeight;
  m_nFontType = pSrc->m_nFontType;
  m_nCharSet = pSrc->m_nCharSet;
  m_nPitchAndFamily = pSrc->m_nPitchAndFamily;
  _RebuildFonts();
  SetText(pSrc->m_strEdit);
}

int CALLBACK CMFCToolBarFontComboBox::_EnumProc(const LOGFONT* plf, const TEXTMETRIC*, DWORD nType, LPARAM lParam) {
  CMFCToolBarFontComboBox* pThis = (CMFCToolBarFontComboBox*)lParam;
  int nFlag = (nType & TRUETYPE_FONTTYPE) ? TRUETYPE_FONTTYPE : (nType & RASTER_FONTTYPE) ? RASTER_FONTTYPE : DEVICE_FONTTYPE;
  if (!(pThis->m_nFontType & nFlag) || plf->lfFaceName[0] == _T('@')) return 1;
  if (pThis->m_nPitchAndFamily != DEFAULT_PITCH && (plf->lfPitchAndFamily & 0x0F) != (pThis->m_nPitchAndFamily & 0x0F))
    return 1;
  // One entry for each face.
  for (POSITION pos = pThis->m_lstFonts.GetHeadPosition(); pos != NULL;)
    if (((CMFCFontInfo*)pThis->m_lstFonts.GetNext(pos))->m_strName == plf->lfFaceName) return 1;
  const ENUMLOGFONTEX* pelf = (const ENUMLOGFONTEX*)plf;
  CMFCFontInfo* pInfo = new CMFCFontInfo(plf->lfFaceName,
                                         pThis->m_nCharSet == DEFAULT_CHARSET ? _T("") : (LPCTSTR)pelf->elfScript,
                                         plf->lfCharSet, plf->lfPitchAndFamily, (int)nType);
  // Sorted by name.
  POSITION pos = pThis->m_lstFonts.GetHeadPosition();
  while (pos != NULL && ((CMFCFontInfo*)pThis->m_lstFonts.GetAt(pos))->m_strName.CompareNoCase(pInfo->m_strName) < 0)
    pThis->m_lstFonts.GetNext(pos);
  if (pos != NULL)
    pThis->m_lstFonts.InsertBefore(pos, pInfo);
  else
    pThis->m_lstFonts.AddTail(pInfo);
  return 1;
}

/// Enumerates the fonts of the screen into the items.
void CMFCToolBarFontComboBox::_RebuildFonts() {
  RemoveAllItems();
  HDC hDC = ::GetDC(NULL);
  LOGFONT lf;
  memset(&lf, 0, sizeof(lf));
  lf.lfCharSet = m_nCharSet;
  ::EnumFontFamiliesEx(hDC, &lf, (FONTENUMPROC)_EnumProc, (LPARAM)this, 0);
  ::ReleaseDC(NULL, hDC);
  for (POSITION pos = m_lstFonts.GetHeadPosition(); pos != NULL;) {
    CMFCFontInfo* p = (CMFCFontInfo*)m_lstFonts.GetNext(pos);
    m_lstItems.AddTail(p->GetFullName());
    m_lstItemData.AddTail((DWORD_PTR)p);
  }
  _SyncCombo();
}

CComboBox* CMFCToolBarFontComboBox::CreateCombo(CWnd* pWndParent, const CRect& rect) {
  CMFCToolBarFontComboBoxCtrl_* pCombo = new CMFCToolBarFontComboBoxCtrl_;
  if (!pCombo->Create(m_dwStyle | WS_CHILD | WS_VSCROLL | WS_TABSTOP, rect, pWndParent, m_nID)) {
    delete pCombo;
    return NULL;
  }
  return pCombo;
}

BOOL CMFCToolBarFontComboBox::SetFont(LPCTSTR lpszName, BYTE nCharSet, BOOL bExact) {
  if (lpszName == NULL) return FALSE;
  CString strName = lpszName;
  int i = 0, iPrefix = -1;
  for (POSITION pos = m_lstItemData.GetHeadPosition(); pos != NULL; i++) {
    const CMFCFontInfo* p = (const CMFCFontInfo*)m_lstItemData.GetNext(pos);
    if (nCharSet != DEFAULT_CHARSET && p->m_nCharSet != nCharSet) continue;
    if (p->m_strName.CompareNoCase(strName) == 0) return SelectItem(i, FALSE);
    if (iPrefix < 0 && !bExact && p->m_strName.Left(strName.GetLength()).CompareNoCase(strName) == 0) iPrefix = i;
  }
  return iPrefix >= 0 && SelectItem(iPrefix, FALSE);
}

// ---------------------------------------------------------------------
// CMFCToolBarFontSizeComboBox

IMPLEMENT_SERIAL(CMFCToolBarFontSizeComboBox, CMFCToolBarComboBoxButton, VERSIONABLE_SCHEMA | 1)

// The sizes of a scalable font, in points.
static const int s_nAfxFontSizes[] = {8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24, 26, 28, 36, 48, 72};

CMFCToolBarFontSizeComboBox::CMFCToolBarFontSizeComboBox() : m_nLogVert(96) {}

CMFCToolBarFontSizeComboBox::CMFCToolBarFontSizeComboBox(UINT uiID, int iImage, DWORD dwStyle, int iWidth)
    : CMFCToolBarComboBoxButton(uiID, iImage, dwStyle, iWidth), m_nLogVert(96) {}

CMFCToolBarFontSizeComboBox::~CMFCToolBarFontSizeComboBox() {}

/// Writes a size in twips as points, with one decimal when it has one.
CString CMFCToolBarFontSizeComboBox::_TwipsToPointString(int nTwips) const {
  CString str;
  if (nTwips % 20 == 0)
    str.Format(_T("%d"), nTwips / 20);
  else
    str.Format(_T("%.1f"), nTwips / 20.0);
  return str;
}

struct AFX_FONTSIZE_ENUM {
  CMFCToolBarFontSizeComboBox* pThis;
  int nLogVert;
  BOOL bScalable;
  CArray<int, int> arSizes;  // in twips
};

int CALLBACK CMFCToolBarFontSizeComboBox::_EnumSizeProc(const LOGFONT* plf, const TEXTMETRIC* ptm, DWORD nType,
                                                        LPARAM lParam) {
  AFX_FONTSIZE_ENUM* p = (AFX_FONTSIZE_ENUM*)lParam;
  if ((nType & TRUETYPE_FONTTYPE) || !(nType & RASTER_FONTTYPE)) {
    p->bScalable = TRUE;
    return 0;
  }
  // A bitmap font: its cell height less the internal leading, in points.
  int nTwips = ::MulDiv(ptm->tmHeight - ptm->tmInternalLeading, 1440, p->nLogVert);
  nTwips = (nTwips + 10) / 20 * 20;
  for (int i = 0; i < p->arSizes.GetSize(); i++)
    if (p->arSizes[i] == nTwips) return 1;
  int i = 0;
  while (i < p->arSizes.GetSize() && p->arSizes[i] < nTwips) i++;
  p->arSizes.InsertAt(i, nTwips);
  (void)plf;
  return 1;
}

void CMFCToolBarFontSizeComboBox::RebuildFontSizes(const CString& strFontName) {
  CString strOld = GetText();
  RemoveAllItems();
  HDC hDC = ::GetDC(NULL);
  m_nLogVert = ::GetDeviceCaps(hDC, LOGPIXELSY);
  AFX_FONTSIZE_ENUM e;
  e.pThis = this;
  e.nLogVert = m_nLogVert;
  e.bScalable = FALSE;
  LOGFONT lf;
  memset(&lf, 0, sizeof(lf));
  lf.lfCharSet = DEFAULT_CHARSET;
  lstrcpyn(lf.lfFaceName, strFontName, LF_FACESIZE);
  if (!strFontName.IsEmpty()) ::EnumFontFamiliesEx(hDC, &lf, (FONTENUMPROC)_EnumSizeProc, (LPARAM)&e, 0);
  ::ReleaseDC(NULL, hDC);
  if (e.bScalable || e.arSizes.GetSize() == 0) {
    e.arSizes.RemoveAll();
    for (int n : s_nAfxFontSizes) e.arSizes.Add(n * 20);
  }
  for (int i = 0; i < e.arSizes.GetSize(); i++) AddItem(_TwipsToPointString(e.arSizes[i]));
  // The old size stays, as a text when the new font does not have it.
  SetText(strOld);
}

int CMFCToolBarFontSizeComboBox::GetTwipSize() const {
  CString str = m_strEdit;
  if (m_pWndCombo != NULL && m_pWndCombo->GetSafeHwnd() != NULL) m_pWndCombo->GetWindowText(str);
  str.Trim();
  if (str.IsEmpty()) return -2;
  LPTSTR pEnd = NULL;
  double d = _tcstod(str, &pEnd);
  if (pEnd == NULL || *pEnd != 0 || d <= 0 || d > 1638) return -1;
  return (int)(d * 20 + 0.5);
}

void CMFCToolBarFontSizeComboBox::SetTwipSize(int nSize) {
  SetText(nSize > 0 ? _TwipsToPointString(nSize) : CString());
}

// ---------------------------------------------------------------------
// CMFCToolBarDateTimeCtrl

IMPLEMENT_DYNAMIC(CMFCToolBarDateTimeCtrlImpl, CDateTimeCtrl)

BEGIN_MESSAGE_MAP(CMFCToolBarDateTimeCtrlImpl, CDateTimeCtrl)
  ON_NOTIFY_REFLECT_EX(DTN_DATETIMECHANGE, OnDateTimeChange)
END_MESSAGE_MAP()

/// The picker's change goes to the button, then on to the toolbar.
BOOL CMFCToolBarDateTimeCtrlImpl::OnDateTimeChange(NMHDR*, LRESULT* pResult) {
  *pResult = 0;
  if (m_button.NotifyCommand(DTN_DATETIMECHANGE)) {
    CMFCToolBar* pBar = DYNAMIC_DOWNCAST(CMFCToolBar, GetParent());
    CWnd* pTarget = pBar != NULL ? _AfxBarCommandWnd(pBar) : GetOwner();
    if (pTarget != NULL) pTarget->SendMessage(WM_COMMAND, MAKEWPARAM(m_button.m_nID, 0), 0);
  }
  return FALSE;
}

IMPLEMENT_SERIAL(CMFCToolBarDateTimeCtrl, CMFCToolBarButton, VERSIONABLE_SCHEMA | 1)

CMFCToolBarDateTimeCtrl::CMFCToolBarDateTimeCtrl()
    : m_dwStyle(0), m_iWidth(150), m_bTimeValid(TRUE), m_pWndDateTime(NULL), m_bInSync(FALSE) {
  ::GetLocalTime(&m_time);
}

CMFCToolBarDateTimeCtrl::CMFCToolBarDateTimeCtrl(UINT uiID, int iImage, DWORD dwStyle, int iWidth)
    : CMFCToolBarDateTimeCtrl() {
  m_nID = uiID;
  m_iImage = iImage;
  m_dwStyle = dwStyle;
  m_iWidth = iWidth > 0 ? iWidth : 150;
}

CMFCToolBarDateTimeCtrl::~CMFCToolBarDateTimeCtrl() {
  if (m_pWndDateTime != NULL) {
    if (m_pWndDateTime->GetSafeHwnd() != NULL) m_pWndDateTime->DestroyWindow();
    delete m_pWndDateTime;
  }
}

void CMFCToolBarDateTimeCtrl::CopyFrom(const CMFCToolBarButton& s) {
  CMFCToolBarButton::CopyFrom(s);
  const CMFCToolBarDateTimeCtrl* pSrc = DYNAMIC_DOWNCAST(CMFCToolBarDateTimeCtrl, const_cast<CMFCToolBarButton*>(&s));
  if (pSrc == NULL) return;
  m_dwStyle = pSrc->m_dwStyle;
  m_iWidth = pSrc->m_iWidth;
  SYSTEMTIME st;
  if (pSrc->GetTime(&st) == GDT_VALID)
    SetTime(&st);
  else
    SetTime((LPSYSTEMTIME)NULL);
}

void CMFCToolBarDateTimeCtrl::Serialize(CArchive& ar) {
  CMFCToolBarButton::Serialize(ar);
  if (ar.IsStoring()) {
    ar << m_iWidth << m_dwStyle;
  } else {
    ar >> m_iWidth >> m_dwStyle;
  }
}

BOOL CMFCToolBarDateTimeCtrl::SetTime(LPSYSTEMTIME pTimeNew) {
  m_bTimeValid = pTimeNew != NULL;
  if (pTimeNew != NULL) m_time = *pTimeNew;
  if (m_pWndDateTime == NULL || m_pWndDateTime->GetSafeHwnd() == NULL) return TRUE;
  m_bInSync = TRUE;
  BOOL bOK = m_pWndDateTime->SetTime(pTimeNew);
  m_bInSync = FALSE;
  return bOK;
}

BOOL CMFCToolBarDateTimeCtrl::SetTime(const COleDateTime& timeNew) {
  SYSTEMTIME st;
  if (timeNew.GetStatus() != COleDateTime::valid || !timeNew.GetAsSystemTime(st)) return SetTime((LPSYSTEMTIME)NULL);
  return SetTime(&st);
}

BOOL CMFCToolBarDateTimeCtrl::SetTime(const CTime* pTimeNew) {
  SYSTEMTIME st;
  if (pTimeNew == NULL || !pTimeNew->GetAsSystemTime(st)) return SetTime((LPSYSTEMTIME)NULL);
  return SetTime(&st);
}

DWORD CMFCToolBarDateTimeCtrl::GetTime(LPSYSTEMTIME pTimeDest) const {
  if (m_pWndDateTime != NULL && m_pWndDateTime->GetSafeHwnd() != NULL) return m_pWndDateTime->GetTime(pTimeDest);
  if (!m_bTimeValid) return GDT_NONE;
  *pTimeDest = m_time;
  return GDT_VALID;
}

BOOL CMFCToolBarDateTimeCtrl::GetTime(COleDateTime& timeDest) const {
  SYSTEMTIME st;
  if (GetTime(&st) != GDT_VALID) {
    timeDest.SetStatus(COleDateTime::null);
    return FALSE;
  }
  timeDest = COleDateTime(st);
  return TRUE;
}

DWORD CMFCToolBarDateTimeCtrl::GetTime(CTime& timeDest) const {
  SYSTEMTIME st;
  DWORD dw = GetTime(&st);
  if (dw == GDT_VALID) timeDest = CTime(st);
  return dw;
}

BOOL CMFCToolBarDateTimeCtrl::IsWindowVisible() {
  return m_pWndDateTime != NULL && m_pWndDateTime->GetSafeHwnd() != NULL && m_pWndDateTime->IsWindowVisible();
}

void CMFCToolBarDateTimeCtrl::EnableWindow(BOOL bEnable) {
  CMFCToolBarButton::EnableWindow(bEnable);
  if (m_pWndDateTime != NULL && m_pWndDateTime->GetSafeHwnd() != NULL) m_pWndDateTime->EnableWindow(bEnable);
}

SIZE CMFCToolBarDateTimeCtrl::OnCalculateSize(CDC* pDC, const CSize& sizeDefault, BOOL bHorz) {
  if (!bHorz) return CMFCToolBarButton::OnCalculateSize(pDC, sizeDefault, bHorz);
  int cy = sizeDefault.cy;
  if (m_pWndDateTime != NULL && m_pWndDateTime->GetSafeHwnd() != NULL) {
    CRect r;
    m_pWndDateTime->GetWindowRect(r);
    cy = max(cy, r.Height() + 2);
  }
  return CSize(m_iWidth, cy);
}

void CMFCToolBarDateTimeCtrl::OnDraw(CDC* pDC, const CRect& rect, CMFCToolBarImages* pImages, BOOL bHorz,
                                     BOOL bCustomizeMode, BOOL bHighlight, BOOL bDrawBorder, BOOL bGrayDisabledButtons) {
  if (bHorz && m_pWndDateTime != NULL && m_pWndDateTime->GetSafeHwnd() != NULL) return;
  CMFCToolBarButton::OnDraw(pDC, rect, pImages, bHorz, bCustomizeMode, bHighlight, bDrawBorder,
                            bGrayDisabledButtons);
}

void CMFCToolBarDateTimeCtrl::OnMove() { _AfxPlaceToolBarCtrl(this, m_pWndDateTime, 0, TRUE); }

void CMFCToolBarDateTimeCtrl::OnShow(BOOL bShow) {
  if (m_pWndDateTime == NULL || m_pWndDateTime->GetSafeHwnd() == NULL) return;
  if (bShow)
    OnMove();
  else
    m_pWndDateTime->ShowWindow(SW_HIDE);
}

CMFCToolBarDateTimeCtrlImpl* CMFCToolBarDateTimeCtrl::CreateDateTimeCtrl(CWnd* pWndParent, const CRect& rect) {
  CMFCToolBarDateTimeCtrlImpl* p = new CMFCToolBarDateTimeCtrlImpl(*this);
  if (!p->Create(m_dwStyle | WS_CHILD | WS_TABSTOP, rect, pWndParent, m_nID)) {
    delete p;
    return NULL;
  }
  return p;
}

void CMFCToolBarDateTimeCtrl::OnChangeParentWnd(CWnd* pWndParent) {
  // The time, from the old picker.
  SYSTEMTIME st;
  if (m_pWndDateTime != NULL && m_pWndDateTime->GetSafeHwnd() != NULL) {
    m_bTimeValid = m_pWndDateTime->GetTime(&st) == GDT_VALID;
    if (m_bTimeValid) m_time = st;
  }
  CMFCToolBarButton::OnChangeParentWnd(pWndParent);
  if (m_pWndDateTime != NULL) {
    if (m_pWndDateTime->GetSafeHwnd() != NULL) {
      if (pWndParent != NULL && ::GetParent(m_pWndDateTime->m_hWnd) == pWndParent->GetSafeHwnd()) return;
      m_pWndDateTime->DestroyWindow();
    }
    delete m_pWndDateTime;
    m_pWndDateTime = NULL;
  }
  if (pWndParent == NULL || pWndParent->GetSafeHwnd() == NULL) return;
  CFont* pFont = pWndParent->GetFont();
  if (pFont == NULL) pFont = &afxGlobalData.fontRegular;
  CClientDC dc(pWndParent);
  CFont* pOld = dc.SelectObject(pFont);
  TEXTMETRIC tm;
  dc.GetTextMetrics(&tm);
  dc.SelectObject(pOld);
  m_pWndDateTime = CreateDateTimeCtrl(pWndParent, CRect(0, 0, m_iWidth, tm.tmHeight + 8));
  if (m_pWndDateTime == NULL) return;
  m_pWndDateTime->SetFont(pFont);
  SetTime(m_bTimeValid ? &m_time : NULL);
  if (m_nStyle & TBBS_DISABLED) m_pWndDateTime->EnableWindow(FALSE);
}

BOOL CMFCToolBarDateTimeCtrl::OnClick(CWnd*, BOOL) {
  return m_pWndDateTime != NULL && m_pWndDateTime->GetSafeHwnd() != NULL;
}

BOOL CMFCToolBarDateTimeCtrl::NotifyCommand(int iNotifyCode) {
  if (iNotifyCode != DTN_DATETIMECHANGE || m_bInSync || m_pWndDateTime == NULL) return FALSE;
  SYSTEMTIME st;
  BOOL bValid = m_pWndDateTime->GetTime(&st) == GDT_VALID;
  m_bTimeValid = bValid;
  if (bValid) m_time = st;
  _AfxForEachCmdButton<CMFCToolBarDateTimeCtrl>(m_nID, [&](CMFCToolBarDateTimeCtrl* p) {
    if (p != this) p->SetTime(bValid ? &st : NULL);
    return TRUE;
  });
  return TRUE;
}

CMFCToolBarDateTimeCtrl* AFXAPI CMFCToolBarDateTimeCtrl::GetByCmd(UINT uiCmd) {
  CMFCToolBarDateTimeCtrl* pFound = NULL;
  _AfxForEachCmdButton<CMFCToolBarDateTimeCtrl>(uiCmd, [&](CMFCToolBarDateTimeCtrl* p) {
    pFound = p;
    return FALSE;
  });
  return pFound;
}

BOOL AFXAPI CMFCToolBarDateTimeCtrl::SetTimeAll(UINT uiCmd, const COleDateTime& timeNew) {
  BOOL bAny = FALSE;
  _AfxForEachCmdButton<CMFCToolBarDateTimeCtrl>(uiCmd, [&](CMFCToolBarDateTimeCtrl* p) {
    bAny |= p->SetTime(timeNew);
    return TRUE;
  });
  return bAny;
}

BOOL AFXAPI CMFCToolBarDateTimeCtrl::SetTimeAll(UINT uiCmd, const CTime* pTimeNew) {
  BOOL bAny = FALSE;
  _AfxForEachCmdButton<CMFCToolBarDateTimeCtrl>(uiCmd, [&](CMFCToolBarDateTimeCtrl* p) {
    bAny |= p->SetTime(pTimeNew);
    return TRUE;
  });
  return bAny;
}

COleDateTime AFXAPI CMFCToolBarDateTimeCtrl::GetTimeAll(UINT uiCmd) {
  COleDateTime t;
  CMFCToolBarDateTimeCtrl* p = GetByCmd(uiCmd);
  if (p != NULL)
    p->GetTime(t);
  else
    t.SetStatus(COleDateTime::invalid);
  return t;
}

DWORD AFXAPI CMFCToolBarDateTimeCtrl::GetTimeAll(UINT uiCmd, CTime& timeDest) {
  CMFCToolBarDateTimeCtrl* p = GetByCmd(uiCmd);
  return p != NULL ? p->GetTime(timeDest) : GDT_NONE;
}
