// afxpanedivider.h - CPaneDivider, the bar between docked panes. A
// default divider lies between a row of docked panes and the client
// area, and resizes the row; the other dividers lie between the panes of
// a row, and share its length between them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPANEDIVIDER_H__
#define __AFXPANEDIVIDER_H__

#include <afxbasepane.h>

class CDockablePane;
class CPaneContainerManager;

class CPaneDivider : public CBasePane {
  DECLARE_DYNCREATE(CPaneDivider)
  friend class CDockingManager;

public:
  // The divider's direction: a horizontal bar, or a vertical one.
  static const DWORD SS_HORZ = 0x1;
  static const DWORD SS_VERT = 0x2;

  CPaneDivider();
  // bDefaultSlider: TRUE for the divider between a row and the client
  // area. pParent: the frame that the divider resizes panes in.
  CPaneDivider(BOOL bDefaultSlider, CWnd* pParent = NULL);
  virtual ~CPaneDivider();

  void Init(BOOL bDefaultSlider = FALSE, CWnd* pParent = NULL);
  // Makes the window. dwStyle holds SS_HORZ or SS_VERT with the window
  // styles; rect is in pParentWnd's client area.
  virtual BOOL CreateEx(DWORD dwStyleEx, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID,
                        CCreateContext* pContext = NULL);

  // ----- What the divider is.
  static int AFXAPI GetDefaultWidth() { return m_nDefaultWidth; }
  DWORD GetPaneDividerStyle() const { return m_dwDividerStyle; }
  BOOL IsHorizontal() const { return (m_dwDividerStyle & SS_HORZ) != 0; }
  BOOL IsDefault() const { return m_bDefault; }
  int GetWidth() const { return m_nWidth; }
  BOOL IsAutoHideMode() const { return FALSE; }
  virtual BOOL DoesAllowDynInsertBefore() const { return FALSE; }
  virtual BOOL DoesContainFloatingPane() { return FALSE; }
  virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);
  // Shows the divider when a pane of its container shows, and hides it
  // otherwise. Returns TRUE when it shows.
  virtual BOOL CheckVisibility();

  // ----- The panes it divides (a default divider: all of its row).
  const CBasePane* GetFirstPane() const;
  // For a default divider: the panes and the other dividers of its row.
  void GetPanes(CObList& lstBars);
  void GetPaneDividers(CObList& lstSliders);
  // The rectangle of the row, in the screen.
  CRect GetRootContainerRect();
  CDockablePane* FindTabbedPane(UINT nID);
  void SetPaneContainerManager(CPaneContainerManager* p) { m_pContainerManager = p; }
  CPaneContainerManager* GetPaneContainerManager() const { return m_pContainerManager; }

  // Moves the divider by ptOffset (the part across the divider counts)
  // and resizes the panes on both sides; bAdjustLayout lays the frame
  // out again.
  virtual void Move(CPoint& ptOffset, BOOL bAdjustLayout = TRUE);

  // The width of every divider, in pixels.
  static int m_nDefaultWidth;
  // The class of the dividers that the framework makes.
  static CRuntimeClass* m_pSliderRTC;

protected:
  afx_msg void OnPaint();
  afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnCancelMode();
  DECLARE_MESSAGE_MAP()

  BOOL m_bDefault;
  DWORD m_dwDividerStyle;
  int m_nWidth;
  CWnd* m_pParentFrame;
  CPaneContainerManager* m_pContainerManager;
  // The drag: the mouse's screen point at its last move, or none.
  BOOL m_bTracking;
  CPoint m_ptLast;
};

#endif  // __AFXPANEDIVIDER_H__
