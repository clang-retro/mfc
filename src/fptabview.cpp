// fptabview.cpp - CTabView, a view whose tabs hold other views.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxtabview.h>

IMPLEMENT_DYNCREATE(CTabView, CView)

BEGIN_MESSAGE_MAP(CTabView, CView)
  ON_WM_CREATE()
  ON_WM_SIZE()
  ON_WM_ERASEBKGND()
  ON_WM_MOUSEACTIVATE()
  ON_REGISTERED_MESSAGE(AFX_WM_CHANGE_ACTIVE_TAB, OnChangeActiveTab)
END_MESSAGE_MAP()

CTabView::CTabView() : m_bIsReady(FALSE), m_nFirstActiveTab(-1) {}

CTabView::~CTabView() {}

/// Creates the tab control. It has flat tabs at the bottom, and shares
/// its row with a scroll bar when IsScrollBar gives TRUE.
int CTabView::OnCreate(LPCREATESTRUCT lpCreateStruct) {
  if (CView::OnCreate(lpCreateStruct) == -1) return -1;
  CMFCTabCtrl::Style style = IsScrollBar() ? CMFCTabCtrl::STYLE_FLAT_SHARED_HORZ_SCROLL : CMFCTabCtrl::STYLE_FLAT;
  if (!m_wndTabs.Create(style, CRect(0, 0, 0, 0), this, 1, CMFCTabCtrl::LOCATION_BOTTOM)) return -1;
  m_wndTabs.SetFlatFrame();
  return 0;
}

/// Makes the tab control fill the view.
/// @param nType  The kind of resize.
/// @param cx, cy The new client size.
void CTabView::OnSize(UINT nType, int cx, int cy) {
  CView::OnSize(nType, cx, cy);
  if (m_wndTabs.GetSafeHwnd() != NULL)
    m_wndTabs.SetWindowPos(NULL, 0, 0, cx, cy, SWP_NOZORDER | SWP_NOACTIVATE);
}

/// The tab control covers the view, so the view erases nothing.
BOOL CTabView::OnEraseBkgnd(CDC*) { return TRUE; }

/// Creates a view on a new tab.
/// @param pViewClass   The class of the view. It must support dynamic creation.
/// @param strViewLabel The text of the tab.
/// @param iIndex       Where the tab goes. -1 adds it at the end.
/// @param pContext     The creation context, or NULL.
/// @return The index of the new tab, or -1 on failure.
int CTabView::AddView(CRuntimeClass* pViewClass, const CString& strViewLabel, int iIndex,
                      CCreateContext* pContext) {
  ASSERT(pViewClass != NULL && m_wndTabs.GetSafeHwnd() != NULL);
  CView* pView = DYNAMIC_DOWNCAST(CView, pViewClass->CreateObject());
  if (pView == NULL) return -1;
  if (!pView->Create(NULL, _T(""), WS_CHILD | WS_VISIBLE, CRect(0, 0, 0, 0), &m_wndTabs, (UINT)-1, pContext)) {
    // The view deletes itself if its window got as far as WM_NCDESTROY.
    return -1;
  }
  // The new view shares this view's document.
  CDocument* pDoc = GetDocument();
  if (pDoc != NULL && pView->GetDocument() == NULL) pDoc->AddView(pView);

  if (iIndex < 0 || iIndex > m_wndTabs.GetTabsNum()) iIndex = m_wndTabs.GetTabsNum();
  m_wndTabs.InsertTab(pView, strViewLabel, iIndex);
  return iIndex;
}

/// Removes a tab and destroys its view.
/// @param iTabNum The index of the tab.
/// @return TRUE when the tab was there.
BOOL CTabView::RemoveView(int iTabNum) { return m_wndTabs.RemoveTab(iTabNum); }

/// Shows the view of a tab. The frame makes it its active view.
/// @param iTabNum The index of the tab.
BOOL CTabView::SetActiveView(int iTabNum) { return m_wndTabs.SetActiveTab(iTabNum); }

/// @return The view of the active tab, or NULL.
CView* CTabView::GetActiveView() const { return DYNAMIC_DOWNCAST(CView, m_wndTabs.GetActiveWnd()); }

/// Finds the tab of a view.
/// @param hWndView The view's window.
/// @return The index of its tab, or -1.
int CTabView::FindTab(HWND hWndView) const {
  for (int i = 0; i < m_wndTabs.GetTabsNum(); i++) {
    CWnd* pWnd = m_wndTabs.GetTabWnd(i);
    if (pWnd != NULL && pWnd->GetSafeHwnd() == hWndView) return i;
  }
  return -1;
}

/// From now on, a change of tab changes the frame's active view. The
/// tab that became active before this activates its view now.
void CTabView::OnInitialUpdate() {
  CView::OnInitialUpdate();
  m_bIsReady = TRUE;
  OnChangeActiveTab(m_nFirstActiveTab >= 0 ? m_nFirstActiveTab : m_wndTabs.GetActiveTab(), 0);
}

/// Makes the view of the new active tab the frame's active view.
/// @param wParam The index of the new active tab.
LRESULT CTabView::OnChangeActiveTab(WPARAM wParam, LPARAM) {
  int iTab = (int)wParam;
  if (!m_bIsReady) {
    m_nFirstActiveTab = iTab;
    return 0;
  }
  CFrameWnd* pFrame = GetParentFrame();
  CView* pView = iTab >= 0 ? DYNAMIC_DOWNCAST(CView, m_wndTabs.GetTabWnd(iTab)) : NULL;
  if (pFrame != NULL) pFrame->SetActiveView(pView);
  OnActivateView(pView);
  return 0;
}

/// A click on the tabs keeps the active tab's view as the frame's
/// active view, and does not make this view active in its place.
int CTabView::OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT message) {
  CView* pView = GetActiveView();
  if (pView == NULL) return CView::OnMouseActivate(pDesktopWnd, nHitTest, message);
  int nResult = CWnd::OnMouseActivate(pDesktopWnd, nHitTest, message);
  if (nResult == MA_NOACTIVATE || nResult == MA_NOACTIVATEANDEAT) return nResult;
  CFrameWnd* pFrame = GetParentFrame();
  if (pFrame != NULL) pFrame->SetActiveView(pView);
  return nResult;
}
