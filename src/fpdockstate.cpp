// fpdockstate.cpp - CDockingManager::SaveState and LoadState: the layout
// of a frame's panes in the registry, so that a program shows its panes
// where the user left them.
//
// The layout is one binary value. For each pane with an ID it holds the
// pane's place: docked (side, row and size, in the docking order),
// floating (the mini frame's rectangle) or auto-hidden (the side), and
// whether it shows. A tab of a tabbed pane stays where it is. A pane
// that floats in the frame of another pane (a CMultiPaneFrameWnd) keeps
// the ID of the first pane of that frame and its side of it. A docked
// pane keeps its share of its row.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxdockingmanager.h>
#include <afxdockablepane.h>
#include <afxpaneframewnd.h>
#include <afxmultipaneframewnd.h>
#include <afxautohidebar.h>
#include <afxsettingsstore.h>
#include <afxwinappex.h>

namespace {

// What the layout says of one pane.
enum { kPlaceDocked = 0, kPlaceFloating = 1, kPlaceAutoHide = 2 };
const DWORD kStateMagic = 0x4B434F44;  // "DOCK"
const WORD kStateVersion = 2;  // 2: the shared frame and the row share

struct PaneState {
  UINT nID;
  int nPlace;
  DWORD dwAlign;
  BOOL bSameRow;
  CSize sizeDock;
  CRect rectFloat;
  BOOL bVisible;
  UINT nHostID;   // the first pane of the shared floating frame, or 0
  int nRowWeight;  // the pane's share of its docked row (0: an equal share)
};

/// The dock bar ID of a side, for CDockingManager::DockPane.
UINT _AfxDockBarIDFromAlign(DWORD dwAlign) {
  switch (dwAlign & CBRS_ALIGN_ANY) {
    case CBRS_ALIGN_BOTTOM: return AFX_IDW_DOCKBAR_BOTTOM;
    case CBRS_ALIGN_LEFT: return AFX_IDW_DOCKBAR_LEFT;
    case CBRS_ALIGN_RIGHT: return AFX_IDW_DOCKBAR_RIGHT;
  }
  return AFX_IDW_DOCKBAR_TOP;
}

/// Writes one pane's state to the archive.
void _AfxStorePane(CArchive& ar, const PaneState& st) {
  ar << (DWORD)st.nID << (DWORD)st.nPlace << st.dwAlign << (DWORD)st.bSameRow << (LONG)st.sizeDock.cx
     << (LONG)st.sizeDock.cy << (LONG)st.rectFloat.left << (LONG)st.rectFloat.top << (LONG)st.rectFloat.right
     << (LONG)st.rectFloat.bottom << (DWORD)st.bVisible << (DWORD)st.nHostID << (LONG)st.nRowWeight;
}

/// Reads one pane's state from the archive.
/// @param wVersion the version of the layout (1 has no shared frame).
void _AfxLoadPane(CArchive& ar, PaneState& st, WORD wVersion) {
  DWORD nID, nPlace, bSameRow, bVisible;
  LONG cx, cy, l, t, r, b;
  ar >> nID >> nPlace >> st.dwAlign >> bSameRow >> cx >> cy >> l >> t >> r >> b >> bVisible;
  st.nID = (UINT)nID;
  st.nPlace = (int)nPlace;
  st.bSameRow = (BOOL)bSameRow;
  st.sizeDock = CSize((int)cx, (int)cy);
  st.rectFloat.SetRect((int)l, (int)t, (int)r, (int)b);
  st.bVisible = (BOOL)bVisible;
  st.nHostID = 0;
  st.nRowWeight = 0;
  if (wVersion >= 2) {
    DWORD nHostID;
    LONG nRowWeight;
    ar >> nHostID >> nRowWeight;
    st.nHostID = (UINT)nHostID;
    st.nRowWeight = (int)nRowWeight;
  }
}

}  // namespace

CString CDockingManager::_StateKey(LPCTSTR lpszProfileName, UINT uiID) const {
  if (uiID == (UINT)-1)
    uiID = m_pParentWnd != NULL && m_pParentWnd->GetSafeHwnd() != NULL ? (UINT)m_pParentWnd->GetDlgCtrlID() : 0;
  CString strID;
  strID.Format(_T("DockingManager-%u"), uiID);
  return _AfxStatePath(lpszProfileName, strID);
}

BOOL CDockingManager::SaveState(LPCTSTR lpszProfileName, UINT uiID) {
  CArray<PaneState, PaneState&> arStates;
  // The docked panes first, in their order; then those that float or hide.
  for (POSITION pos = m_lstDocked.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)m_lstDocked.GetNext(pos);
    if (pBar->GetSafeHwnd() == NULL || pBar->GetDlgCtrlID() == 0) continue;
    CDockablePane* pDockable = DYNAMIC_DOWNCAST(CDockablePane, pBar);
    PaneState st = {(UINT)pBar->GetDlgCtrlID(), kPlaceDocked, pBar->GetCurrentAlignment(), pBar->m_bSameRowAsPrev,
                    pBar->m_sizeDock, CRect(0, 0, 0, 0), pBar->IsVisible(), 0,
                    pDockable != NULL ? pDockable->m_nRowWeight : 0};
    arStates.Add(st);
  }
  for (POSITION pos = m_lstPanes.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)m_lstPanes.GetNext(pos);
    if (pBar->GetSafeHwnd() == NULL || pBar->GetDlgCtrlID() == 0 || m_lstDocked.Find(pBar) != NULL) continue;
    CDockablePane* pDockable = DYNAMIC_DOWNCAST(CDockablePane, pBar);
    PaneState st = {(UINT)pBar->GetDlgCtrlID(), kPlaceFloating, 0, FALSE, pBar->m_sizeDock, CRect(0, 0, 0, 0),
                    pBar->IsVisible(), 0, 0};
    if (pDockable != NULL && pDockable->m_pAutoHideBar != NULL) {
      st.nPlace = kPlaceAutoHide;
      st.dwAlign = pDockable->m_pAutoHideBar->GetCurrentAlignment();
      st.bVisible = TRUE;
    } else if (pBar->m_pMiniFrame != NULL && pBar->m_pMiniFrame->GetSafeHwnd() != NULL) {
      pBar->m_pMiniFrame->GetWindowRect(st.rectFloat);
      st.bVisible = pBar->m_pMiniFrame->IsWindowVisible();
      // A later pane of a shared frame goes on the side of its first pane.
      CMultiPaneFrameWnd* pMulti = DYNAMIC_DOWNCAST(CMultiPaneFrameWnd, pBar->m_pMiniFrame);
      CObList lstPanes;
      if (pMulti != NULL) pMulti->GetPaneList(lstPanes);
      CBasePane* pFirst = lstPanes.IsEmpty() ? NULL : (CBasePane*)lstPanes.GetHead();
      if (pFirst != NULL && pFirst != pBar && pFirst->GetDlgCtrlID() != 0) {
        st.nHostID = (UINT)pFirst->GetDlgCtrlID();
        st.dwAlign = pMulti->IsHorizontalLayout() ? CBRS_ALIGN_RIGHT : CBRS_ALIGN_BOTTOM;
      }
    } else {
      continue;  // a tab, or not placed yet
    }
    arStates.Add(st);
  }

  CMemFile file;
  {
    CArchive ar(&file, CArchive::store);
    ar << kStateMagic << kStateVersion << (DWORD)arStates.GetSize();
    for (int i = 0; i < arStates.GetSize(); i++) _AfxStorePane(ar, arStates[i]);
  }
  UINT nBytes = (UINT)file.GetLength();
  BYTE* pData = file.Detach();
  CSettingsStoreSP sp;
  CSettingsStore& reg = sp.Create(FALSE, FALSE);
  BOOL bOK = reg.CreateKey(_StateKey(lpszProfileName, uiID)) && reg.Write(_T("PanesLayout"), pData, nBytes);
  free(pData);
  return bOK;
}

BOOL CDockingManager::LoadState(LPCTSTR lpszProfileName, UINT uiID) {
  if (m_bDisableRestoreDockState) return FALSE;
  CSettingsStoreSP sp;
  CSettingsStore& reg = sp.Create(FALSE, TRUE);
  LPBYTE pData = NULL;
  UINT nBytes = 0;
  if (!reg.Open(_StateKey(lpszProfileName, uiID)) || !reg.Read(_T("PanesLayout"), &pData, &nBytes)) return FALSE;

  CArray<PaneState, PaneState&> arStates;
  BOOL bOK = FALSE;
  try {
    CMemFile file(pData, nBytes);
    CArchive ar(&file, CArchive::load);
    DWORD dwMagic = 0, nCount = 0;
    WORD wVersion = 0;
    ar >> dwMagic >> wVersion >> nCount;
    if (dwMagic == kStateMagic && wVersion >= 1 && wVersion <= kStateVersion && nCount < 4096) {
      arStates.SetSize((INT_PTR)nCount);
      for (DWORD i = 0; i < nCount; i++) _AfxLoadPane(ar, arStates[(INT_PTR)i], wVersion);
      bOK = TRUE;
    }
  } catch (CException* e) {
    e->Delete();
    bOK = FALSE;
  }
  delete[] pData;
  if (!bOK) return FALSE;

  // Each pane goes to its place: the docked ones in the saved order, so
  // that their rows come back; a pane that the program no longer has is
  // passed over, and a new one stays where the program put it.
  m_bRestoringDockState = TRUE;
  BOOL bOldLock = m_bDisableRecalcLayout;
  m_bDisableRecalcLayout = TRUE;
  for (int i = 0; i < arStates.GetSize(); i++) {
    const PaneState& st = arStates[i];
    CBasePane* pBar = FindPaneByID(st.nID);
    if (pBar == NULL || pBar->m_pTabbedParent != NULL) continue;
    CDockablePane* pDockable = DYNAMIC_DOWNCAST(CDockablePane, pBar);
    switch (st.nPlace) {
      case kPlaceDocked:
        _DockPane(pBar, _AfxDockBarIDFromAlign(st.dwAlign), FALSE);
        pBar->m_bSameRowAsPrev = st.bSameRow;
        if (pBar->IsResizable() && st.sizeDock.cx > 0 && st.sizeDock.cy > 0) pBar->m_sizeDock = st.sizeDock;
        if (pDockable != NULL) pDockable->m_nRowWeight = st.nRowWeight;
        pBar->ShowWindow(st.bVisible ? SW_SHOWNOACTIVATE : SW_HIDE);
        break;
      case kPlaceFloating: {
        CPane* pPane = DYNAMIC_DOWNCAST(CPane, pBar);
        if (pPane == NULL) break;
        if (pDockable != NULL && pDockable->m_pAutoHideBar != NULL) _DockPane(pBar, 0, FALSE);
        if (pBar->IsResizable() && st.sizeDock.cx > 0 && st.sizeDock.cy > 0) pBar->m_sizeDock = st.sizeDock;
        pPane->FloatPane(st.rectFloat, DM_UNKNOWN, st.bVisible != FALSE);
        if (pBar->m_pMiniFrame != NULL) {
          pBar->m_pMiniFrame->SetWindowPos(NULL, st.rectFloat.left, st.rectFloat.top, st.rectFloat.Width(),
                                           st.rectFloat.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
          pBar->m_pMiniFrame->ShowWindow(st.bVisible ? SW_SHOWNOACTIVATE : SW_HIDE);
        }
        break;
      }
      case kPlaceAutoHide:
        if (pDockable == NULL) break;
        if (pDockable->m_pAutoHideBar == NULL) {
          if (!IsPaneDocked(pDockable)) _DockPane(pDockable, _AfxDockBarIDFromAlign(st.dwAlign), FALSE);
          pDockable->SetAutoHideMode(TRUE, st.dwAlign & CBRS_ALIGN_ANY);
        }
        break;
    }
  }
  // A pane of a shared floating frame joins the frame of its first pane,
  // when that pane floats now.
  for (int i = 0; i < arStates.GetSize(); i++) {
    const PaneState& st = arStates[i];
    CDockablePane* pPane = DYNAMIC_DOWNCAST(CDockablePane, FindPaneByID(st.nID));
    CDockablePane* pHost = DYNAMIC_DOWNCAST(CDockablePane, st.nHostID != 0 ? FindPaneByID(st.nHostID) : NULL);
    if (st.nPlace != kPlaceFloating || pPane == NULL || pHost == NULL || pHost == pPane || !pHost->IsFloating())
      continue;
    if (pPane->DockToWindow(pHost, st.dwAlign) && !st.bVisible) pPane->ShowPane(FALSE, FALSE, FALSE);
  }
  // The first docked pane of a side cannot be beside the pane before it.
  DWORD dwPrevAlign = 0;
  for (POSITION pos = m_lstDocked.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)m_lstDocked.GetNext(pos);
    if (pBar->GetCurrentAlignment() != dwPrevAlign) pBar->m_bSameRowAsPrev = FALSE;
    dwPrevAlign = pBar->GetCurrentAlignment();
  }
  m_bDisableRecalcLayout = bOldLock;
  m_bRestoringDockState = FALSE;
  _RecalcFrame();
  return TRUE;
}
