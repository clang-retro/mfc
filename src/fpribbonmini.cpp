// fpribbonmini.cpp - CMFCRibbonMiniToolBar: copies of ribbon elements in
// a small floating window.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#include "afximpl.h"
#include <afxribbonminitoolbar.h>
#include <afxribbonedit.h>
#include <afxvisualmanager.h>
#include "afxribbonimpl.h"

IMPLEMENT_DYNCREATE(CMFCRibbonMiniToolBar, CWnd)

CMFCRibbonMiniToolBar* CMFCRibbonMiniToolBar::m_pCurrObj = NULL;
int CMFCRibbonMiniToolBar::m_nFadeDistance = 24;
int CMFCRibbonMiniToolBar::m_nCloseDistance = 160;

BEGIN_MESSAGE_MAP(CMFCRibbonMiniToolBar, CWnd)
ON_WM_PAINT()
ON_WM_ERASEBKGND()
ON_WM_MOUSEMOVE()
ON_WM_LBUTTONDOWN()
ON_WM_LBUTTONUP()
ON_WM_MOUSEACTIVATE()
ON_WM_DESTROY()
END_MESSAGE_MAP()

// The room round the elements.
static const int kMiniMargin = 3;

CMFCRibbonMiniToolBar::CMFCRibbonMiniToolBar()
    : m_pRibbonBar(NULL), m_pHot(NULL), m_pPressed(NULL), m_bContextMenuMode(FALSE), m_nOpacity(255),
      m_ptClickInMenu(-1, -1), m_hHook(NULL) {}

CMFCRibbonMiniToolBar::~CMFCRibbonMiniToolBar() { RemoveAll(); }

void CMFCRibbonMiniToolBar::RemoveAll() {
  for (INT_PTR i = 0; i < m_arElements.GetSize(); i++) delete m_arElements[i];
  m_arElements.RemoveAll();
  m_pHot = m_pPressed = NULL;
}

CMFCRibbonBaseElement* CMFCRibbonMiniToolBar::GetElement(int nIndex) const {
  return nIndex >= 0 && nIndex < m_arElements.GetSize() ? m_arElements[nIndex] : NULL;
}

void CMFCRibbonMiniToolBar::SetCommands(CMFCRibbonBar* pRibbonBar, const CList<UINT, UINT>& lstCommands) {
  RemoveAll();
  m_pRibbonBar = pRibbonBar;
  if (pRibbonBar == NULL) return;
  for (POSITION pos = lstCommands.GetHeadPosition(); pos != NULL;) {
    UINT uiCmd = lstCommands.GetNext(pos);
    CMFCRibbonBaseElement* pElem = NULL;
    if (uiCmd == 0) {
      pElem = new CMFCRibbonSeparator(FALSE);
    } else {
      CMFCRibbonBaseElement* pSrc = pRibbonBar->FindByID(uiCmd, FALSE, TRUE);
      if (pSrc == NULL) continue;
      pElem = (CMFCRibbonBaseElement*)pSrc->GetRuntimeClass()->CreateObject();
      if (pElem == NULL) continue;
      pElem->CopyFrom(*pSrc);
      pElem->m_pOriginal = pSrc;
      pElem->m_bIsLargeMode = FALSE;
      // Buttons show only their pictures; boxes keep their fields.
      pElem->m_bIsCompactMode = !pElem->IsKindOf(RUNTIME_CLASS(CMFCRibbonEdit));
    }
    m_arElements.Add(pElem);
  }
}

CSize CMFCRibbonMiniToolBar::CalcLayout() {
  CClientDC dc(this);
  CFont* pOld = dc.SelectObject(CMFCRibbonBar::_GetFont());
  int nRow = _AfxRibbonRow();
  int x = kMiniMargin;
  for (INT_PTR i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* pElem = m_arElements[i];
    pElem->_SetHost(this);
    CSize size = pElem->IsCompactMode() ? pElem->GetCompactSize(&dc) : pElem->GetRegularSize(&dc);
    pElem->SetRect(CRect(x, kMiniMargin, x + size.cx, kMiniMargin + nRow));
    pElem->OnAfterChangeRect(&dc);
    x += size.cx + 1;
  }
  dc.SelectObject(pOld);
  return CSize(x + kMiniMargin + 2, nRow + 2 * kMiniMargin + 2);
}

BOOL CMFCRibbonMiniToolBar::CreatePopup(int x, int y) {
  if (m_arElements.IsEmpty()) return FALSE;
  if (m_pCurrObj != NULL && m_pCurrObj != this) m_pCurrObj->DestroyWindow();
  LPCTSTR lpszClass = AfxRegisterWndClass(CS_DROPSHADOW | CS_SAVEBITS, ::LoadCursor(NULL, IDC_ARROW));
  if (!CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED, lpszClass, NULL, WS_POPUP | WS_BORDER,
                CRect(x, y, x + 1, y + 1), m_pRibbonBar, 0))
    return FALSE;
  CSize size = CalcLayout();
  // Above the point, on the screen.
  CRect rectWork;
  ::SystemParametersInfo(SPI_GETWORKAREA, 0, &rectWork, 0);
  CPoint pt(x, y - size.cy - 4);
  if (pt.x + size.cx > rectWork.right) pt.x = rectWork.right - size.cx;
  if (pt.x < rectWork.left) pt.x = rectWork.left;
  if (pt.y < rectWork.top) pt.y = y + 20;
  SetWindowPos(&CWnd::wndTopMost, pt.x, pt.y, size.cx, size.cy, SWP_NOACTIVATE);
  m_nOpacity = 255;
  ::SetLayeredWindowAttributes(m_hWnd, 0, m_nOpacity, LWA_ALPHA);
  for (INT_PTR i = 0; i < m_arElements.GetSize(); i++) m_arElements[i]->OnShow(TRUE);
  ShowWindow(SW_SHOWNOACTIVATE);
  UpdateWindow();
  m_pCurrObj = this;
  return TRUE;
}

BOOL CMFCRibbonMiniToolBar::Show(int x, int y) {
  m_bContextMenuMode = FALSE;
  if (!CreatePopup(x, y)) return FALSE;
  m_hHook = ::SetWindowsHookEx(WH_GETMESSAGE, GetMessageHook, NULL, ::GetCurrentThreadId());
  // It starts faint: the mouse is at the point, below the toolbar.
  CPoint ptCursor;
  ::GetCursorPos(&ptCursor);
  UpdateOpacity(ptCursor);
  return TRUE;
}

BOOL CMFCRibbonMiniToolBar::ShowWithContextMenu(int x, int y, UINT uiMenuResID, CWnd* pWndOwner) {
  CMenu menu;
  if (!menu.LoadMenu(uiMenuResID) || menu.GetSubMenu(0) == NULL) return FALSE;
  m_bContextMenuMode = TRUE;
  if (!CreatePopup(x, y)) return FALSE;
  HWND hWnd = m_hWnd;
  m_ptClickInMenu = CPoint(-1, -1);
  m_hHook = ::SetWindowsHookEx(WH_MSGFILTER, MsgFilterHook, NULL, ::GetCurrentThreadId());
  CWnd* pOwner = pWndOwner != NULL ? pWndOwner : AfxGetMainWnd();
  UINT nCmd = (UINT)menu.GetSubMenu(0)->TrackPopupMenu(TPM_LEFTALIGN | TPM_RETURNCMD | TPM_LEFTBUTTON, x, y, pOwner);
  if (m_hHook != NULL) ::UnhookWindowsHookEx(m_hHook);
  m_hHook = NULL;
  if (!::IsWindow(hWnd)) return TRUE;
  if (nCmd != 0 && pOwner != NULL) pOwner->PostMessage(WM_COMMAND, nCmd);
  // A click on the toolbar ended the menu: the element under it runs.
  if (nCmd == 0 && m_ptClickInMenu.x >= 0) {
    CPoint point = m_ptClickInMenu;
    ScreenToClient(&point);
    CMFCRibbonBaseElement* pHit = HitTest(point);
    if (pHit != NULL && !pHit->IsDisabled()) {
      _AfxRibbonTracker::Press(this, m_pPressed, pHit, point);
      _AfxRibbonTracker::Release(this, m_pPressed, point);
    }
  }
  if (::IsWindow(hWnd)) DestroyWindow();
  return TRUE;
}

LRESULT CALLBACK CMFCRibbonMiniToolBar::MsgFilterHook(int nCode, WPARAM wParam, LPARAM lParam) {
  CMFCRibbonMiniToolBar* pBar = m_pCurrObj;
  MSG* pMsg = (MSG*)lParam;
  if (nCode == MSGF_MENU && pBar != NULL && pMsg != NULL && pMsg->message == WM_LBUTTONDOWN) {
    CPoint pt;
    ::GetCursorPos(&pt);
    CRect rect;
    pBar->GetWindowRect(rect);
    if (rect.PtInRect(pt)) {
      pBar->m_ptClickInMenu = pt;
      ::EndMenu();
      return TRUE;
    }
  }
  return ::CallNextHookEx(NULL, nCode, wParam, lParam);
}

LRESULT CALLBACK CMFCRibbonMiniToolBar::GetMessageHook(int nCode, WPARAM wParam, LPARAM lParam) {
  CMFCRibbonMiniToolBar* pBar = m_pCurrObj;
  MSG* pMsg = (MSG*)lParam;
  if (nCode == HC_ACTION && wParam == PM_REMOVE && pBar != NULL && pMsg != NULL && pBar->m_hWnd != NULL) {
    BOOL bOnBar = pMsg->hwnd == pBar->m_hWnd || ::IsChild(pBar->m_hWnd, pMsg->hwnd);
    switch (pMsg->message) {
      case WM_MOUSEMOVE:
      case WM_NCMOUSEMOVE: {
        CPoint pt;
        ::GetCursorPos(&pt);
        pBar->UpdateOpacity(pt);
        break;
      }
      case WM_LBUTTONDOWN:
      case WM_RBUTTONDOWN:
      case WM_MBUTTONDOWN:
      case WM_NCLBUTTONDOWN:
      case WM_NCRBUTTONDOWN:
      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
        // A key in one of the toolbar's boxes stays there.
        if (!bOnBar) pBar->PostMessage(WM_CLOSE);
        break;
    }
  }
  return ::CallNextHookEx(NULL, nCode, wParam, lParam);
}

void CMFCRibbonMiniToolBar::UpdateOpacity(CPoint ptScreen) {
  if (m_hWnd == NULL || m_bContextMenuMode) return;
  CRect rect;
  GetWindowRect(rect);
  int dx = ptScreen.x < rect.left ? rect.left - ptScreen.x : (ptScreen.x >= rect.right ? ptScreen.x - rect.right + 1 : 0);
  int dy = ptScreen.y < rect.top ? rect.top - ptScreen.y : (ptScreen.y >= rect.bottom ? ptScreen.y - rect.bottom + 1 : 0);
  int nDistance = max(dx, dy);
  if (nDistance >= m_nCloseDistance) {
    PostMessage(WM_CLOSE);
    return;
  }
  // Full inside the fade distance, then less to a fifth at the close distance.
  BYTE nOpacity = 255;
  if (nDistance > m_nFadeDistance)
    nOpacity = (BYTE)(255 - (204 * (nDistance - m_nFadeDistance)) / max(1, m_nCloseDistance - m_nFadeDistance));
  if (nOpacity == m_nOpacity) return;
  m_nOpacity = nOpacity;
  ::SetLayeredWindowAttributes(m_hWnd, 0, m_nOpacity, LWA_ALPHA);
}

CMFCRibbonBaseElement* CMFCRibbonMiniToolBar::HitTest(CPoint point) const {
  for (INT_PTR i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* pHit = m_arElements[i]->HitTest(point);
    if (pHit != NULL && !pHit->IsSeparator()) return pHit;
  }
  return NULL;
}

void CMFCRibbonMiniToolBar::OnPaint() {
  CPaintDC dcPaint(this);
  CRect rect;
  GetClientRect(rect);
  CDC dc;
  dc.CreateCompatibleDC(&dcPaint);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&dcPaint, max(rect.Width(), 1), max(rect.Height(), 1));
  CBitmap* pOldBmp = dc.SelectObject(&bmp);
  CFont* pOldFont = dc.SelectObject(CMFCRibbonBar::_GetFont());
  dc.SetBkMode(TRANSPARENT);
  dc.FillSolidRect(rect, CMFCVisualManager::GetInstance()->GetRibbonCategoryColor());
  for (INT_PTR i = 0; i < m_arElements.GetSize(); i++) {
    CMFCRibbonBaseElement* pElem = m_arElements[i];
    // The original's state: the frame updates it.
    if (pElem->m_pOriginal != NULL) {
      pElem->m_bIsDisabled = pElem->m_pOriginal->IsDisabled();
      pElem->m_bIsChecked = pElem->m_pOriginal->IsChecked();
    }
    pElem->OnDraw(&dc);
  }
  dcPaint.BitBlt(0, 0, rect.Width(), rect.Height(), &dc, 0, 0, SRCCOPY);
  dc.SelectObject(pOldFont);
  dc.SelectObject(pOldBmp);
}

void CMFCRibbonMiniToolBar::OnMouseMove(UINT, CPoint point) {
  if (m_pPressed != NULL) {
    m_pPressed->OnMouseMove(point);
    return;
  }
  _AfxRibbonTracker::SetHot(this, m_pHot, HitTest(point));
  if (m_pHot != NULL) m_pHot->OnMouseMove(point);
}

void CMFCRibbonMiniToolBar::OnLButtonDown(UINT, CPoint point) {
  CMFCRibbonBaseElement* pHit = HitTest(point);
  if (pHit == NULL || pHit->IsDisabled()) return;
  _AfxRibbonTracker::Press(this, m_pPressed, pHit, point);
}

void CMFCRibbonMiniToolBar::OnLButtonUp(UINT, CPoint point) {
  HWND hWnd = m_hWnd;
  CMFCRibbonBaseElement* p = m_pPressed;
  _AfxRibbonTracker::Release(this, m_pPressed, point);
  // A command closes the toolbar; a box keeps it for its typing.
  if (p != NULL && ::IsWindow(hWnd) && !p->IsKindOf(RUNTIME_CLASS(CMFCRibbonEdit)) && p->GetRect().PtInRect(point))
    PostMessage(WM_CLOSE);
}

void CMFCRibbonMiniToolBar::OnDestroy() {
  if (m_hHook != NULL) ::UnhookWindowsHookEx(m_hHook);
  m_hHook = NULL;
  for (INT_PTR i = 0; i < m_arElements.GetSize(); i++) {
    m_arElements[i]->OnShow(FALSE);
    m_arElements[i]->_SetHost(NULL);
  }
  if (m_pCurrObj == this) m_pCurrObj = NULL;
  CWnd::OnDestroy();
}

void CMFCRibbonMiniToolBar::PostNcDestroy() { delete this; }
