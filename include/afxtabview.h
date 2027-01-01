// afxtabview.h - CTabView, a view that holds other views on the tabs of
// a CMFCTabCtrl. The active tab's view is the frame's active view.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTABVIEW_H__
#define __AFXTABVIEW_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxtabctrl.h>

class CTabView : public CView {
  DECLARE_DYNCREATE(CTabView)
public:
  CTabView();
  virtual ~CTabView();

  int AddView(CRuntimeClass* pViewClass, const CString& strViewLabel, int iIndex = -1,
              CCreateContext* pContext = NULL);
  BOOL RemoveView(int iTabNum);
  BOOL SetActiveView(int iTabNum);
  CView* GetActiveView() const;
  int FindTab(HWND hWndView) const;
  CMFCTabCtrl& GetTabControl() { return m_wndTabs; }

  virtual void OnInitialUpdate();

protected:
  virtual void OnDraw(CDC* pDC) {}
  virtual void OnActivateView(CView* pView) {}
  virtual BOOL IsScrollBar() const { return FALSE; }

  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg int OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT message);
  afx_msg LRESULT OnChangeActiveTab(WPARAM wParam, LPARAM lParam);
  DECLARE_MESSAGE_MAP()

  CMFCTabCtrl m_wndTabs;
  BOOL m_bIsReady;
  int m_nFirstActiveTab;
};

#endif  // __AFXTABVIEW_H__
