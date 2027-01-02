// afxmultipaneframewnd.h - CMultiPaneFrameWnd, a floating frame that holds
// several panes, one after the other, with a divider between each two.
//
// A resizable pane floats in a CMultiPaneFrameWnd. Another pane goes in
// beside it with CDockablePane::DockToWindow. With more than one pane,
// each pane shows its caption, and a drag of a caption takes that pane
// out. A drag of the frame's caption docks all of its panes together.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXMULTIPANEFRAMEWND_H__
#define __AFXMULTIPANEFRAMEWND_H__

#include <afxpaneframewnd.h>

class CMultiPaneFrameWnd : public CPaneFrameWnd {
  DECLARE_SERIAL(CMultiPaneFrameWnd)

public:
  CMultiPaneFrameWnd();
  virtual ~CMultiPaneFrameWnd();

  virtual void AddPane(CBasePane* pWnd);
  /// Puts a pane beside one that the frame holds.
  /// @param pWnd         the pane to add.
  /// @param pTarget      a pane of the frame, or NULL for the end.
  /// @param dwAlignment  the side of pTarget (a CBRS_ALIGN_ value). With
  ///                     one pane in the frame, it also sets whether the
  ///                     panes lie side by side or one above the other.
  /// @return TRUE when the pane is in the frame.
  virtual BOOL AddPaneTo(CBasePane* pWnd, CBasePane* pTarget, DWORD dwAlignment);
  virtual void RemovePane(CBasePane* pWnd, BOOL bDestroy = FALSE, BOOL bNoDelayedDestroy = FALSE);
  virtual CWnd* GetFirstVisiblePane() const;
  virtual int GetPaneCount() const { return (int)m_arPanes.GetSize(); }
  virtual int GetVisiblePaneCount() const;
  virtual void GetPaneList(CObList& lstPanes) const;
  virtual void OnPaneRecalcLayout();
  virtual BOOL DockPane(BOOL& bWasDocked);
  virtual void OnShowPane(CBasePane* pBar, BOOL bShow);
  /// @return TRUE when the panes lie side by side, FALSE when they lie
  /// one above the other.
  BOOL IsHorizontalLayout() const { return m_bHorzLayout; }
  /// @return the place of a divider, in client coordinates: the one
  /// after the pane at nIndex of the visible panes.
  BOOL GetDividerRect(int nIndex, CRect& rect) const;

  static int m_nDividerWidth;  // pixels between two panes

protected:
  virtual CBasePane* DockPanesAtDrop(CDockingManager* pManager, CPoint ptScreen);
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg void OnMove(int x, int y);
  afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnCancelMode();
  DECLARE_MESSAGE_MAP()

  /// @return the index of a pane in m_arPanes, or -1.
  int _Find(const CBasePane* pWnd) const;
  /// @return the index of the divider at a client point, or -1.
  int _DividerAt(CPoint point) const;
  /// Shows each pane's caption when there is more than one pane, and
  /// gives the frame the first pane's title.
  void _UpdatePanes();
  /// Docks the other panes beside the first, in the frame's order.
  void _DockOthers(CBasePane* pFirst, const CObList& lstPanes);

  CPtrArray m_arPanes;           // the panes, CBasePane*
  CArray<int, int> m_arSizes;    // each pane's share of the length
  BOOL m_bHorzLayout;            // side by side, or one above the other
  int m_nTrackDivider;           // the divider that the mouse drags, or -1
  int m_nTrackStart;             // the mouse's place when the drag began
  int m_nTrackSize[2];           // the two panes' sizes then
};

#endif  // __AFXMULTIPANEFRAMEWND_H__
