// afxdocksite.h - CDockSite and CDockingPanesRow: the docked panes of a
// frame, side by side and row by row.
//
// The docking manager keeps one dock site for each side of the frame.
// A dock site holds the rows of that side, outermost first, and a row
// holds the panes docked beside each other. The manager makes the rows
// again at each layout, so keep a row only until the next layout.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXDOCKSITE_H__
#define __AFXDOCKSITE_H__

#include <afxbasepane.h>

class CDockSite;
class CDockingManager;

class CDockingPanesRow : public CObject {
  DECLARE_DYNAMIC(CDockingPanesRow)
  friend class CDockSite;

public:
  /// Makes an empty row.
  /// @param pParentDockBar  the dock site that holds the row.
  /// @param nOffset         the distance from the frame's edge to the row.
  /// @param nHeight         the row's depth, across the side.
  CDockingPanesRow(CDockSite* pParentDockBar, int nOffset, int nHeight);
  virtual ~CDockingPanesRow() {}

  CDockSite* GetDockSite() const { return m_pParentDockBar; }
  const CObList& GetPaneList() const { return m_lstControlBars; }
  int GetPaneCount() const { return (int)m_lstControlBars.GetCount(); }
  BOOL IsEmpty() const { return m_lstControlBars.IsEmpty(); }
  int GetRowHeight() const { return m_nRowHeight; }
  int GetRowOffset() const { return m_nRowOffset; }
  DWORD GetRowAlignment() const { return m_dwRowAlignment; }
  BOOL IsHorizontal() const { return (m_dwRowAlignment & CBRS_ORIENT_HORZ) != 0; }
  /// @return TRUE when one of the row's panes shows.
  virtual BOOL IsVisible() const;
  /// The row's rectangle, in screen coordinates.
  virtual void GetWindowRect(CRect& rect) const { rect = m_rect; }
  /// The row's rectangle, in the frame's client coordinates.
  virtual void GetClientRect(CRect& rect) const;
  /// @return the pane of the row at a screen point, or NULL.
  virtual CBasePane* PaneFromPoint(CPoint pt) const;

protected:
  CDockSite* m_pParentDockBar;
  CObList m_lstControlBars;
  DWORD m_dwRowAlignment;
  int m_nRowOffset, m_nRowHeight;
  CRect m_rect;
};

// One side of the frame. Unlike MFC, a dock site is not a window: the
// docked panes are children of the frame.
class CDockSite : public CObject {
  DECLARE_DYNAMIC(CDockSite)
  friend class CDockingManager;

public:
  /// Makes the dock site of one side.
  /// @param pManager     the docking manager of the frame.
  /// @param dwAlignment  the side: a CBRS_ALIGN_ value.
  CDockSite(CDockingManager* pManager, DWORD dwAlignment);
  virtual ~CDockSite();

  DWORD GetCurrentAlignment() const { return m_dwAlignment; }
  BOOL IsHorizontal() const { return (m_dwAlignment & CBRS_ORIENT_HORZ) != 0; }
  CDockingManager* GetDockingManager() const { return m_pManager; }
  /// The rows, outermost first (the nearest to the frame's edge).
  const CObList& GetDockSiteRowsList() const { return m_lstDockBarRows; }
  /// The panes of every row, in the same order.
  const CObList& GetPaneList() const { return m_lstControlBars; }
  int GetRowCount() const { return (int)m_lstDockBarRows.GetCount(); }
  /// @return the zero-based index of a row, or -1.
  int FindRowIndex(CDockingPanesRow* pRow) const;
  /// @return TRUE when pRow is the innermost row (the nearest to the
  /// client area).
  BOOL IsLastRow(CDockingPanesRow* pRow) const;
  /// @return the row that holds a pane, or NULL.
  CDockingPanesRow* FindRow(const CBasePane* pBar) const;
  /// @return the docked pane at a screen point, or NULL.
  virtual CBasePane* PaneFromPoint(CPoint pt) const;
  /// The rectangle of the visible rows, in screen coordinates.
  virtual void GetWindowRect(CRect& rect) const;
  /// @return TRUE when one of the rows shows.
  virtual BOOL IsVisible() const;

protected:
  /// Removes every row.
  void RemoveAllRows();
  /// Adds a row after the others.
  /// @param lstBars  the panes of the row, in their order.
  /// @return the new row.
  CDockingPanesRow* AddRow(const CObList& lstBars);

  CDockingManager* m_pManager;
  DWORD m_dwAlignment;
  CObList m_lstDockBarRows;
  CObList m_lstControlBars;
};

#endif  // __AFXDOCKSITE_H__
