// afxpanecontainermanager.h - CPaneContainerManager, the root of the
// tree of CPaneContainer nodes that holds one row of docked panes, and
// the row's default divider. The docking manager makes one for each row
// of resizable panes at each layout.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPANECONTAINERMANAGER_H__
#define __AFXPANECONTAINERMANAGER_H__

#include <afxpanecontainer.h>

class CPaneContainerManager : public CObject {
  DECLARE_DYNCREATE(CPaneContainerManager)
  friend class CDockingManager;

public:
  CPaneContainerManager();
  virtual ~CPaneContainerManager();

  // pParentWnd: the frame. pDefaultSlider: the row's default divider.
  // pContainerRTC: the class of the nodes (CPaneContainer when NULL).
  virtual BOOL Create(CWnd* pParentWnd, CPaneDivider* pDefaultSlider, CRuntimeClass* pContainerRTC = NULL);

  // Adds a pane at the end of the row. pSlider is the divider before it
  // (NULL for the first pane).
  void _AddPane(CDockablePane* pBar, CPaneDivider* pSlider);
  virtual void AddPane(CDockablePane* pControlBarToAdd) { _AddPane(pControlBarToAdd, NULL); }
  void AddPaneToList(CDockablePane* pControlBarToAdd) { m_lstControlBars.AddTail(pControlBarToAdd); }
  // Adds the row's panes and dividers to the lists (either may be NULL).
  void AddPanesToList(CObList* plstControlBars, CObList* plstSliders);
  // Removes the nodes; the panes and the dividers stay.
  void RemoveAllPanesAndPaneDividers();

  // ----- Questions.
  CPaneDivider* GetDefaultPaneDivider() const { return m_pDefaultSlider; }
  virtual CWnd* GetDockSiteFrameWnd() { return m_pDockSite; }
  virtual CBasePane* GetFirstPane() const;
  virtual CWnd* GetFirstVisiblePane() const;
  int GetPaneCount() const { return (int)m_lstControlBars.GetCount(); }
  virtual int GetVisiblePaneCount() const;
  int GetNodeCount() const { return m_pRootContainer != NULL ? m_pRootContainer->GetNodeCount() : 0; }
  int GetTotalRefCount() const { return m_pRootContainer != NULL ? m_pRootContainer->GetTotalReferenceCount() : 0; }
  BOOL IsEmpty() const { return m_lstControlBars.IsEmpty(); }
  BOOL IsAutoHideMode() const { return FALSE; }
  virtual BOOL IsRootPaneContainerVisible() const;
  virtual BOOL DoesContainFloatingPane() { return FALSE; }
  virtual BOOL DoesAllowDynInsertBefore() const { return FALSE; }
  virtual BOOL CanBeAttached() const { return TRUE; }
  CRuntimeClass* GetPaneContainerRTC() const { return m_pContainerRTC; }
  void SetPaneContainerRTC(CRuntimeClass* pContainerRTC) { m_pContainerRTC = pContainerRTC; }
  // The screen rectangle of the row's visible panes.
  virtual void GetWindowRect(CRect& rect) const;
  virtual void GetMinSize(CSize& size);
  // The node that holds pBar; bLeftBar tells its part.
  virtual CPaneContainer* FindPaneContainer(CDockablePane* pBar, BOOL& bLeftBar);
  CDockablePane* FindTabbedPane(UINT nID);
  CPaneContainer* GetRootContainer() const { return m_pRootContainer; }

  // ----- Moving a divider.
  // How far pSlider can move: nMinOffset and nMaxOffset, in pixels
  // across it, and the step (1).
  virtual void GetMinMaxOffset(CPaneDivider* pSlider, int& nMinOffset, int& nMaxOffset, int& nStep);
  // Moves pSlider by nOffset pixels across it, and resizes the panes.
  // Returns the offset that it moved. uFlags and hdwp are not used.
  virtual int OnPaneDividerMove(CPaneDivider* pSlider, UINT uFlags, int nOffset, HDWP& hdwp);

  virtual void Serialize(CArchive& ar);

protected:
  // The depth of the row: the panes' size across it.
  int _Depth() const;
  // The side of the frame that the row is on (a CBRS_ALIGN_ value).
  DWORD _Side() const;

  CWnd* m_pDockSite;
  CPaneDivider* m_pDefaultSlider;
  CRuntimeClass* m_pContainerRTC;
  CPaneContainer* m_pRootContainer;
  CPaneContainer* m_pLastContainer;  // where the next pane goes
  CObList m_lstControlBars;
  CObList m_lstSliders;
};

#endif  // __AFXPANECONTAINERMANAGER_H__
