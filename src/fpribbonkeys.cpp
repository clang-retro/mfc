// fpribbonkeys.cpp - the ribbon's key tips: CMFCRibbonKeyTip, and the
// keyboard navigation of CMFCRibbonBar with them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#include "afximpl.h"
#include <afxribbonbar.h>
#include <afxribbonkeytip.h>
#include <afxribbonbutton.h>
#include <afxvisualmanager.h>
#include "afxribbonimpl.h"

// ---------------------------------------------------------------------
// CMFCRibbonKeyTip

BEGIN_MESSAGE_MAP(CMFCRibbonKeyTip, CWnd)
ON_WM_PAINT()
ON_WM_MOUSEACTIVATE()
END_MESSAGE_MAP()

CMFCRibbonKeyTip::CMFCRibbonKeyTip(CMFCRibbonBaseElement* pElement, BOOL bIsMenu)
    : m_pElement(pElement), m_bIsMenu(bIsMenu) {
  if (pElement != NULL) m_strKeys = bIsMenu ? pElement->GetMenuKeys() : pElement->GetKeys();
}

CMFCRibbonKeyTip::~CMFCRibbonKeyTip() {
  if (m_hWnd != NULL) DestroyWindow();
}

CRect CMFCRibbonKeyTip::CalcRect(CSize size) const {
  CWnd* pHost = m_pElement->GetParentWnd();
  CRect rect = m_pElement->GetRect();
  pHost->ClientToScreen(rect);
  CPoint pt;
  if (m_pElement->IsKindOf(RUNTIME_CLASS(CMFCRibbonTab))) {
    // Under the middle of the tab.
    pt = CPoint(rect.CenterPoint().x - size.cx / 2, rect.bottom - size.cy / 3);
  } else if (m_pElement->IsLargeMode() || m_pElement->IsQATMode() ||
             m_pElement->IsKindOf(RUNTIME_CLASS(CMFCRibbonApplicationButton))) {
    // On the bottom edge, in the middle.
    pt = CPoint(rect.CenterPoint().x - size.cx / 2, rect.bottom - size.cy / 2);
  } else {
    // A small element: by its picture, at the left.
    pt = CPoint(rect.left + 4, rect.CenterPoint().y);
  }
  return CRect(pt, size);
}

BOOL CMFCRibbonKeyTip::Show(BOOL bRepos) {
  if (m_pElement == NULL || m_pElement->GetParentWnd() == NULL || m_pElement->GetRect().IsRectEmpty()) return FALSE;
  CClientDC dcScreen(NULL);
  CFont* pOld = dcScreen.SelectObject(CMFCRibbonBar::_GetFont());
  CSize sizeText = dcScreen.GetTextExtent(m_strKeys.IsEmpty() ? CString(_T("W")) : m_strKeys);
  dcScreen.SelectObject(pOld);
  CSize size(max(sizeText.cx + 8, sizeText.cy + 4), sizeText.cy + 4);
  CRect rect = CalcRect(size);
  if (m_hWnd == NULL) {
    LPCTSTR lpszClass = AfxRegisterWndClass(CS_SAVEBITS, ::LoadCursor(NULL, IDC_ARROW));
    if (!CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, lpszClass, NULL, WS_POPUP | WS_BORDER, rect,
                  m_pElement->GetParentWnd(), 0))
      return FALSE;
  } else if (!bRepos && IsWindowVisible()) {
    return TRUE;
  }
  SetWindowPos(&CWnd::wndTopMost, rect.left, rect.top, rect.Width(), rect.Height(), SWP_NOACTIVATE | SWP_SHOWWINDOW);
  return TRUE;
}

void CMFCRibbonKeyTip::Hide() {
  if (m_hWnd != NULL) ShowWindow(SW_HIDE);
}

void CMFCRibbonKeyTip::OnPaint() {
  CPaintDC dc(this);
  CRect rect;
  GetClientRect(rect);
  dc.FillSolidRect(rect, ::GetSysColor(COLOR_INFOBK));
  CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
  dc.SetBkMode(TRANSPARENT);
  // A key tip of a disabled element shows, but dim.
  BOOL bDisabled = m_pElement != NULL && m_pElement->IsDisabled();
  dc.SetTextColor(::GetSysColor(bDisabled ? COLOR_GRAYTEXT : COLOR_INFOTEXT));
  dc.DrawText(m_strKeys, rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
  dc.SelectObject(pOld);
}

// ---------------------------------------------------------------------
// CMFCRibbonBar's key tips

CMFCRibbonKeyTip* CMFCRibbonBar::GetKeyTip(int nIndex) const {
  return nIndex >= 0 && nIndex < m_arKeyTips.GetSize() ? m_arKeyTips[nIndex] : NULL;
}

CMFCRibbonKeyTip* CMFCRibbonBar::FindKeyTip(LPCTSTR lpszKeys) const {
  for (INT_PTR i = 0; i < m_arKeyTips.GetSize(); i++)
    if (m_arKeyTips[i]->GetKeys().CompareNoCase(lpszKeys) == 0) return m_arKeyTips[i];
  return NULL;
}

CString CMFCRibbonBar::_MakeKeys(const CString& strText, CMapStringToPtr& mapUsed) {
  void* p;
  // A letter or digit of the text, the & one first.
  CString strLabel = strText;
  int iNewLine = strLabel.Find(_T('\n'));
  if (iNewLine >= 0) strLabel = strLabel.Left(iNewLine);
  int iAmp = strLabel.Find(_T('&'));
  if (iAmp >= 0 && iAmp + 1 < strLabel.GetLength()) strLabel = strLabel.Mid(iAmp + 1, 1) + strLabel;
  for (int i = 0; i < strLabel.GetLength(); i++) {
    TCHAR ch = strLabel[i];
    if (!_istalnum(ch)) continue;
    CString strKey(ch);
    strKey.MakeUpper();
    if (!mapUsed.Lookup(strKey, p)) return strKey;
  }
  // Then the first letter with a digit, then Y with a digit.
  CString strFirst = _T("Y");
  for (int i = 0; i < strLabel.GetLength(); i++)
    if (_istalpha(strLabel[i])) {
      strFirst = CString(strLabel[i]);
      strFirst.MakeUpper();
      break;
    }
  for (int n = 1; n < 100; n++) {
    CString strKey;
    strKey.Format(_T("%s%d"), (LPCTSTR)strFirst, n);
    if (!mapUsed.Lookup(strKey, p)) return strKey;
  }
  return CString();
}

void CMFCRibbonBar::_AddKeyTip(CMFCRibbonBaseElement* pElem, LPCTSTR lpszKeys, CMapStringToPtr& mapUsed) {
  if (pElem == NULL || !pElem->IsVisible() || pElem->GetRect().IsRectEmpty() || pElem->IsSeparator()) return;
  CMFCRibbonKeyTip* pKeyTip = new CMFCRibbonKeyTip(pElem);
  CString strKeys = lpszKeys != NULL ? CString(lpszKeys) : pKeyTip->GetKeys();
  if (strKeys.IsEmpty()) strKeys = _MakeKeys(pElem->GetText(), mapUsed);
  strKeys.MakeUpper();
  pKeyTip->SetKeys(strKeys);
  mapUsed.SetAt(strKeys, pKeyTip);
  m_arKeyTips.Add(pKeyTip);
}

void CMFCRibbonBar::_ShowKeyTips(int nLevel) {
  HideKeyTips();
  if (!m_bKeyTips || m_hWnd == NULL || !IsWindowVisible()) return;
  CMapStringToPtr mapUsed;
  // The elements' own keys first, so that the made ones go round them.
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> arElems;
  CStringArray arKeys;  // a key for each element; empty: its own
  if (nLevel == 0) {
    if (m_pMainButton != NULL) {
      arElems.Add(m_pMainButton);
      arKeys.Add(CString(m_pMainButton->GetKeys()).IsEmpty() ? _T("F") : _T(""));
    }
    for (int i = 0; i < m_arCategories.GetSize(); i++) {
      CMFCRibbonCategory* pCategory = m_arCategories[i];
      if (pCategory == m_pMainCategory || !pCategory->IsVisible()) continue;
      arElems.Add(&pCategory->m_Tab);
      arKeys.Add(_T(""));
    }
    // The quick access toolbar's commands: 1 to 9, then 09, 08 and on.
    for (int i = 0; i < m_arQAT.GetSize(); i++) {
      CString strKey;
      if (i < 9)
        strKey.Format(_T("%d"), i + 1);
      else
        strKey.Format(_T("0%d"), max(1, 18 - i));
      // A copy keeps its original's keys, which the original uses.
      arElems.Add(m_arQAT[i]);
      arKeys.Add(strKey);
    }
    for (int i = 0; i < m_arTabElements.GetSize(); i++) {
      arElems.Add(m_arTabElements[i]);
      arKeys.Add(_T(""));
    }
  } else if (m_pActiveCategory != NULL) {
    for (int i = 0; i < m_pActiveCategory->GetPanelCount(); i++) {
      CMFCRibbonPanel* pPanel = m_pActiveCategory->GetPanel(i);
      if (pPanel->IsCollapsed()) {
        // A collapsed panel: its button opens it.
        arElems.Add(&pPanel->_GetDefaultButton());
        arKeys.Add(pPanel->m_strKeys);
        continue;
      }
      CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> ar;
      pPanel->GetElements(ar);
      for (int j = 0; j < ar.GetSize(); j++) {
        arElems.Add(ar[j]);
        arKeys.Add(_T(""));
      }
    }
  }
  // An element's own keys: the given ones, its keys, or the & letter of its text.
  for (int i = 0; i < arElems.GetSize(); i++) {
    if (arKeys[i].IsEmpty()) arKeys[i] = arElems[i]->GetKeys();
    if (arKeys[i].IsEmpty()) {
      CString strText = arElems[i]->GetText();
      int iAmp = strText.Find(_T('&'));
      if (iAmp >= 0 && iAmp + 1 < strText.GetLength() && _istalnum(strText[iAmp + 1])) arKeys[i] = strText.Mid(iAmp + 1, 1);
    }
    arKeys[i].MakeUpper();
    if (!arKeys[i].IsEmpty()) mapUsed.SetAt(arKeys[i], NULL);
  }
  void* p;
  for (int i = 0; i < arElems.GetSize(); i++) {
    CString strOwn = arKeys[i];
    // Two elements with the same keys: the second gets made keys.
    BOOL bTaken = !strOwn.IsEmpty() && mapUsed.Lookup(strOwn, p) && p != NULL;
    _AddKeyTip(arElems[i], strOwn.IsEmpty() || bTaken ? NULL : (LPCTSTR)strOwn, mapUsed);
    if (bTaken && m_arKeyTips.GetSize() > 0 && m_arKeyTips[m_arKeyTips.GetSize() - 1]->GetElement() == arElems[i]) {
      CMFCRibbonKeyTip* pKeyTip = m_arKeyTips[m_arKeyTips.GetSize() - 1];
      mapUsed.RemoveKey(pKeyTip->GetKeys());
      pKeyTip->SetKeys(_MakeKeys(arElems[i]->GetText(), mapUsed));
      mapUsed.SetAt(pKeyTip->GetKeys(), pKeyTip);
    }
  }
  for (INT_PTR i = 0; i < m_arKeyTips.GetSize(); i++) m_arKeyTips[i]->Show();
  m_nKeyTipsLevel = nLevel;
  m_strKeyTipPrefix.Empty();
}

BOOL CMFCRibbonBar::ShowKeyTips() {
  _ShowKeyTips(0);
  return m_nKeyTipsLevel >= 0;
}

void CMFCRibbonBar::HideKeyTips() {
  for (INT_PTR i = 0; i < m_arKeyTips.GetSize(); i++) delete m_arKeyTips[i];
  m_arKeyTips.RemoveAll();
  m_nKeyTipsLevel = -1;
  m_strKeyTipPrefix.Empty();
}

void CMFCRibbonBar::_OnKeyTip(CMFCRibbonKeyTip* pKeyTip) {
  CMFCRibbonBaseElement* pElem = pKeyTip->GetElement();
  int nLevel = m_nKeyTipsLevel;
  HideKeyTips();
  if (pElem == NULL || pElem->IsDisabled()) return;
  // The element's own handling first.
  if (pElem->OnKey(pKeyTip->IsMenuKey())) return;
  CMFCRibbonTab* pTab = DYNAMIC_DOWNCAST(CMFCRibbonTab, pElem);
  if (pTab != NULL && pTab->GetParentCategory() != NULL) {
    // A tab: its category, and the key tips of its commands.
    if (m_bMinimized) {
      SetActiveCategory(pTab->GetParentCategory());
      _PopupCategory(pTab->GetParentCategory());
      return;
    }
    SetActiveCategory(pTab->GetParentCategory());
    UpdateWindow();
    _ShowKeyTips(1);
    return;
  }
  CMFCRibbonDefaultPanelButton* pDefault = DYNAMIC_DOWNCAST(CMFCRibbonDefaultPanelButton, pElem);
  if (pDefault != NULL && pDefault->m_pPanel != NULL) {
    _PopupPanel(pDefault->m_pPanel);
    return;
  }
  // Else a click in its middle: a command runs, a menu or gallery opens.
  (void)nLevel;
  CWnd* pHost = pElem->GetParentWnd();
  CPoint point = pElem->GetRect().CenterPoint();
  CMFCRibbonBaseElement* pPressed = NULL;
  _AfxRibbonTracker::Press(pHost != NULL ? pHost : this, pPressed, pElem, point);
  _AfxRibbonTracker::Release(pHost != NULL ? pHost : this, pPressed, point);
}

BOOL CMFCRibbonBar::TranslateChar(UINT nChar) {
  if (m_nKeyTipsLevel < 0) return FALSE;
  CString strChar((TCHAR)nChar);
  strChar.MakeUpper();
  CString strPrefix = m_strKeyTipPrefix + strChar;
  // The key tips that the keys so far can still choose.
  CMFCRibbonKeyTip* pExact = NULL;
  int nMatches = 0;
  for (INT_PTR i = 0; i < m_arKeyTips.GetSize(); i++) {
    const CString& strKeys = m_arKeyTips[i]->GetKeys();
    if (strKeys.Left(strPrefix.GetLength()).CompareNoCase(strPrefix) != 0) continue;
    nMatches++;
    if (strKeys.GetLength() == strPrefix.GetLength()) pExact = m_arKeyTips[i];
  }
  if (nMatches == 0) {
    ::MessageBeep((UINT)-1);
    return TRUE;
  }
  if (pExact != NULL && nMatches == 1) {
    _OnKeyTip(pExact);
    return TRUE;
  }
  // More keys to come: only the key tips that still match show.
  m_strKeyTipPrefix = strPrefix;
  for (INT_PTR i = 0; i < m_arKeyTips.GetSize(); i++) {
    BOOL bMatch = m_arKeyTips[i]->GetKeys().Left(strPrefix.GetLength()).CompareNoCase(strPrefix) == 0;
    if (bMatch)
      m_arKeyTips[i]->Show();
    else
      m_arKeyTips[i]->Hide();
  }
  return TRUE;
}

BOOL CMFCRibbonBar::OnSysKeyDown(CFrameWnd*, WPARAM wParam, LPARAM lParam) {
  // Alt alone, pressed now (not held down), can show the key tips.
  if (wParam == VK_MENU || wParam == VK_F10) {
    if (!(lParam & 0x40000000)) m_bAltDown = TRUE;
    return wParam == VK_F10;
  }
  m_bAltDown = FALSE;
  return FALSE;
}

BOOL CMFCRibbonBar::OnSysKeyUp(CFrameWnd*, WPARAM wParam, LPARAM) {
  if ((wParam != VK_MENU && wParam != VK_F10) || !m_bAltDown) return FALSE;
  m_bAltDown = FALSE;
  if (m_nKeyTipsLevel >= 0)
    HideKeyTips();
  else
    ShowKeyTips();
  return TRUE;
}

BOOL CMFCRibbonBar::_ProcessKeyTips(MSG* pMsg) {
  if (!m_bKeyTips || m_hWnd == NULL) return FALSE;
  switch (pMsg->message) {
    case WM_SYSKEYDOWN:
      if (OnSysKeyDown(NULL, pMsg->wParam, pMsg->lParam)) return TRUE;
      // Alt with a key of a key tip: as the key alone.
      if (m_nKeyTipsLevel >= 0 && pMsg->wParam != VK_MENU) return TranslateChar((UINT)::MapVirtualKey((UINT)pMsg->wParam, 2));
      break;
    case WM_SYSKEYUP:
      return OnSysKeyUp(NULL, pMsg->wParam, pMsg->lParam);
    case WM_KEYDOWN:
      if (pMsg->wParam == VK_F10 && !(pMsg->lParam & 0x40000000)) {
        m_bAltDown = TRUE;
        return TRUE;
      }
      m_bAltDown = FALSE;
      if (m_nKeyTipsLevel < 0) return FALSE;
      if (pMsg->wParam == VK_ESCAPE) {
        // Back a level, then away.
        if (m_nKeyTipsLevel > 0)
          _ShowKeyTips(m_nKeyTipsLevel - 1);
        else
          HideKeyTips();
        return TRUE;
      }
      if ((pMsg->wParam >= '0' && pMsg->wParam <= '9') || (pMsg->wParam >= 'A' && pMsg->wParam <= 'Z'))
        return TranslateChar((UINT)pMsg->wParam);
      if (pMsg->wParam == VK_SHIFT || pMsg->wParam == VK_CONTROL) return FALSE;
      HideKeyTips();
      return FALSE;
    case WM_KEYUP:
      if (pMsg->wParam == VK_F10 && m_bAltDown) return OnSysKeyUp(NULL, VK_F10, pMsg->lParam);
      break;
    case WM_CHAR:
    case WM_SYSCHAR:
      // The key's character: the key tips took its key already.
      return m_nKeyTipsLevel >= 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_NCLBUTTONDOWN:
    case WM_NCRBUTTONDOWN:
      m_bAltDown = FALSE;
      HideKeyTips();
      break;
  }
  return FALSE;
}
