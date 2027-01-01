// afxtaskspane.h - CMFCTasksPane, a dockable pane of task groups, as the
// Windows XP Explorer and Office show them: each group has a caption
// that collapses it, and a list of tasks (links that send a command),
// labels, separators, the recent files, or windows of the program's own.
// Groups belong to pages; a navigation row at the top goes back, forward
// and home between the pages the user has seen.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXTASKSPANE_H__
#define __AFXTASKSPANE_H__

#include <afxdockablepane.h>
#include <afxcmn.h>

class CMFCTasksPane;
class CMFCTasksPaneTaskGroup;

class CMFCTasksPanePropertyPage : public CObject {
public:
  CMFCTasksPanePropertyPage(LPCTSTR lpszName, CMFCTasksPane* pTaskPane)
      : m_strName(lpszName != NULL ? lpszName : _T("")), m_pTaskPane(pTaskPane) {}
  CString m_strName;
  CMFCTasksPane* m_pTaskPane;
};

class CMFCTasksPaneTask : public CObject {
public:
  CMFCTasksPaneTask(CMFCTasksPaneTaskGroup* pGroup, LPCTSTR lpszName, int nIcon, UINT uiCommandID,
                    DWORD_PTR dwUserData = 0, HWND hwndTask = NULL, BOOL bAutoDestroyWindow = FALSE,
                    int nWindowHeight = 0);
  virtual ~CMFCTasksPaneTask();

  // A separator has no name, command or window.
  BOOL IsSeparator() const { return m_strName.IsEmpty() && m_uiCommandID == 0 && m_hwndTask == NULL; }
  // A label has a name and no command.
  BOOL IsLabel() const { return m_uiCommandID == 0 && m_hwndTask == NULL && !m_strName.IsEmpty(); }
  void SetACCData(CWnd*, void*) {}

  CMFCTasksPaneTaskGroup* m_pGroup;
  CString m_strName;
  int m_nIcon;
  UINT m_uiCommandID;
  DWORD_PTR m_dwUserData;
  HWND m_hwndTask;
  BOOL m_bAutoDestroyWindow;
  CRect m_rect;
  BOOL m_bVisible, m_bEnabled, m_bIsBold;
  int m_nWindowHeight;
  COLORREF m_clrText, m_clrTextHot;
};

class CMFCTasksPaneTaskGroup : public CObject {
public:
  CMFCTasksPaneTaskGroup(LPCTSTR lpszName, BOOL bIsBottom, BOOL bIsSpecial = FALSE, BOOL bIsCollapsed = FALSE,
                         CMFCTasksPanePropertyPage* pPage = NULL, HICON hIcon = NULL);
  virtual ~CMFCTasksPaneTaskGroup();

  BOOL SetACCData(CWnd*, void*) { return TRUE; }

  CMFCTasksPanePropertyPage* m_pPage;
  CString m_strName;
  CObList m_lstTasks;
  BOOL m_bIsBottom, m_bIsCollapsed, m_bIsSpecial;
  HICON m_hIcon;
  CSize m_sizeIcon;
  CRect m_rect;         // the whole group, in client coordinates
  CRect m_rectGroup;    // its tasks' area
  COLORREF m_clrText, m_clrTextHot;
  // While the group opens or closes: the height of its tasks' area now
  // (-1 when it does not move), and the height when it is open.
  int m_nAnimHeight;
  int m_nOpenHeight;
};

class CMFCTasksPane : public CDockablePane {
  DECLARE_SERIAL(CMFCTasksPane)

public:
  CMFCTasksPane();
  virtual ~CMFCTasksPane();

  // ----- Pages. Page 0 always exists; its name is the pane's caption.
  int AddPage(LPCTSTR lpszPageLabel);
  void RemovePage(int nPageIdx);
  void RemoveAllPages();
  int GetPagesCount() const { return (int)m_lstTasksPanes.GetCount(); }
  void SetActivePage(int nPageIdx);
  int GetActivePage() const;
  void SetCaption(LPCTSTR lpszName);
  void SetPageCaption(int nPageIdx, LPCTSTR lpszName);
  BOOL GetPageByGroup(int nGroup, int& nPage) const;
  void GetPreviousPages(CStringList& lstPrevPages) const;
  void GetNextPages(CStringList& lstNextPages) const;

  // ----- Groups.
  int AddGroup(int nPageIdx, LPCTSTR lpszGroupName, BOOL bBottomLocation = FALSE, BOOL bSpecial = FALSE,
               HICON hIcon = NULL);
  int AddGroup(LPCTSTR lpszGroupName, BOOL bBottomLocation = FALSE, BOOL bSpecial = FALSE, HICON hIcon = NULL) {
    return AddGroup(0, lpszGroupName, bBottomLocation, bSpecial, hIcon);
  }
  void RemoveGroup(int nGroup);
  void RemoveAllGroups(int nPageIdx = 0);
  BOOL SetGroupName(int nGroup, LPCTSTR lpszGroupName);
  BOOL SetGroupTextColor(int nGroup, COLORREF color, COLORREF colorHot = (COLORREF)-1);
  BOOL CollapseGroup(CMFCTasksPaneTaskGroup* pGroup, BOOL bCollapse = TRUE);
  BOOL CollapseGroup(int nGroup, BOOL bCollapse = TRUE) { return CollapseGroup(GetTaskGroup(nGroup), bCollapse); }
  void CollapseAllGroups(BOOL bCollapse = TRUE);
  void CollapseAllGroups(int nPageIdx, BOOL bCollapse);
  CMFCTasksPaneTaskGroup* GetTaskGroup(int nGroup) const;
  BOOL GetGroupLocation(CMFCTasksPaneTaskGroup* pGroup, int& nGroup) const;
  int GetGroupCount() const { return (int)m_lstTaskGroups.GetCount(); }

  // ----- Tasks.
  int AddTask(int nGroup, LPCTSTR lpszTaskName, int nTaskIcon = -1, UINT uiCommandID = 0, DWORD_PTR dwUserData = 0);
  int AddSeparator(int nGroup);
  int AddLabel(int nGroup, LPCTSTR lpszLabelText, int nTaskIcon = -1, BOOL bIsBold = FALSE);
  int AddMRUFilesList(int nGroup, int nMaxFiles = 4);
  int AddWindow(int nGroup, HWND hwndTask, int nWndHeight, BOOL bAutoDestroyWindow = FALSE,
                DWORD_PTR dwUserData = 0);
  BOOL SetWindowHeight(int nGroup, HWND hwndTask, int nWndHeight);
  BOOL SetWindowHeight(HWND hwndTask, int nWndHeight);
  BOOL SetTaskName(int nGroup, int nTask, LPCTSTR lpszTaskName);
  BOOL SetTaskTextColor(int nGroup, int nTask, COLORREF color, COLORREF colorHot = (COLORREF)-1);
  BOOL ShowTask(int nGroup, int nTask, BOOL bShow = TRUE, BOOL bRedraw = TRUE);
  BOOL ShowTaskByCmdId(UINT uiCommandID, BOOL bShow = TRUE, BOOL bRedraw = TRUE);
  BOOL RemoveTask(int nGroup, int nTask, BOOL bRedraw = TRUE);
  void RemoveAllTasks(int nGroup);
  BOOL GetTaskLocation(UINT uiCommandID, int& nGroup, int& nTask) const;
  BOOL GetTaskLocation(HWND hTask, int& nGroup, int& nTask) const;
  CMFCTasksPaneTask* GetTask(int nGroup, int nTask) const;
  int GetTaskCount(int nGroup) const;

  // ----- Icons and the look.
  void SetIconsList(HIMAGELIST hIcons);
  BOOL SetIconsList(UINT uiImageListResID, int cx, COLORREF clrTransparent = RGB(255, 0, 255));
  void EnableNavigationToolbar(BOOL bEnable = TRUE, UINT uiToolbarBmpRes = 0, CSize sizeToolbarImage = CSize(0, 0),
                               CSize sizeToolbarButton = CSize(0, 0));
  BOOL IsNavigationToolbarEnabled() const { return m_bUseNavigationToolbar; }
  void EnableScrollButtons(BOOL bEnable = TRUE) { m_bUseScrollButtons = bEnable; }
  void EnableHistoryMenuButtons(BOOL bEnable = TRUE) { m_bHistoryMenuButtons = bEnable; }
  void EnableAnimation(BOOL bEnable = TRUE) { m_bAnimationEnabled = bEnable; }
  BOOL IsAnimationEnabled() const { return m_bAnimationEnabled; }
  void EnableOffsetCustomControls(BOOL bEnable) { m_bOffsetCustomControls = bEnable; }
  void EnableWrapTasks(BOOL bEnable = TRUE) { m_bWrapTasks = bEnable; }
  void EnableWrapLabels(BOOL bEnable = TRUE) { m_bWrapLabels = bEnable; }

  void SetHorzMargin(int n = -1) { m_nHorzMargin = n; }
  void SetVertMargin(int n = -1) { m_nVertMargin = n; }
  void SetGroupVertOffset(int n = -1) { m_nGroupVertOffset = n; }
  void SetGroupCaptionHeight(int n = -1) { m_nGroupCaptionHeight = n; }
  void SetGroupCaptionHorzOffset(int n = -1) { m_nGroupCaptionHorzOffset = n; }
  void SetGroupCaptionVertOffset(int n = -1) { m_nGroupCaptionVertOffset = n; }
  void SetTasksHorzOffset(int n = -1) { m_nTasksHorzOffset = n; }
  void SetTasksIconHorzOffset(int n = -1) { m_nTasksIconHorzOffset = n; }
  void SetTasksIconVertOffset(int n = -1) { m_nTasksIconVertOffset = n; }
  int GetHorzMargin() const { return m_nHorzMargin >= 0 ? m_nHorzMargin : 12; }
  int GetVertMargin() const { return m_nVertMargin >= 0 ? m_nVertMargin : 12; }
  int GetGroupVertOffset() const { return m_nGroupVertOffset >= 0 ? m_nGroupVertOffset : 15; }
  int GetGroupCaptionHeight() const { return m_nGroupCaptionHeight >= 0 ? m_nGroupCaptionHeight : 25; }
  int GetGroupCaptionHorzOffset() const { return m_nGroupCaptionHorzOffset >= 0 ? m_nGroupCaptionHorzOffset : 13; }
  int GetGroupCaptionVertOffset() const { return m_nGroupCaptionVertOffset >= 0 ? m_nGroupCaptionVertOffset : 7; }
  int GetTasksHorzOffset() const { return m_nTasksHorzOffset >= 0 ? m_nTasksHorzOffset : 12; }
  int GetTasksIconHorzOffset() const { return m_nTasksIconHorzOffset >= 0 ? m_nTasksIconHorzOffset : 5; }
  int GetTasksIconVertOffset() const { return m_nTasksIconVertOffset >= 0 ? m_nTasksIconVertOffset : 4; }
  CImageList* GetIcons() { return &m_lstIcons; }

  // ----- Hit testing and layout.
  CMFCTasksPaneTask* TaskHitTest(CPoint pt) const;
  CMFCTasksPaneTaskGroup* GroupCaptionHitTest(CPoint pt) const;
  // The navigation row's buttons: 0 back, 1 forward, 2 home.
  CRect GetNavigationButtonRect(int nButton) const;
  // The scroll buttons, empty when everything fits: 0 up, 1 down.
  CRect GetScrollButtonRect(int nButton) const { return nButton == 0 ? m_rectScrollUp : m_rectScrollDn; }
  int GetScrollOffset() const { return m_nScrollOffset; }
  void ScrollBy(int nPixels);
  virtual void RecalcLayout(BOOL bRedraw = TRUE);
  virtual void Update();

  // ----- What the user does.
  virtual void OnClickTask(int nGroupNumber, int nTaskNumber, UINT uiCommandID, DWORD_PTR dwUserData);
  virtual void OnPressBackButton();
  virtual void OnPressForwardButton();
  virtual void OnPressHomeButton();
  virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler);

protected:
  virtual void OnFillBackground(CDC* pDC, CRect rectFill);
  virtual void OnDrawTasks(CDC* pDC, CRect rectWorkArea);
  void _SetActivePage(int nPageIdx, BOOL bRecordHistory);
  CMFCTasksPanePropertyPage* _Page(int nPageIdx) const;
  int _PageIndex(CMFCTasksPanePropertyPage* pPage) const;
  int _NavigationHeight() const;
  void _RebuildMRU();

public:
  // TRUE while a group opens or closes with animation.
  BOOL _IsAnimating() const;

protected:
  // Starts a group's animation from its height now.
  void _StartAnimation(CMFCTasksPaneTaskGroup* pGroup);
  afx_msg void OnTimer(UINT_PTR nIDEvent);

  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);
  afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
  afx_msg void OnDestroy();
  DECLARE_MESSAGE_MAP()

  CObList m_lstTasksPanes;   // CMFCTasksPanePropertyPage
  CObList m_lstTaskGroups;   // CMFCTasksPaneTaskGroup, of all pages
  CArray<int, int> m_arrHistoryStack;
  int m_iActivePage;         // the page shown
  int m_iCurrentPage;        // its place in the history
  CImageList m_lstIcons;
  CSize m_sizeIcon;
  BOOL m_bUseNavigationToolbar, m_bUseScrollButtons, m_bHistoryMenuButtons, m_bAnimationEnabled;
  BOOL m_bOffsetCustomControls, m_bWrapTasks, m_bWrapLabels;
  int m_nHorzMargin, m_nVertMargin, m_nGroupVertOffset, m_nGroupCaptionHeight, m_nGroupCaptionHorzOffset,
      m_nGroupCaptionVertOffset, m_nTasksHorzOffset, m_nTasksIconHorzOffset, m_nTasksIconVertOffset;
  int m_nScrollOffset, m_nTotalHeight, m_nMRUGroup, m_nMRUMax;
  CMFCTasksPaneTask* m_pHotTask;
  CMFCTasksPaneTaskGroup* m_pHotGroupCaption;
  int m_nHotNavButton;
  CRect m_rectScrollUp, m_rectScrollDn;
};

#endif  // __AFXTASKSPANE_H__
