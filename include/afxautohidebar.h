// afxautohidebar.h - CMFCAutoHideBar, the strip on a side of the frame
// that holds the auto-hidden panes of that side as buttons with their
// titles. The mouse over a button, or a click, slides its pane out over
// the client area; a second click (or another pane) slides it back.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXAUTOHIDEBAR_H__
#define __AFXAUTOHIDEBAR_H__

#include <afxpane.h>
#include <afxtempl.h>
#include <afxautohidebutton.h>

class CDockablePane;

class CMFCAutoHideBar : public CPane {
  DECLARE_DYNCREATE(CMFCAutoHideBar)
  friend class CDockingManager;
  friend class CDockablePane;
  friend class CMFCAutoHideButton;

public:
  CMFCAutoHideBar();
  virtual ~CMFCAutoHideBar();

  BOOL Create(CWnd* pParentWnd, DWORD dwAlignment);
  // Adds a button for pWnd; returns it, or the one it has already.
  CMFCAutoHideButton* AddAutoHideWindow(CDockablePane* pWnd, DWORD dwAlignment);
  BOOL RemoveAutoHideWindow(CDockablePane* pWnd);
  // Slides pWnd out (bShow) or back in.
  BOOL ShowAutoHideWindow(CDockablePane* pWnd, BOOL bShow, BOOL bDelay);
  void UnSetAutoHideMode(CDockablePane* pFirstBarInGroup);
  int GetVisibleCount();
  CDockablePane* GetFirstAHWindow();
  // The button under ptClient, or NULL.
  CMFCAutoHideButton* ButtonFromPoint(CPoint ptClient);
  CMFCAutoHideButton* ButtonFromAutoHideWindow(CDockablePane* pWnd);
  void SetActiveInGroup(BOOL bActive) { m_bActiveInGroup = bActive; }
  BOOL IsActiveInGroup() const { return m_bActiveInGroup; }
  void SetRecentVisibleState(BOOL bState) { m_bRecentVisibleState = bState; }

  int GetCount() const { return (int)m_arButtons.GetSize(); }
  CMFCAutoHideButton* GetButton(int i) const { return i >= 0 && i < GetCount() ? m_arButtons[i] : NULL; }
  CDockablePane* GetPane(int i) const;
  CRect GetButtonRect(CDockablePane* pPane) const;
  CDockablePane* HitTest(CPoint ptClient) const;
  virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);
  virtual BOOL AllowShowOnPaneMenu() const { return FALSE; }

  // The delay before a pane slides out under the mouse, in milliseconds.
  static int m_nShowAHWndDelay;

  CMFCAutoHideButton* m_pHighlightedButton;
  CRuntimeClass* m_pAutoHideButtonRTS;

protected:
  void _Layout();
  // Lights pButton (NULL for none) and starts the slide out delay.
  void _Highlight(CMFCAutoHideButton* pButton);
  afx_msg void OnPaint();
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg LRESULT OnMouseLeave(WPARAM, LPARAM);
  afx_msg void OnTimer(UINT_PTR nIDEvent);
  afx_msg void OnDestroy();
  DECLARE_MESSAGE_MAP()

  CArray<CMFCAutoHideButton*, CMFCAutoHideButton*> m_arButtons;
  BOOL m_bActiveInGroup, m_bRecentVisibleState, m_bTrackingLeave;
};

#endif  // __AFXAUTOHIDEBAR_H__
