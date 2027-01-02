// afxpanecontainer.h - CPaneContainer, a node of the tree that holds a
// row of docked panes: two panes, two nodes, or one of each, and the
// divider between them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPANECONTAINER_H__
#define __AFXPANECONTAINER_H__

#include <afxwin.h>

class CBasePane;
class CPane;
class CDockablePane;
class CPaneDivider;
class CPaneContainerManager;

class CPaneContainer : public CObject {
  DECLARE_DYNAMIC(CPaneContainer)
  friend class CPaneContainerManager;

public:
  CPaneContainer(CPaneContainerManager* pManager = NULL, CDockablePane* pLeftBar = NULL,
                 CDockablePane* pRightBar = NULL, CPaneDivider* pSlider = NULL);
  virtual ~CPaneContainer();

  // ----- The node's parts. "Left" is the first part along the row.
  const CDockablePane* GetLeftPane() const { return m_pBarLeftTop; }
  const CDockablePane* GetRightPane() const { return m_pBarRightBottom; }
  const CPaneContainer* GetLeftPaneContainer() const { return m_pLeftContainer; }
  const CPaneContainer* GetRightPaneContainer() const { return m_pRightContainer; }
  const CPaneDivider* GetPaneDivider() const { return m_pSlider; }
  CPaneContainer* GetParentPaneContainer() const { return m_pParentContainer; }
  void SetPane(CDockablePane* pBar, BOOL bLeft);
  void SetPaneContainer(CPaneContainer* pContainer, BOOL bLeft);
  void SetPaneDivider(CPaneDivider* pSlider) { m_pSlider = pSlider; }
  void SetParentPaneContainer(CPaneContainer* p) { m_pParentContainer = p; }
  // Puts pBar in the first empty part; returns it, or NULL when both are full.
  CDockablePane* AddPane(CDockablePane* pBar);
  // Puts pContainer in the right (bRightNodeNew) or the left part.
  BOOL AddSubPaneContainer(CPaneContainer* pContainer, BOOL bRightNodeNew);

  // ----- Questions.
  // The panes and nodes under this node, with it.
  int GetNodeCount() const;
  BOOL IsEmpty() const;
  BOOL IsVisible() const;
  BOOL IsLeftPane(CDockablePane* pBar) const { return pBar != NULL && pBar == m_pBarLeftTop; }
  BOOL IsLeftPaneContainer() const;
  BOOL IsLeftPartEmpty(BOOL bCheckVisibility = FALSE) const;
  BOOL IsRightPartEmpty(BOOL bCheckVisibility = FALSE) const;
  BOOL IsDisposed() const { return m_bDisposed; }
  // The screen rectangle of the node's visible panes.
  virtual void GetWindowRect(CRect& rect, BOOL bIgnoreVisibility = FALSE) const;
  virtual void GetMinSize(CSize& size) const;
  // The share of the row, in percent, that the node's left part had.
  int GetRecentPercent() { return m_nRecentPercent; }
  void SetRecentPercent(int nRecentPercent) { m_nRecentPercent = nRecentPercent; }
  // The node that holds pObject (a pane or a divider), or NULL.
  CPaneContainer* FindSubPaneContainer(const CObject* pObject);
  CDockablePane* FindTabbedPane(UINT nID);

  // ----- The reference count of the node.
  void AddRef() { m_dwRefCount++; }
  DWORD Release();
  LONG GetRefCount() { return (LONG)m_dwRefCount; }
  int GetTotalReferenceCount() const;

  virtual void Serialize(CArchive& ar);

protected:
  // Adds the node's panes and dividers to the lists, in order.
  void _Collect(CObList* plstBars, CObList* plstSliders) const;

  CPaneContainerManager* m_pContainerManager;
  CDockablePane* m_pBarLeftTop;
  CDockablePane* m_pBarRightBottom;
  CPaneContainer* m_pLeftContainer;
  CPaneContainer* m_pRightContainer;
  CPaneContainer* m_pParentContainer;
  CPaneDivider* m_pSlider;
  int m_nRecentPercent;
  DWORD m_dwRefCount;
  BOOL m_bDisposed;
};

#endif  // __AFXPANECONTAINER_H__
