// fpdocksite.cpp - CDockSite and CDockingPanesRow: the rows of docked
// panes on each side of a frame, as the docking manager lays them out.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxdockingmanager.h>
#include <afxdocksite.h>
#include <afxpane.h>

IMPLEMENT_DYNAMIC(CDockingPanesRow, CObject)
IMPLEMENT_DYNAMIC(CDockSite, CObject)

namespace {

// The dock site index of a side: left, top, right, bottom.
int _AfxSideIndex(DWORD dwAlignment) {
  switch (dwAlignment & CBRS_ALIGN_ANY) {
    case CBRS_ALIGN_LEFT: return 0;
    case CBRS_ALIGN_TOP: return 1;
    case CBRS_ALIGN_RIGHT: return 2;
    case CBRS_ALIGN_BOTTOM: return 3;
  }
  return -1;
}

/// @return TRUE when a pane's window exists and shows.
BOOL _AfxPaneShows(const CBasePane* pBar) {
  return pBar->GetSafeHwnd() != NULL && (pBar->GetStyle() & WS_VISIBLE) != 0;
}

/// @return the visible pane of a list at a screen point, or NULL.
CBasePane* _AfxPaneAt(const CObList& lst, CPoint pt) {
  for (POSITION pos = lst.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)lst.GetNext(pos);
    if (!_AfxPaneShows(pBar)) continue;
    CRect rect;
    pBar->GetWindowRect(rect);
    if (rect.PtInRect(pt)) return pBar;
  }
  return NULL;
}

}  // namespace

// ---------------------------------------------------------------------
// CDockingPanesRow

CDockingPanesRow::CDockingPanesRow(CDockSite* pParentDockBar, int nOffset, int nHeight)
    : m_pParentDockBar(pParentDockBar),
      m_dwRowAlignment(pParentDockBar != NULL ? pParentDockBar->GetCurrentAlignment() : CBRS_ALIGN_TOP),
      m_nRowOffset(nOffset), m_nRowHeight(nHeight), m_rect(0, 0, 0, 0) {}

BOOL CDockingPanesRow::IsVisible() const {
  for (POSITION pos = m_lstControlBars.GetHeadPosition(); pos != NULL;)
    if (_AfxPaneShows((CBasePane*)m_lstControlBars.GetNext(pos))) return TRUE;
  return FALSE;
}

void CDockingPanesRow::GetClientRect(CRect& rect) const {
  rect = m_rect;
  CDockingManager* pManager = m_pParentDockBar != NULL ? m_pParentDockBar->GetDockingManager() : NULL;
  CFrameWnd* pFrame = pManager != NULL ? pManager->GetDockSiteFrameWnd() : NULL;
  if (pFrame != NULL && pFrame->GetSafeHwnd() != NULL) pFrame->ScreenToClient(rect);
}

CBasePane* CDockingPanesRow::PaneFromPoint(CPoint pt) const { return _AfxPaneAt(m_lstControlBars, pt); }

// ---------------------------------------------------------------------
// CDockSite

CDockSite::CDockSite(CDockingManager* pManager, DWORD dwAlignment)
    : m_pManager(pManager), m_dwAlignment(dwAlignment & CBRS_ALIGN_ANY) {}

CDockSite::~CDockSite() { RemoveAllRows(); }

void CDockSite::RemoveAllRows() {
  while (!m_lstDockBarRows.IsEmpty()) delete (CDockingPanesRow*)m_lstDockBarRows.RemoveHead();
  m_lstControlBars.RemoveAll();
}

CDockingPanesRow* CDockSite::AddRow(const CObList& lstBars) {
  CDockingPanesRow* pRow = new CDockingPanesRow(this, 0, 0);
  pRow->m_lstControlBars.AddTail((CObList*)&lstBars);
  m_lstControlBars.AddTail((CObList*)&lstBars);
  m_lstDockBarRows.AddTail(pRow);

  // The row's place: the visible panes' rectangle, measured from the
  // frame's edge on this side.
  CRect rectRow(0, 0, 0, 0);
  for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)lstBars.GetNext(pos);
    if (!_AfxPaneShows(pBar)) continue;
    CRect rect;
    pBar->GetWindowRect(rect);
    rectRow.UnionRect(rectRow, rect);
  }
  pRow->m_rect = rectRow;
  CFrameWnd* pFrame = m_pManager != NULL ? m_pManager->GetDockSiteFrameWnd() : NULL;
  if (rectRow.IsRectEmpty() || pFrame == NULL || pFrame->GetSafeHwnd() == NULL) return pRow;
  CRect rectClient;
  pFrame->GetClientRect(rectClient);
  pFrame->ClientToScreen(rectClient);
  switch (m_dwAlignment) {
    case CBRS_ALIGN_LEFT: pRow->m_nRowOffset = rectRow.left - rectClient.left; break;
    case CBRS_ALIGN_TOP: pRow->m_nRowOffset = rectRow.top - rectClient.top; break;
    case CBRS_ALIGN_RIGHT: pRow->m_nRowOffset = rectClient.right - rectRow.right; break;
    default: pRow->m_nRowOffset = rectClient.bottom - rectRow.bottom; break;
  }
  pRow->m_nRowHeight = IsHorizontal() ? rectRow.Height() : rectRow.Width();
  return pRow;
}

int CDockSite::FindRowIndex(CDockingPanesRow* pRow) const {
  int i = 0;
  for (POSITION pos = m_lstDockBarRows.GetHeadPosition(); pos != NULL; i++)
    if (m_lstDockBarRows.GetNext(pos) == pRow) return i;
  return -1;
}

BOOL CDockSite::IsLastRow(CDockingPanesRow* pRow) const {
  return pRow != NULL && !m_lstDockBarRows.IsEmpty() && m_lstDockBarRows.GetTail() == pRow;
}

CDockingPanesRow* CDockSite::FindRow(const CBasePane* pBar) const {
  for (POSITION pos = m_lstDockBarRows.GetHeadPosition(); pos != NULL;) {
    CDockingPanesRow* pRow = (CDockingPanesRow*)m_lstDockBarRows.GetNext(pos);
    if (pRow->GetPaneList().Find((CObject*)pBar) != NULL) return pRow;
  }
  return NULL;
}

CBasePane* CDockSite::PaneFromPoint(CPoint pt) const { return _AfxPaneAt(m_lstControlBars, pt); }

void CDockSite::GetWindowRect(CRect& rect) const {
  rect.SetRectEmpty();
  for (POSITION pos = m_lstDockBarRows.GetHeadPosition(); pos != NULL;) {
    CRect rectRow;
    ((CDockingPanesRow*)m_lstDockBarRows.GetNext(pos))->GetWindowRect(rectRow);
    rect.UnionRect(rect, rectRow);
  }
}

BOOL CDockSite::IsVisible() const {
  for (POSITION pos = m_lstDockBarRows.GetHeadPosition(); pos != NULL;)
    if (((CDockingPanesRow*)m_lstDockBarRows.GetNext(pos))->IsVisible()) return TRUE;
  return FALSE;
}

// ---------------------------------------------------------------------
// CDockingManager: the dock sites

void CDockingManager::_UpdateDockSites() {
  static const DWORD kSides[4] = {CBRS_ALIGN_LEFT, CBRS_ALIGN_TOP, CBRS_ALIGN_RIGHT, CBRS_ALIGN_BOTTOM};
  for (int i = 0; i < 4; i++) {
    if (m_pDockSites[i] == NULL) m_pDockSites[i] = new CDockSite(this, kSides[i]);
    m_pDockSites[i]->RemoveAllRows();
  }
  // m_lstDocked holds the rows outermost first: a pane that is not
  // beside the pane before it starts a row.
  POSITION pos = m_lstDocked.GetHeadPosition();
  while (pos != NULL) {
    CBasePane* pHead = (CBasePane*)m_lstDocked.GetNext(pos);
    CObList lstRow;
    lstRow.AddTail(pHead);
    while (pos != NULL && ((CBasePane*)m_lstDocked.GetAt(pos))->m_bSameRowAsPrev)
      lstRow.AddTail(m_lstDocked.GetNext(pos));
    int nSide = _AfxSideIndex(pHead->GetCurrentAlignment());
    if (nSide >= 0) m_pDockSites[nSide]->AddRow(lstRow);
  }
}

CDockSite* CDockingManager::FindDockSite(DWORD dwAlignment, BOOL) const {
  int nSide = _AfxSideIndex(dwAlignment);
  return nSide >= 0 ? m_pDockSites[nSide] : NULL;
}

void CDockingManager::GetDockSiteList(CObList& lstDockSites) const {
  lstDockSites.RemoveAll();
  for (int i = 0; i < 4; i++)
    if (m_pDockSites[i] != NULL) lstDockSites.AddTail(m_pDockSites[i]);
}

CDockingPanesRow* CDockingManager::FindPaneRow(const CBasePane* pBar) const {
  CDockSite* pSite = pBar != NULL ? FindDockSite(pBar->GetCurrentAlignment()) : NULL;
  return pSite != NULL ? pSite->FindRow(pBar) : NULL;
}

// ---------------------------------------------------------------------
// CBasePane and CPane: their dock site and row

CDockSite* CBasePane::GetParentDockSite() const {
  CDockingManager* pManager = GetDockingManager();
  return pManager != NULL && pManager->IsPaneDocked(this) ? pManager->FindDockSite(GetCurrentAlignment()) : NULL;
}

CDockingPanesRow* CPane::GetPaneRow() const {
  CDockingManager* pManager = GetDockingManager();
  return pManager != NULL ? pManager->FindPaneRow(this) : NULL;
}
