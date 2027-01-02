// fpmultipane.cpp - CMultiPaneFrameWnd: a floating frame with several
// panes, laid out one after the other with dividers the mouse drags.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxdockingmanager.h>
#include <afxdockablepane.h>
#include <afxmultipaneframewnd.h>

IMPLEMENT_SERIAL(CMultiPaneFrameWnd, CPaneFrameWnd, VERSIONABLE_SCHEMA | 1)

int CMultiPaneFrameWnd::m_nDividerWidth = 4;

namespace {
const int kMinPaneSize = 24;  // the least a pane shrinks to by a divider
}

BEGIN_MESSAGE_MAP(CMultiPaneFrameWnd, CPaneFrameWnd)
  ON_WM_SIZE()
  ON_WM_MOVE()
  ON_WM_SETCURSOR()
  ON_WM_LBUTTONDOWN()
  ON_WM_MOUSEMOVE()
  ON_WM_LBUTTONUP()
  ON_WM_CANCELMODE()
END_MESSAGE_MAP()

CMultiPaneFrameWnd::CMultiPaneFrameWnd() : m_bHorzLayout(FALSE), m_nTrackDivider(-1), m_nTrackStart(0) {
  m_nTrackSize[0] = m_nTrackSize[1] = 0;
}

CMultiPaneFrameWnd::~CMultiPaneFrameWnd() {}

int CMultiPaneFrameWnd::_Find(const CBasePane* pWnd) const {
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++)
    if (m_arPanes[i] == pWnd) return (int)i;
  return -1;
}

void CMultiPaneFrameWnd::AddPane(CBasePane* pWnd) { AddPaneTo(pWnd, NULL, m_bHorzLayout ? CBRS_ALIGN_RIGHT : CBRS_ALIGN_BOTTOM); }

BOOL CMultiPaneFrameWnd::AddPaneTo(CBasePane* pWnd, CBasePane* pTarget, DWORD dwAlignment) {
  if (pWnd == NULL || _Find(pWnd) >= 0) return FALSE;
  int iTarget = pTarget != NULL ? _Find(pTarget) : (int)m_arPanes.GetSize() - 1;
  if (pTarget != NULL && iTarget < 0) return FALSE;
  if (m_arPanes.GetSize() == 1) m_bHorzLayout = (dwAlignment & (CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT)) != 0;
  BOOL bBefore = (dwAlignment & (CBRS_ALIGN_LEFT | CBRS_ALIGN_TOP)) != 0;
  int iAt = iTarget < 0 ? 0 : (bBefore ? iTarget : iTarget + 1);

  // The new pane's share: its own length, or the target's when it is new.
  CRect rect;
  pWnd->GetWindowRect(rect);
  int nSize = m_bHorzLayout ? rect.Width() : rect.Height();
  if (nSize <= 0 && pWnd->m_sizeDock.cx > 0) nSize = m_bHorzLayout ? pWnd->m_sizeDock.cx : pWnd->m_sizeDock.cy;
  if (nSize <= 0) nSize = 100;
  m_arPanes.InsertAt(iAt, pWnd);
  m_arSizes.InsertAt(iAt, nSize);
  pWnd->m_pMiniFrame = this;
  pWnd->SetParent(this);
  if (m_pPane == NULL || iAt == 0) m_pPane = pWnd;

  // A frame that gets a second pane grows to hold it.
  if (m_hWnd != NULL && m_arPanes.GetSize() > 1) {
    CRect rectFrame;
    GetWindowRect(rectFrame);
    if (m_bHorzLayout)
      rectFrame.right += nSize + m_nDividerWidth;
    else
      rectFrame.bottom += nSize + m_nDividerWidth;
    SetWindowPos(NULL, 0, 0, rectFrame.Width(), rectFrame.Height(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
  _UpdatePanes();
  OnPaneRecalcLayout();
  return TRUE;
}

void CMultiPaneFrameWnd::RemovePane(CBasePane* pWnd, BOOL bDestroy, BOOL bNoDelayedDestroy) {
  int i = _Find(pWnd);
  if (i < 0) return;
  if (m_arPanes.GetSize() == 1) {
    m_arPanes.RemoveAll();
    m_arSizes.RemoveAll();
    CPaneFrameWnd::RemovePane(pWnd, bDestroy, bNoDelayedDestroy);  // destroys this frame
    return;
  }
  CPane* pPane = DYNAMIC_DOWNCAST(CPane, pWnd);
  if (pPane != NULL) GetWindowRect(pPane->m_rectFloat);
  m_arPanes.RemoveAt(i);
  m_arSizes.RemoveAt(i);
  pWnd->m_pMiniFrame = NULL;
  m_pPane = (CBasePane*)m_arPanes[0];
  if (pWnd->GetSafeHwnd() != NULL) {
    if (bDestroy)
      pWnd->DestroyWindow();
    else
      pWnd->SetParent(m_pDockSite);
  }
  _UpdatePanes();
  OnPaneRecalcLayout();
  if (GetVisiblePaneCount() == 0) ShowWindow(SW_HIDE);
}

CWnd* CMultiPaneFrameWnd::GetFirstVisiblePane() const {
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) {
    CBasePane* p = (CBasePane*)m_arPanes[i];
    if (p->GetSafeHwnd() != NULL && (p->GetStyle() & WS_VISIBLE)) return p;
  }
  return NULL;
}

int CMultiPaneFrameWnd::GetVisiblePaneCount() const {
  int n = 0;
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) {
    CBasePane* p = (CBasePane*)m_arPanes[i];
    if (p->GetSafeHwnd() != NULL && (p->GetStyle() & WS_VISIBLE)) n++;
  }
  return n;
}

void CMultiPaneFrameWnd::GetPaneList(CObList& lstPanes) const {
  lstPanes.RemoveAll();
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) lstPanes.AddTail((CBasePane*)m_arPanes[i]);
}

void CMultiPaneFrameWnd::_UpdatePanes() {
  // Each pane's caption shows when the frame holds more than one.
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) {
    CDockablePane* pDockable = DYNAMIC_DOWNCAST(CDockablePane, (CBasePane*)m_arPanes[i]);
    if (pDockable != NULL && pDockable->GetSafeHwnd() != NULL) pDockable->_UpdateNonClient();
  }
  CWnd* pFirst = GetFirstVisiblePane();
  if (pFirst == NULL) pFirst = m_pPane;
  if (pFirst != NULL && m_hWnd != NULL) {
    CString strTitle;
    pFirst->GetWindowText(strTitle);
    SetWindowText(strTitle);
  }
}

void CMultiPaneFrameWnd::OnPaneRecalcLayout() {
  if (m_hWnd == NULL || m_arPanes.GetSize() == 0) return;
  if (m_arPanes.GetSize() == 1) {
    CPaneFrameWnd::OnPaneRecalcLayout();
    return;
  }
  CRect rectClient;
  GetClientRect(rectClient);
  // The visible panes share the length in proportion to their sizes.
  int nVisible = GetVisiblePaneCount();
  if (nVisible == 0) return;
  int nLength = (m_bHorzLayout ? rectClient.Width() : rectClient.Height()) - (nVisible - 1) * m_nDividerWidth;
  int nTotal = 0;
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++)
    if (((CBasePane*)m_arPanes[i])->GetStyle() & WS_VISIBLE) nTotal += m_arSizes[i];
  if (nTotal <= 0) nTotal = 1;
  int x = 0, nDone = 0, nLeft = nLength;
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) {
    CBasePane* p = (CBasePane*)m_arPanes[i];
    if (!(p->GetStyle() & WS_VISIBLE)) continue;
    nDone++;
    int cx = nDone == nVisible ? nLeft : (int)((LONGLONG)nLength * m_arSizes[i] / nTotal);
    if (cx < 0) cx = 0;
    if (m_bHorzLayout)
      p->SetWindowPos(NULL, x, 0, cx, rectClient.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
    else
      p->SetWindowPos(NULL, 0, x, rectClient.Width(), cx, SWP_NOZORDER | SWP_NOACTIVATE);
    m_arSizes[i] = cx;
    x += cx + m_nDividerWidth;
    nLeft -= cx;
  }
}

BOOL CMultiPaneFrameWnd::GetDividerRect(int nIndex, CRect& rect) const {
  rect.SetRectEmpty();
  CRect rectClient;
  GetClientRect(rectClient);
  int n = 0;
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) {
    CBasePane* p = (CBasePane*)m_arPanes[i];
    if (!(p->GetStyle() & WS_VISIBLE)) continue;
    if (n++ != nIndex) continue;
    if (n == GetVisiblePaneCount()) return FALSE;  // the last has none after it
    CRect r;
    p->GetWindowRect(r);
    ScreenToClient(r);
    if (m_bHorzLayout)
      rect.SetRect(r.right, rectClient.top, r.right + m_nDividerWidth, rectClient.bottom);
    else
      rect.SetRect(rectClient.left, r.bottom, rectClient.right, r.bottom + m_nDividerWidth);
    return TRUE;
  }
  return FALSE;
}

int CMultiPaneFrameWnd::_DividerAt(CPoint point) const {
  CRect rect;
  for (int i = 0; i < GetVisiblePaneCount() - 1; i++)
    if (GetDividerRect(i, rect) && rect.PtInRect(point)) return i;
  return -1;
}

BOOL CMultiPaneFrameWnd::DockPane(BOOL& bWasDocked) {
  bWasDocked = FALSE;
  CObList lstPanes;
  GetPaneList(lstPanes);
  if (lstPanes.IsEmpty()) return FALSE;
  // Docking removes each pane, and the last destroys this frame.
  CPane* pFirst = DYNAMIC_DOWNCAST(CPane, lstPanes.GetHead());
  if (pFirst == NULL || !pFirst->DockPaneStandard(bWasDocked)) return FALSE;
  _DockOthers(pFirst, lstPanes);
  return TRUE;
}

CBasePane* CMultiPaneFrameWnd::DockPanesAtDrop(CDockingManager* pManager, CPoint ptScreen) {
  CObList lstPanes;
  GetPaneList(lstPanes);
  if (lstPanes.IsEmpty()) return NULL;
  CBasePane* pFirst = (CBasePane*)lstPanes.GetHead();
  if (!pManager->DockPaneAtDrop(pFirst, ptScreen)) return NULL;
  _DockOthers(pFirst, lstPanes);
  return pFirst;
}

void CMultiPaneFrameWnd::_DockOthers(CBasePane* pFirst, const CObList& lstPanes) {
  // The frame's order and direction carry on where the first pane went;
  // a first pane that became a tab takes the others as tabs too.
  CDockablePane* pPrev = DYNAMIC_DOWNCAST(CDockablePane, pFirst);
  DWORD dwAlign = m_bHorzLayout ? CBRS_ALIGN_RIGHT : CBRS_ALIGN_BOTTOM;
  POSITION pos = lstPanes.GetHeadPosition();
  lstPanes.GetNext(pos);
  while (pos != NULL && pPrev != NULL) {
    CDockablePane* p = DYNAMIC_DOWNCAST(CDockablePane, lstPanes.GetNext(pos));
    if (p == NULL) continue;
    if (pPrev->IsTabbed())
      p->AttachToTabWnd(pPrev, DM_UNKNOWN);
    else
      p->DockToWindow(pPrev, dwAlign);
    pPrev = p;
  }
}

void CMultiPaneFrameWnd::OnShowPane(CBasePane*, BOOL) {
  OnPaneRecalcLayout();
  ShowWindow(GetVisiblePaneCount() > 0 ? SW_SHOWNOACTIVATE : SW_HIDE);
  _UpdatePanes();
}

void CMultiPaneFrameWnd::OnSize(UINT nType, int cx, int cy) {
  CWnd::OnSize(nType, cx, cy);
  OnPaneRecalcLayout();
}

void CMultiPaneFrameWnd::OnMove(int x, int y) {
  CWnd::OnMove(x, y);
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) {
    CPane* p = DYNAMIC_DOWNCAST(CPane, (CBasePane*)m_arPanes[i]);
    if (p != NULL) GetWindowRect(p->m_rectFloat);
  }
}

BOOL CMultiPaneFrameWnd::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message) {
  if (nHitTest == HTCLIENT && pWnd == this) {
    CPoint pt;
    ::GetCursorPos(&pt);
    ScreenToClient(&pt);
    if (m_nTrackDivider >= 0 || _DividerAt(pt) >= 0) {
      ::SetCursor(::LoadCursor(NULL, m_bHorzLayout ? IDC_SIZEWE : IDC_SIZENS));
      return TRUE;
    }
  }
  return CPaneFrameWnd::OnSetCursor(pWnd, nHitTest, message);
}

void CMultiPaneFrameWnd::OnLButtonDown(UINT nFlags, CPoint point) {
  int nDivider = _DividerAt(point);
  if (nDivider < 0) {
    CPaneFrameWnd::OnLButtonDown(nFlags, point);
    return;
  }
  // The two visible panes on each side of the divider.
  int n = 0;
  for (INT_PTR i = 0; i < m_arPanes.GetSize(); i++) {
    if (!(((CBasePane*)m_arPanes[i])->GetStyle() & WS_VISIBLE)) continue;
    if (n == nDivider) m_nTrackSize[0] = (int)i;
    if (n == nDivider + 1) m_nTrackSize[1] = (int)i;
    n++;
  }
  m_nTrackDivider = nDivider;
  m_nTrackStart = m_bHorzLayout ? point.x : point.y;
  SetCapture();
}

void CMultiPaneFrameWnd::OnMouseMove(UINT nFlags, CPoint point) {
  if (m_nTrackDivider < 0) {
    CPaneFrameWnd::OnMouseMove(nFlags, point);
    return;
  }
  int iA = m_nTrackSize[0], iB = m_nTrackSize[1];
  int nDelta = (m_bHorzLayout ? point.x : point.y) - m_nTrackStart;
  int nSum = m_arSizes[iA] + m_arSizes[iB];
  int nA = m_arSizes[iA] + nDelta;
  if (nA < kMinPaneSize) nA = kMinPaneSize;
  if (nA > nSum - kMinPaneSize) nA = nSum - kMinPaneSize;
  if (nA == m_arSizes[iA]) return;
  m_nTrackStart += nA - m_arSizes[iA];
  m_arSizes[iA] = nA;
  m_arSizes[iB] = nSum - nA;
  OnPaneRecalcLayout();
}

void CMultiPaneFrameWnd::OnLButtonUp(UINT nFlags, CPoint point) {
  if (m_nTrackDivider < 0) {
    CPaneFrameWnd::OnLButtonUp(nFlags, point);
    return;
  }
  m_nTrackDivider = -1;
  ReleaseCapture();
}

void CMultiPaneFrameWnd::OnCancelMode() {
  CPaneFrameWnd::OnCancelMode();
  if (m_nTrackDivider >= 0) {
    m_nTrackDivider = -1;
    ReleaseCapture();
  }
}
