// fppanecontainer.cpp - CPaneDivider, CPaneContainer and
// CPaneContainerManager: the dividers of the rows of docked panes, and
// the tree of nodes that holds each row.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxdockingmanager.h>
#include <afxdockablepane.h>
#include <afxpanedivider.h>
#include <afxpanecontainermanager.h>
#include <afxvisualmanager.h>

static const int kMinPaneLength = 24;  // the least a pane shrinks to along or across its row

/// @return a pane's length along its row (bHorz: a row at the top or
/// the bottom) and its depth across it, from its window.
static void _AfxPaneExtent(CBasePane* pBar, BOOL bHorz, int& nLength, int& nDepth) {
  CRect rect;
  pBar->GetWindowRect(rect);
  nLength = bHorz ? rect.Width() : rect.Height();
  nDepth = bHorz ? rect.Height() : rect.Width();
}

// ---------------------------------------------------------------------
// CPaneDivider

IMPLEMENT_DYNCREATE(CPaneDivider, CBasePane)

int CPaneDivider::m_nDefaultWidth = 4;
CRuntimeClass* CPaneDivider::m_pSliderRTC = NULL;

BEGIN_MESSAGE_MAP(CPaneDivider, CBasePane)
  ON_WM_PAINT()
  ON_WM_SETCURSOR()
  ON_WM_LBUTTONDOWN()
  ON_WM_MOUSEMOVE()
  ON_WM_LBUTTONUP()
  ON_WM_CANCELMODE()
END_MESSAGE_MAP()

CPaneDivider::CPaneDivider() { Init(); }

CPaneDivider::CPaneDivider(BOOL bDefaultSlider, CWnd* pParent) { Init(bDefaultSlider, pParent); }

CPaneDivider::~CPaneDivider() {}

void CPaneDivider::Init(BOOL bDefaultSlider, CWnd* pParent) {
  m_bDefault = bDefaultSlider;
  m_dwDividerStyle = SS_HORZ;
  m_nWidth = m_nDefaultWidth;
  m_pParentFrame = pParent;
  m_pContainerManager = NULL;
  m_bTracking = FALSE;
  m_ptLast = CPoint(0, 0);
}

BOOL CPaneDivider::CreateEx(DWORD dwStyleEx, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID,
                            CCreateContext* pContext) {
  m_dwDividerStyle = (dwStyle & SS_VERT) ? SS_VERT : SS_HORZ;
  if (m_pParentFrame == NULL) m_pParentFrame = pParentWnd;
  m_pDockSite = DYNAMIC_DOWNCAST(CFrameWnd, pParentWnd);
  // Not CBasePane::CreateEx: a divider is not a pane of the docking manager.
  DWORD dwWndStyle = (dwStyle & ~(SS_HORZ | SS_VERT | CBRS_ALL)) | WS_CHILD | WS_CLIPSIBLINGS;
  return CWnd::CreateEx(dwStyleEx, AfxRegisterWndClass(CS_DBLCLKS), NULL, dwWndStyle, rect, pParentWnd, nID,
                        pContext);
}

CSize CPaneDivider::CalcFixedLayout(BOOL, BOOL) {
  CRect rect;
  GetWindowRect(rect);
  return rect.Size();
}

BOOL CPaneDivider::CheckVisibility() {
  BOOL bShow = m_pContainerManager != NULL && m_pContainerManager->GetVisiblePaneCount() > 0;
  if (GetSafeHwnd() != NULL && ((GetStyle() & WS_VISIBLE) != 0) != bShow) ShowWindow(bShow ? SW_SHOWNA : SW_HIDE);
  return bShow;
}

const CBasePane* CPaneDivider::GetFirstPane() const {
  return m_pContainerManager != NULL ? m_pContainerManager->GetFirstPane() : NULL;
}

void CPaneDivider::GetPanes(CObList& lstBars) {
  if (m_pContainerManager != NULL) m_pContainerManager->AddPanesToList(&lstBars, NULL);
}

void CPaneDivider::GetPaneDividers(CObList& lstSliders) {
  if (m_pContainerManager != NULL) m_pContainerManager->AddPanesToList(NULL, &lstSliders);
}

CRect CPaneDivider::GetRootContainerRect() {
  CRect rect(0, 0, 0, 0);
  if (m_pContainerManager != NULL) m_pContainerManager->GetWindowRect(rect);
  return rect;
}

CDockablePane* CPaneDivider::FindTabbedPane(UINT nID) {
  return m_pContainerManager != NULL ? m_pContainerManager->FindTabbedPane(nID) : NULL;
}

void CPaneDivider::Move(CPoint& ptOffset, BOOL bAdjustLayout) {
  int nOffset = IsHorizontal() ? ptOffset.y : ptOffset.x;
  HDWP hdwp = NULL;
  int nMoved = m_pContainerManager != NULL ? m_pContainerManager->OnPaneDividerMove(this, 0, nOffset, hdwp) : 0;
  ptOffset = IsHorizontal() ? CPoint(0, nMoved) : CPoint(nMoved, 0);
  if (!bAdjustLayout || nMoved == 0) return;
  CFrameWnd* pFrame = DYNAMIC_DOWNCAST(CFrameWnd, m_pParentFrame);
  if (pFrame != NULL) pFrame->RecalcLayout();
}

void CPaneDivider::OnPaint() {
  CPaintDC dc(this);
  CRect rect;
  GetClientRect(rect);
  CMFCVisualManager::GetInstance()->OnDrawPaneDivider(&dc, this, rect, IsHorizontal());
}

BOOL CPaneDivider::OnSetCursor(CWnd*, UINT, UINT) {
  ::SetCursor(::LoadCursor(NULL, IsHorizontal() ? IDC_SIZENS : IDC_SIZEWE));
  return TRUE;
}

void CPaneDivider::OnLButtonDown(UINT, CPoint point) {
  m_bTracking = TRUE;
  m_ptLast = point;
  ClientToScreen(&m_ptLast);
  SetCapture();
}

void CPaneDivider::OnMouseMove(UINT, CPoint point) {
  if (!m_bTracking) return;
  ClientToScreen(&point);
  CPoint ptOffset = point - m_ptLast;
  if ((IsHorizontal() ? ptOffset.y : ptOffset.x) == 0) return;
  Move(ptOffset);
  // Only what the panes took moves the divider; the rest waits for the mouse.
  m_ptLast += ptOffset;
}

void CPaneDivider::OnLButtonUp(UINT, CPoint) {
  if (!m_bTracking) return;
  m_bTracking = FALSE;
  ReleaseCapture();
}

void CPaneDivider::OnCancelMode() {
  CBasePane::OnCancelMode();
  if (m_bTracking) {
    m_bTracking = FALSE;
    if (::GetCapture() == m_hWnd) ReleaseCapture();
  }
}

// ---------------------------------------------------------------------
// CPaneContainer

IMPLEMENT_DYNAMIC(CPaneContainer, CObject)

CPaneContainer::CPaneContainer(CPaneContainerManager* pManager, CDockablePane* pLeftBar, CDockablePane* pRightBar,
                               CPaneDivider* pSlider)
    : m_pContainerManager(pManager), m_pBarLeftTop(pLeftBar), m_pBarRightBottom(pRightBar), m_pLeftContainer(NULL),
      m_pRightContainer(NULL), m_pParentContainer(NULL), m_pSlider(pSlider), m_nRecentPercent(50), m_dwRefCount(0),
      m_bDisposed(FALSE) {}

CPaneContainer::~CPaneContainer() {
  delete m_pLeftContainer;
  delete m_pRightContainer;
}

void CPaneContainer::SetPane(CDockablePane* pBar, BOOL bLeft) {
  if (bLeft)
    m_pBarLeftTop = pBar;
  else
    m_pBarRightBottom = pBar;
}

void CPaneContainer::SetPaneContainer(CPaneContainer* pContainer, BOOL bLeft) {
  if (bLeft)
    m_pLeftContainer = pContainer;
  else
    m_pRightContainer = pContainer;
  if (pContainer != NULL) pContainer->m_pParentContainer = this;
}

CDockablePane* CPaneContainer::AddPane(CDockablePane* pBar) {
  if (m_pBarLeftTop == NULL && m_pLeftContainer == NULL) {
    m_pBarLeftTop = pBar;
    return pBar;
  }
  if (m_pBarRightBottom == NULL && m_pRightContainer == NULL) {
    m_pBarRightBottom = pBar;
    return pBar;
  }
  return NULL;
}

BOOL CPaneContainer::AddSubPaneContainer(CPaneContainer* pContainer, BOOL bRightNodeNew) {
  if (pContainer == NULL) return FALSE;
  if (bRightNodeNew ? (m_pRightContainer != NULL || m_pBarRightBottom != NULL)
                    : (m_pLeftContainer != NULL || m_pBarLeftTop != NULL))
    return FALSE;
  SetPaneContainer(pContainer, !bRightNodeNew);
  return TRUE;
}

int CPaneContainer::GetNodeCount() const {
  int n = 1;
  if (m_pLeftContainer != NULL) n += m_pLeftContainer->GetNodeCount();
  if (m_pRightContainer != NULL) n += m_pRightContainer->GetNodeCount();
  if (m_pBarLeftTop != NULL) n++;
  if (m_pBarRightBottom != NULL) n++;
  return n;
}

BOOL CPaneContainer::IsEmpty() const { return IsLeftPartEmpty() && IsRightPartEmpty(); }

BOOL CPaneContainer::IsVisible() const { return !IsLeftPartEmpty(TRUE) || !IsRightPartEmpty(TRUE); }

BOOL CPaneContainer::IsLeftPaneContainer() const {
  return m_pParentContainer != NULL && m_pParentContainer->m_pLeftContainer == this;
}

/// @return TRUE when the part (a pane or a node) has nothing, or, with
/// bCheckVisibility, nothing that shows.
static BOOL _AfxPartEmpty(const CDockablePane* pBar, const CPaneContainer* pContainer, BOOL bCheckVisibility) {
  if (pBar != NULL) return bCheckVisibility && !(pBar->GetSafeHwnd() != NULL && (pBar->GetStyle() & WS_VISIBLE));
  if (pContainer != NULL) return bCheckVisibility ? !pContainer->IsVisible() : pContainer->IsEmpty();
  return TRUE;
}

BOOL CPaneContainer::IsLeftPartEmpty(BOOL bCheckVisibility) const {
  return _AfxPartEmpty(m_pBarLeftTop, m_pLeftContainer, bCheckVisibility);
}

BOOL CPaneContainer::IsRightPartEmpty(BOOL bCheckVisibility) const {
  return _AfxPartEmpty(m_pBarRightBottom, m_pRightContainer, bCheckVisibility);
}

void CPaneContainer::GetWindowRect(CRect& rect, BOOL bIgnoreVisibility) const {
  CObList lstBars;
  _Collect(&lstBars, NULL);
  rect.SetRectEmpty();
  for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)lstBars.GetNext(pos);
    if (pBar->GetSafeHwnd() == NULL || (!bIgnoreVisibility && !(pBar->GetStyle() & WS_VISIBLE))) continue;
    CRect r;
    pBar->GetWindowRect(r);
    rect.UnionRect(rect, r);
  }
}

void CPaneContainer::GetMinSize(CSize& size) const {
  CObList lstBars;
  _Collect(&lstBars, NULL);
  size = CSize(0, 0);
  for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;) {
    CSize s;
    ((CPane*)lstBars.GetNext(pos))->GetMinSize(s);
    size.cx += max((int)s.cx, kMinPaneLength);
    size.cy += max((int)s.cy, kMinPaneLength);
  }
}

CPaneContainer* CPaneContainer::FindSubPaneContainer(const CObject* pObject) {
  if (pObject == NULL) return NULL;
  if (pObject == m_pBarLeftTop || pObject == m_pBarRightBottom || pObject == m_pSlider) return this;
  CPaneContainer* p = m_pLeftContainer != NULL ? m_pLeftContainer->FindSubPaneContainer(pObject) : NULL;
  if (p == NULL && m_pRightContainer != NULL) p = m_pRightContainer->FindSubPaneContainer(pObject);
  return p;
}

CDockablePane* CPaneContainer::FindTabbedPane(UINT nID) {
  CObList lstBars;
  _Collect(&lstBars, NULL);
  for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;) {
    CDockablePane* pBar = (CDockablePane*)lstBars.GetNext(pos);
    if (pBar->IsTabbed() && (UINT)pBar->GetDlgCtrlID() == nID) return pBar;
  }
  return NULL;
}

DWORD CPaneContainer::Release() {
  if (m_dwRefCount > 0) m_dwRefCount--;
  if (m_dwRefCount == 0) m_bDisposed = TRUE;
  return m_dwRefCount;
}

int CPaneContainer::GetTotalReferenceCount() const {
  int n = (int)m_dwRefCount;
  if (m_pLeftContainer != NULL) n += m_pLeftContainer->GetTotalReferenceCount();
  if (m_pRightContainer != NULL) n += m_pRightContainer->GetTotalReferenceCount();
  return n;
}

void CPaneContainer::Serialize(CArchive& ar) {
  // The docking manager keeps the layout (SaveState); a node keeps its share.
  if (ar.IsStoring())
    ar << m_nRecentPercent;
  else
    ar >> m_nRecentPercent;
}

void CPaneContainer::_Collect(CObList* plstBars, CObList* plstSliders) const {
  if (m_pBarLeftTop != NULL && plstBars != NULL) plstBars->AddTail((CObject*)m_pBarLeftTop);
  if (m_pLeftContainer != NULL) m_pLeftContainer->_Collect(plstBars, plstSliders);
  if (m_pSlider != NULL && plstSliders != NULL) plstSliders->AddTail((CObject*)m_pSlider);
  if (m_pBarRightBottom != NULL && plstBars != NULL) plstBars->AddTail((CObject*)m_pBarRightBottom);
  if (m_pRightContainer != NULL) m_pRightContainer->_Collect(plstBars, plstSliders);
}

// ---------------------------------------------------------------------
// CPaneContainerManager

IMPLEMENT_DYNCREATE(CPaneContainerManager, CObject)

CPaneContainerManager::CPaneContainerManager()
    : m_pDockSite(NULL), m_pDefaultSlider(NULL), m_pContainerRTC(NULL), m_pRootContainer(NULL),
      m_pLastContainer(NULL) {}

CPaneContainerManager::~CPaneContainerManager() { RemoveAllPanesAndPaneDividers(); }

BOOL CPaneContainerManager::Create(CWnd* pParentWnd, CPaneDivider* pDefaultSlider, CRuntimeClass* pContainerRTC) {
  m_pDockSite = pParentWnd;
  m_pDefaultSlider = pDefaultSlider;
  m_pContainerRTC = pContainerRTC;
  if (pDefaultSlider != NULL) pDefaultSlider->SetPaneContainerManager(this);
  return TRUE;
}

void CPaneContainerManager::_AddPane(CDockablePane* pBar, CPaneDivider* pSlider) {
  if (pBar == NULL) return;
  m_lstControlBars.AddTail(pBar);
  if (pSlider != NULL) {
    m_lstSliders.AddTail(pSlider);
    pSlider->SetPaneContainerManager(this);
  }
  if (m_pRootContainer == NULL) {
    m_pRootContainer = new CPaneContainer(this, pBar);
    m_pLastContainer = m_pRootContainer;
    return;
  }
  if (m_pLastContainer->GetRightPane() == NULL) {
    // The second pane of the row goes beside the first, in the root.
    m_pLastContainer->SetPane(pBar, FALSE);
    m_pLastContainer->SetPaneDivider(pSlider);
    return;
  }
  // A later pane: the last node's right pane moves down into a new node
  // with the new pane, so that the tree leans to the right.
  CPaneContainer* pNode = new CPaneContainer(this, (CDockablePane*)m_pLastContainer->GetRightPane(), pBar, pSlider);
  m_pLastContainer->SetPane(NULL, FALSE);
  m_pLastContainer->SetPaneContainer(pNode, FALSE);
  m_pLastContainer = pNode;
}

void CPaneContainerManager::AddPanesToList(CObList* plstControlBars, CObList* plstSliders) {
  if (plstControlBars != NULL) plstControlBars->AddTail(&m_lstControlBars);
  if (plstSliders != NULL) plstSliders->AddTail(&m_lstSliders);
}

void CPaneContainerManager::RemoveAllPanesAndPaneDividers() {
  delete m_pRootContainer;
  m_pRootContainer = m_pLastContainer = NULL;
  m_lstControlBars.RemoveAll();
  m_lstSliders.RemoveAll();
}

CBasePane* CPaneContainerManager::GetFirstPane() const {
  return m_lstControlBars.IsEmpty() ? NULL : (CBasePane*)m_lstControlBars.GetHead();
}

CWnd* CPaneContainerManager::GetFirstVisiblePane() const {
  for (POSITION pos = m_lstControlBars.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)m_lstControlBars.GetNext(pos);
    if (pBar->GetSafeHwnd() != NULL && (pBar->GetStyle() & WS_VISIBLE)) return pBar;
  }
  return NULL;
}

int CPaneContainerManager::GetVisiblePaneCount() const {
  int n = 0;
  for (POSITION pos = m_lstControlBars.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)m_lstControlBars.GetNext(pos);
    if (pBar->GetSafeHwnd() != NULL && (pBar->GetStyle() & WS_VISIBLE)) n++;
  }
  return n;
}

BOOL CPaneContainerManager::IsRootPaneContainerVisible() const {
  return m_pRootContainer != NULL && m_pRootContainer->IsVisible();
}

void CPaneContainerManager::GetWindowRect(CRect& rect) const {
  if (m_pRootContainer != NULL)
    m_pRootContainer->GetWindowRect(rect);
  else
    rect.SetRectEmpty();
}

void CPaneContainerManager::GetMinSize(CSize& size) {
  if (m_pRootContainer != NULL)
    m_pRootContainer->GetMinSize(size);
  else
    size = CSize(0, 0);
}

CPaneContainer* CPaneContainerManager::FindPaneContainer(CDockablePane* pBar, BOOL& bLeftBar) {
  CPaneContainer* p = m_pRootContainer != NULL ? m_pRootContainer->FindSubPaneContainer(pBar) : NULL;
  bLeftBar = p != NULL && p->IsLeftPane(pBar);
  return p;
}

CDockablePane* CPaneContainerManager::FindTabbedPane(UINT nID) {
  return m_pRootContainer != NULL ? m_pRootContainer->FindTabbedPane(nID) : NULL;
}

DWORD CPaneContainerManager::_Side() const {
  CBasePane* pBar = GetFirstPane();
  return pBar != NULL ? pBar->GetCurrentAlignment() : CBRS_ALIGN_LEFT;
}

int CPaneContainerManager::_Depth() const {
  CWnd* pBar = GetFirstVisiblePane();
  if (pBar == NULL) return 0;
  int nLength, nDepth;
  _AfxPaneExtent((CBasePane*)pBar, (_Side() & CBRS_ORIENT_HORZ) != 0, nLength, nDepth);
  return nDepth;
}

void CPaneContainerManager::GetMinMaxOffset(CPaneDivider* pSlider, int& nMinOffset, int& nMaxOffset, int& nStep) {
  nMinOffset = nMaxOffset = 0;
  nStep = 1;
  DWORD dwSide = _Side();
  BOOL bHorz = (dwSide & CBRS_ORIENT_HORZ) != 0;
  if (pSlider == m_pDefaultSlider) {
    // The row grows into the client area, and shrinks to the least depth.
    CDockingManager* pManager = CBasePane::GetDockingManagerOf(m_pDockSite);
    CRect rectClient = pManager != NULL ? pManager->GetClientAreaBounds() : CRect(0, 0, 0, 0);
    int nGrow = max((bHorz ? rectClient.Height() : rectClient.Width()) - kMinPaneLength, 0);
    int nShrink = max(_Depth() - kMinPaneLength, 0);
    // A row on the left or the top grows as the divider moves right or down.
    BOOL bGrowPositive = dwSide == CBRS_ALIGN_LEFT || dwSide == CBRS_ALIGN_TOP;
    nMinOffset = bGrowPositive ? -nShrink : -nGrow;
    nMaxOffset = bGrowPositive ? nGrow : nShrink;
    return;
  }
  // An inner divider: between the visible panes before and after it.
  POSITION posSlider = m_lstSliders.Find(pSlider);
  if (posSlider == NULL) return;
  int iSlider = 0;
  for (POSITION pos = m_lstSliders.GetHeadPosition(); pos != posSlider; m_lstSliders.GetNext(pos)) iSlider++;
  POSITION posBefore = m_lstControlBars.FindIndex(iSlider), posAfter = m_lstControlBars.FindIndex(iSlider + 1);
  if (posBefore == NULL || posAfter == NULL) return;
  int nLengthBefore, nLengthAfter, nDepth;
  _AfxPaneExtent((CBasePane*)m_lstControlBars.GetAt(posBefore), bHorz, nLengthBefore, nDepth);
  _AfxPaneExtent((CBasePane*)m_lstControlBars.GetAt(posAfter), bHorz, nLengthAfter, nDepth);
  nMinOffset = -max(nLengthBefore - kMinPaneLength, 0);
  nMaxOffset = max(nLengthAfter - kMinPaneLength, 0);
}

int CPaneContainerManager::OnPaneDividerMove(CPaneDivider* pSlider, UINT, int nOffset, HDWP&) {
  int nMin, nMax, nStep;
  GetMinMaxOffset(pSlider, nMin, nMax, nStep);
  nOffset = max(nMin, min(nMax, nOffset));
  if (nOffset == 0) return 0;
  DWORD dwSide = _Side();
  BOOL bHorz = (dwSide & CBRS_ORIENT_HORZ) != 0;
  if (pSlider == m_pDefaultSlider) {
    // Every pane of the row takes the new depth.
    BOOL bGrowPositive = dwSide == CBRS_ALIGN_LEFT || dwSide == CBRS_ALIGN_TOP;
    int nDepth = _Depth() + (bGrowPositive ? nOffset : -nOffset);
    for (POSITION pos = m_lstControlBars.GetHeadPosition(); pos != NULL;) {
      CBasePane* pBar = (CBasePane*)m_lstControlBars.GetNext(pos);
      if (bHorz)
        pBar->m_sizeDock.cy = nDepth;
      else
        pBar->m_sizeDock.cx = nDepth;
    }
    return nOffset;
  }
  // An inner divider: the panes keep their lengths as weights, with the
  // length moved from one side of the divider to the other.
  int iSlider = 0;
  for (POSITION pos = m_lstSliders.GetHeadPosition(); pos != NULL && m_lstSliders.GetAt(pos) != pSlider;
       m_lstSliders.GetNext(pos))
    iSlider++;
  int i = 0;
  for (POSITION pos = m_lstControlBars.GetHeadPosition(); pos != NULL; i++) {
    CDockablePane* pBar = (CDockablePane*)m_lstControlBars.GetNext(pos);
    int nLength, nDepth;
    _AfxPaneExtent(pBar, bHorz, nLength, nDepth);
    if (i == iSlider) nLength += nOffset;
    if (i == iSlider + 1) nLength -= nOffset;
    pBar->m_nRowWeight = max(nLength, 1);
  }
  return nOffset;
}

void CPaneContainerManager::Serialize(CArchive& ar) {
  if (m_pRootContainer != NULL) m_pRootContainer->Serialize(ar);
}

// ---------------------------------------------------------------------
// The dockable pane's row

CPaneDivider* CDockablePane::GetDefaultPaneDivider() const {
  return m_pContainerManager != NULL ? m_pContainerManager->GetDefaultPaneDivider() : NULL;
}

int CDockablePane::GetLastPercentInPaneContainer() const {
  if (m_pContainerManager == NULL) return 100;
  CObList lstBars;
  m_pContainerManager->AddPanesToList(&lstBars, NULL);
  int nTotal = 0, nMine = 0;
  BOOL bHorz = (GetCurrentAlignment() & CBRS_ORIENT_HORZ) != 0;
  for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;) {
    CBasePane* pBar = (CBasePane*)lstBars.GetNext(pos);
    if (pBar->GetSafeHwnd() == NULL || !(pBar->GetStyle() & WS_VISIBLE)) continue;
    int nLength, nDepth;
    _AfxPaneExtent(pBar, bHorz, nLength, nDepth);
    nTotal += nLength;
    if (pBar == this) nMine = nLength;
  }
  return nTotal > 0 ? (nMine * 100 + nTotal / 2) / nTotal : 100;
}

void CDockablePane::SetLastPercentInPaneContainer(int n) {
  if (m_pContainerManager == NULL || n <= 0 || n >= 100) return;
  // The weights become tenths of a percent: this pane takes n percent,
  // and the others share the rest in the proportion they have now.
  CObList lstBars;
  m_pContainerManager->AddPanesToList(&lstBars, NULL);
  int nOthers = 0;
  for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;) {
    CDockablePane* pBar = (CDockablePane*)lstBars.GetNext(pos);
    if (pBar != this) nOthers += pBar->GetLastPercentInPaneContainer();
  }
  for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;) {
    CDockablePane* pBar = (CDockablePane*)lstBars.GetNext(pos);
    int nPercent = pBar == this ? n * 10 : (nOthers > 0 ? pBar->GetLastPercentInPaneContainer() * (100 - n) * 10 / nOthers : 0);
    pBar->m_nRowWeight = max(nPercent, 1);
  }
  if (m_pDockSite != NULL) m_pDockSite->RecalcLayout();
}

CPaneDivider* AFXAPI CDockablePane::CreateDefaultPaneDivider(DWORD dwAlignment, CWnd* pParent,
                                                             CRuntimeClass* pSliderRTC) {
  if (pSliderRTC == NULL) pSliderRTC = CPaneDivider::m_pSliderRTC != NULL ? CPaneDivider::m_pSliderRTC
                                                                          : RUNTIME_CLASS(CPaneDivider);
  CPaneDivider* pSlider = DYNAMIC_DOWNCAST(CPaneDivider, pSliderRTC->CreateObject());
  if (pSlider == NULL) return NULL;
  pSlider->Init(TRUE, pParent);
  DWORD dwStyle = (dwAlignment & CBRS_ORIENT_HORZ) ? CPaneDivider::SS_HORZ : CPaneDivider::SS_VERT;
  if (!pSlider->CreateEx(0, dwStyle, CRect(0, 0, 0, 0), pParent, (UINT)-1)) {
    delete pSlider;
    return NULL;
  }
  return pSlider;
}

// ---------------------------------------------------------------------
// The docking manager's dividers

CPaneDivider* CDockingManager::_NextDivider(BOOL bDefault, DWORD dwStyle) {
  POSITION pos = m_lstPaneDividers.FindIndex(m_nDividersUsed);
  CPaneDivider* pSlider = pos != NULL ? (CPaneDivider*)m_lstPaneDividers.GetAt(pos) : NULL;
  if (pSlider == NULL || pSlider->GetSafeHwnd() == NULL) {
    CRuntimeClass* pRTC = CPaneDivider::m_pSliderRTC != NULL ? CPaneDivider::m_pSliderRTC : RUNTIME_CLASS(CPaneDivider);
    CPaneDivider* pNew = DYNAMIC_DOWNCAST(CPaneDivider, pRTC->CreateObject());
    if (pNew == NULL) return NULL;
    pNew->Init(bDefault, m_pParentWnd);
    if (!pNew->CreateEx(0, dwStyle, CRect(0, 0, 0, 0), m_pParentWnd, (UINT)-1)) {
      delete pNew;
      return NULL;
    }
    if (pos != NULL) {
      delete pSlider;
      m_lstPaneDividers.SetAt(pos, pNew);
    } else {
      m_lstPaneDividers.AddTail(pNew);
    }
    pSlider = pNew;
  }
  pSlider->m_bDefault = bDefault;
  pSlider->m_dwDividerStyle = dwStyle;
  m_nDividersUsed++;
  return pSlider;
}

void CDockingManager::_ClearContainerManagers() {
  while (!m_lstContainerManagers.IsEmpty()) {
    CPaneContainerManager* pManager = (CPaneContainerManager*)m_lstContainerManagers.RemoveHead();
    CObList lstBars;
    pManager->AddPanesToList(&lstBars, NULL);
    for (POSITION pos = lstBars.GetHeadPosition(); pos != NULL;)
      ((CDockablePane*)lstBars.GetNext(pos))->m_pContainerManager = NULL;
    delete pManager;
  }
  for (POSITION pos = m_lstPaneDividers.GetHeadPosition(); pos != NULL;)
    ((CPaneDivider*)m_lstPaneDividers.GetNext(pos))->SetPaneContainerManager(NULL);
}

void CDockingManager::GetPaneDividers(CObList& lstSliders, BOOL bIncludeDefault) const {
  int i = 0;
  for (POSITION pos = m_lstPaneDividers.GetHeadPosition(); pos != NULL && i < m_nDividersUsed; i++) {
    CPaneDivider* pSlider = (CPaneDivider*)m_lstPaneDividers.GetNext(pos);
    if (bIncludeDefault || !pSlider->IsDefault()) lstSliders.AddTail(pSlider);
  }
}
