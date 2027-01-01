// fptasks.cpp - CMFCTasksPane: pages of collapsible task groups, with
// tasks, labels, separators, the recent files and windows, a navigation
// row and scroll buttons.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxtaskspane.h>
#include <afxvisualmanager.h>
#include <afxdrawmanager.h>

#ifndef WM_MOUSELEAVE
#define WM_MOUSELEAVE 0x02A3
#endif
#ifndef IDC_HAND
#define IDC_HAND MAKEINTRESOURCE(32649)
#endif

// The height of the navigation row and of a scroll button.
enum { kTasksNavHeight = 24, kTasksScrollButton = 14, kTasksScrollStep = 24 };

// ---------------------------------------------------------------------
// The visual manager's parts for tasks panes

void CMFCVisualManager::OnFillTasksPaneBackground(CDC* pDC, CRect rectWorkArea) {
  // A soft gradient of the look's face color.
  CDrawingManager dm(*pDC);
  COLORREF clrFace = m_bFlat ? m_clrFace : afxGlobalData.clrBarFace;
  dm.FillGradient(rectWorkArea, CDrawingManager::ColorMakeDarker(clrFace, .08), CDrawingManager::ColorMakeLighter(clrFace, .3), TRUE);
}

void CMFCVisualManager::OnDrawTasksGroupCaption(CDC* pDC, CMFCTasksPaneTaskGroup* pGroup, BOOL bIsHighlighted,
                                                BOOL, BOOL bCanCollapse) {
  CRect rect = pGroup->m_rect;
  CDrawingManager dm(*pDC);
  COLORREF clrDark = pGroup->m_bIsSpecial ? afxGlobalData.clrActiveCaption : afxGlobalData.clrBarShadow;
  COLORREF clrLight = pGroup->m_bIsSpecial ? afxGlobalData.clrActiveCaptionGradient : afxGlobalData.clrBarHilite;
  dm.FillGradient(rect, clrLight, clrDark, FALSE);
  // The icon, then the name.
  CRect rectText = rect;
  rectText.left += 8;
  if (pGroup->m_hIcon != NULL) {
    int cy = min(pGroup->m_sizeIcon.cy, rect.Height());
    ::DrawIconEx(pDC->m_hDC, rect.left + 4, rect.bottom - cy, pGroup->m_hIcon, pGroup->m_sizeIcon.cx, cy, 0, NULL,
                 DI_NORMAL);
    rectText.left = rect.left + 8 + pGroup->m_sizeIcon.cx;
  }
  COLORREF clrText = pGroup->m_bIsSpecial ? afxGlobalData.clrCaptionText : afxGlobalData.clrBarText;
  if (pGroup->m_clrText != (COLORREF)-1) clrText = pGroup->m_clrText;
  if (bIsHighlighted)
    clrText = pGroup->m_clrTextHot != (COLORREF)-1 ? pGroup->m_clrTextHot : (pGroup->m_bIsSpecial ? afxGlobalData.clrCaptionText : afxGlobalData.clrHotText);
  CRect rectChevron(rect.right - rect.Height(), rect.top, rect.right, rect.bottom);
  if (bCanCollapse) rectText.right = rectChevron.left;
  CFont* pOld = pDC->SelectObject(&afxGlobalData.fontBold);
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(clrText);
  pDC->DrawText(pGroup->m_strName, rectText, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
  pDC->SelectObject(pOld);
  if (!bCanCollapse) return;
  // The chevron: a double caret, up when open and down when collapsed.
  CPoint c = rectChevron.CenterPoint();
  CPen pen(PS_SOLID, 1, clrText);
  CPen* pOldPen = pDC->SelectObject(&pen);
  for (int k = 0; k < 2; k++) {
    int y = c.y - 3 + k * 4, d = pGroup->m_bIsCollapsed ? 1 : -1;
    for (int t = 0; t < 2; t++) {
      pDC->MoveTo(c.x - 3, y + t - d * 1);
      pDC->LineTo(c.x, y + t + d * 2);
      pDC->LineTo(c.x + 4, y + t - d * 2);
    }
  }
  pDC->SelectObject(pOldPen);
}

void CMFCVisualManager::OnFillTasksGroupInterior(CDC* pDC, CRect rect, BOOL bSpecial) {
  pDC->FillSolidRect(rect, bSpecial ? CDrawingManager::ColorMakePale(afxGlobalData.clrActiveCaption, .94)
                                    : CDrawingManager::ColorMakeLighter(afxGlobalData.clrBarFace, .5));
}

void CMFCVisualManager::OnDrawTasksGroupAreaBorder(CDC* pDC, CRect rect, BOOL bSpecial, BOOL bNoTitle) {
  CPen pen(PS_SOLID, 1, bSpecial ? afxGlobalData.clrActiveCaption : afxGlobalData.clrBarShadow);
  CPen* pOld = pDC->SelectObject(&pen);
  pDC->MoveTo(rect.left, bNoTitle ? rect.top : rect.top - 1);
  pDC->LineTo(rect.left, rect.bottom - 1);
  pDC->LineTo(rect.right - 1, rect.bottom - 1);
  pDC->LineTo(rect.right - 1, bNoTitle ? rect.top - 1 : rect.top - 2);
  if (bNoTitle) pDC->LineTo(rect.left, rect.top);
  pDC->SelectObject(pOld);
}

void CMFCVisualManager::OnDrawTask(CDC* pDC, CMFCTasksPaneTask* pTask, CImageList* pIcons, BOOL bIsHighlighted,
                                   BOOL) {
  CRect rect = pTask->m_rect;
  if (pTask->IsSeparator()) {
    int y = rect.CenterPoint().y;
    pDC->FillSolidRect(rect.left, y, rect.Width(), 1, afxGlobalData.clrBarShadow);
    return;
  }
  // The icon at the left.
  CRect rectText = rect;
  if (pTask->m_nIcon >= 0 && pIcons != NULL && pIcons->GetSafeHandle() != NULL) {
    int cx = 16, cy = 16;
    ::ImageList_GetIconSize(pIcons->GetSafeHandle(), &cx, &cy);
    pIcons->Draw(pDC, pTask->m_nIcon, CPoint(rect.left, rect.top + (rect.Height() - cy) / 2), ILD_TRANSPARENT);
    rectText.left += cx + 5;
  }
  BOOL bLink = !pTask->IsLabel();
  COLORREF clr = pTask->m_clrText != (COLORREF)-1 ? pTask->m_clrText
                                                  : (bLink ? afxGlobalData.clrHotLinkNormalText : afxGlobalData.clrBarText);
  if (!pTask->m_bEnabled) clr = afxGlobalData.clrGrayedText;
  if (bIsHighlighted && pTask->m_bEnabled)
    clr = pTask->m_clrTextHot != (COLORREF)-1 ? pTask->m_clrTextHot : afxGlobalData.clrHotLinkHoveredText;
  CFont* pFont = pTask->m_bIsBold ? &afxGlobalData.fontBold
                                  : (bIsHighlighted && bLink && pTask->m_bEnabled ? &afxGlobalData.fontUnderline
                                                                                  : &afxGlobalData.fontRegular);
  CFont* pOld = pDC->SelectObject(pFont);
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(clr);
  pDC->DrawText(pTask->m_strName, rectText, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
  pDC->SelectObject(pOld);
}

// ---------------------------------------------------------------------
// Tasks, groups and pages

CMFCTasksPaneTask::CMFCTasksPaneTask(CMFCTasksPaneTaskGroup* pGroup, LPCTSTR lpszName, int nIcon, UINT uiCommandID,
                                     DWORD_PTR dwUserData, HWND hwndTask, BOOL bAutoDestroyWindow, int nWindowHeight)
    : m_pGroup(pGroup), m_strName(lpszName != NULL ? lpszName : _T("")), m_nIcon(nIcon), m_uiCommandID(uiCommandID),
      m_dwUserData(dwUserData), m_hwndTask(hwndTask), m_bAutoDestroyWindow(bAutoDestroyWindow),
      m_rect(0, 0, 0, 0), m_bVisible(TRUE), m_bEnabled(TRUE), m_bIsBold(FALSE), m_nWindowHeight(nWindowHeight),
      m_clrText((COLORREF)-1), m_clrTextHot((COLORREF)-1) {}

CMFCTasksPaneTask::~CMFCTasksPaneTask() {
  if (m_bAutoDestroyWindow && m_hwndTask != NULL && ::IsWindow(m_hwndTask)) ::DestroyWindow(m_hwndTask);
}

CMFCTasksPaneTaskGroup::CMFCTasksPaneTaskGroup(LPCTSTR lpszName, BOOL bIsBottom, BOOL bIsSpecial, BOOL bIsCollapsed,
                                               CMFCTasksPanePropertyPage* pPage, HICON hIcon)
    : m_pPage(pPage), m_strName(lpszName != NULL ? lpszName : _T("")), m_bIsBottom(bIsBottom),
      m_bIsCollapsed(bIsCollapsed), m_bIsSpecial(bIsSpecial), m_hIcon(hIcon), m_sizeIcon(0, 0), m_rect(0, 0, 0, 0),
      m_rectGroup(0, 0, 0, 0), m_clrText((COLORREF)-1), m_clrTextHot((COLORREF)-1), m_nAnimHeight(-1),
      m_nOpenHeight(0) {
  if (hIcon != NULL) m_sizeIcon = CSize(::GetSystemMetrics(SM_CXICON), ::GetSystemMetrics(SM_CYICON));
}

CMFCTasksPaneTaskGroup::~CMFCTasksPaneTaskGroup() {
  while (!m_lstTasks.IsEmpty()) delete m_lstTasks.RemoveHead();
}

// A command UI for a task: its handler can disable it or rename it.
class CMFCTasksPaneCmdUI_ : public CCmdUI {
public:
  CMFCTasksPaneTask* m_pTask;
  BOOL m_bChanged;
  CMFCTasksPaneCmdUI_() : m_pTask(NULL), m_bChanged(FALSE) {}
  virtual void Enable(BOOL bOn) {
    m_bEnableChanged = TRUE;
    if (m_pTask->m_bEnabled != bOn) m_pTask->m_bEnabled = bOn, m_bChanged = TRUE;
  }
  virtual void SetCheck(int) {}
  virtual void SetRadio(BOOL) {}
  virtual void SetText(LPCTSTR lpszText) {
    if (m_pTask->m_strName != lpszText) m_pTask->m_strName = lpszText, m_bChanged = TRUE;
  }
};

// ---------------------------------------------------------------------
// CMFCTasksPane

IMPLEMENT_SERIAL(CMFCTasksPane, CDockablePane, VERSIONABLE_SCHEMA | 1)

BEGIN_MESSAGE_MAP(CMFCTasksPane, CDockablePane)
  ON_WM_CREATE()
  ON_WM_PAINT()
  ON_WM_ERASEBKGND()
  ON_WM_SIZE()
  ON_WM_MOUSEMOVE()
  ON_WM_LBUTTONDOWN()
  ON_WM_LBUTTONUP()
  ON_WM_SETCURSOR()
  ON_WM_MOUSEWHEEL()
  ON_WM_DESTROY()
  ON_WM_TIMER()
  ON_MESSAGE(WM_MOUSELEAVE, OnMouseLeave)
END_MESSAGE_MAP()

// The animation: a timer moves each moving group's height a step at a
// time to 0 (closed) or to its open height.
enum { kTasksAnimTimer = 0x7A5C, kTasksAnimElapse = 15, kTasksAnimSteps = 8 };

CMFCTasksPane::CMFCTasksPane()
    : m_iActivePage(0), m_iCurrentPage(0), m_sizeIcon(0, 0), m_bUseNavigationToolbar(FALSE),
      m_bUseScrollButtons(TRUE), m_bHistoryMenuButtons(FALSE), m_bAnimationEnabled(TRUE),
      m_bOffsetCustomControls(TRUE), m_bWrapTasks(FALSE), m_bWrapLabels(TRUE), m_nHorzMargin(-1), m_nVertMargin(-1),
      m_nGroupVertOffset(-1), m_nGroupCaptionHeight(-1), m_nGroupCaptionHorzOffset(-1), m_nGroupCaptionVertOffset(-1),
      m_nTasksHorzOffset(-1), m_nTasksIconHorzOffset(-1), m_nTasksIconVertOffset(-1), m_nScrollOffset(0),
      m_nTotalHeight(0), m_nMRUGroup(-1), m_nMRUMax(4), m_pHotTask(NULL), m_pHotGroupCaption(NULL),
      m_nHotNavButton(-1), m_rectScrollUp(0, 0, 0, 0), m_rectScrollDn(0, 0, 0, 0) {
  // Page 0, whose name is the pane's caption.
  m_lstTasksPanes.AddTail(new CMFCTasksPanePropertyPage(_T(""), this));
  m_arrHistoryStack.Add(0);
}

CMFCTasksPane::~CMFCTasksPane() {
  while (!m_lstTaskGroups.IsEmpty()) delete m_lstTaskGroups.RemoveHead();
  while (!m_lstTasksPanes.IsEmpty()) delete m_lstTasksPanes.RemoveHead();
}

int CMFCTasksPane::OnCreate(LPCREATESTRUCT lpCreateStruct) {
  if (CDockablePane::OnCreate(lpCreateStruct) == -1) return -1;
  CString strCaption;
  GetWindowText(strCaption);
  _Page(0)->m_strName = strCaption;
  return 0;
}

void CMFCTasksPane::OnDestroy() {
  KillTimer(kTasksAnimTimer);
  // The windows the pane owns go with it.
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    for (POSITION p = pGroup->m_lstTasks.GetHeadPosition(); p != NULL;) {
      CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(p);
      if (pTask->m_bAutoDestroyWindow && pTask->m_hwndTask != NULL && ::IsWindow(pTask->m_hwndTask)) {
        ::DestroyWindow(pTask->m_hwndTask);
        pTask->m_hwndTask = NULL;
      }
    }
  }
  CDockablePane::OnDestroy();
}

CMFCTasksPanePropertyPage* CMFCTasksPane::_Page(int nPageIdx) const {
  POSITION pos = nPageIdx >= 0 ? m_lstTasksPanes.FindIndex(nPageIdx) : NULL;
  return pos != NULL ? (CMFCTasksPanePropertyPage*)m_lstTasksPanes.GetAt(pos) : NULL;
}

int CMFCTasksPane::_PageIndex(CMFCTasksPanePropertyPage* pPage) const {
  int i = 0;
  for (POSITION pos = m_lstTasksPanes.GetHeadPosition(); pos != NULL; i++)
    if (m_lstTasksPanes.GetNext(pos) == pPage) return i;
  return -1;
}

// ----- Pages

int CMFCTasksPane::AddPage(LPCTSTR lpszPageLabel) {
  m_lstTasksPanes.AddTail(new CMFCTasksPanePropertyPage(lpszPageLabel, this));
  return GetPagesCount() - 1;
}

/// Removes a page and its groups. Page 0 stays.
void CMFCTasksPane::RemovePage(int nPageIdx) {
  if (nPageIdx <= 0) return;
  CMFCTasksPanePropertyPage* pPage = _Page(nPageIdx);
  if (pPage == NULL) return;
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    POSITION posCur = pos;
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    if (pGroup->m_pPage == pPage) {
      m_lstTaskGroups.RemoveAt(posCur);
      delete pGroup;
    }
  }
  m_lstTasksPanes.RemoveAt(m_lstTasksPanes.Find(pPage));
  delete pPage;
  // The history forgets the page; the pages after it move down.
  CArray<int, int> arHistory;
  for (int i = 0; i < m_arrHistoryStack.GetSize(); i++) {
    int n = m_arrHistoryStack[i];
    if (n == nPageIdx) continue;
    arHistory.Add(n > nPageIdx ? n - 1 : n);
  }
  if (arHistory.GetSize() == 0) arHistory.Add(0);
  m_arrHistoryStack.Copy(arHistory);
  m_iCurrentPage = min(m_iCurrentPage, (int)m_arrHistoryStack.GetSize() - 1);
  _SetActivePage(m_arrHistoryStack[m_iCurrentPage], FALSE);
}

void CMFCTasksPane::RemoveAllPages() {
  while (GetPagesCount() > 1) RemovePage(GetPagesCount() - 1);
}

int CMFCTasksPane::GetActivePage() const { return m_iActivePage; }

void CMFCTasksPane::SetActivePage(int nPageIdx) { _SetActivePage(nPageIdx, TRUE); }

/// Shows a page; with bRecordHistory the page goes on the history, after
/// the current place (what was forward of it goes).
void CMFCTasksPane::_SetActivePage(int nPageIdx, BOOL bRecordHistory) {
  if (_Page(nPageIdx) == NULL) return;
  if (bRecordHistory && nPageIdx != m_iActivePage) {
    m_arrHistoryStack.SetSize(m_iCurrentPage + 1);
    m_arrHistoryStack.Add(nPageIdx);
    m_iCurrentPage = (int)m_arrHistoryStack.GetSize() - 1;
  }
  m_iActivePage = nPageIdx;
  m_nScrollOffset = 0;
  m_pHotTask = NULL;
  m_pHotGroupCaption = NULL;
  // The caption names the page (page 0's name is the pane's).
  if (m_hWnd != NULL) {
    CString strCaption = _Page(nPageIdx)->m_strName;
    if (!strCaption.IsEmpty() || nPageIdx == 0) {
      CString strOld;
      GetWindowText(strOld);
      if (strOld != strCaption) CWnd::SetWindowText(strCaption);
    }
  }
  RecalcLayout();
}

void CMFCTasksPane::SetCaption(LPCTSTR lpszName) {
  _Page(0)->m_strName = lpszName != NULL ? lpszName : _T("");
  if (m_hWnd != NULL && m_iActivePage == 0) CWnd::SetWindowText(_Page(0)->m_strName);
}

void CMFCTasksPane::SetPageCaption(int nPageIdx, LPCTSTR lpszName) {
  CMFCTasksPanePropertyPage* pPage = _Page(nPageIdx);
  if (pPage == NULL) return;
  pPage->m_strName = lpszName != NULL ? lpszName : _T("");
  if (m_hWnd != NULL && m_iActivePage == nPageIdx) CWnd::SetWindowText(pPage->m_strName);
}

BOOL CMFCTasksPane::GetPageByGroup(int nGroup, int& nPage) const {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  if (pGroup == NULL) return FALSE;
  nPage = _PageIndex(pGroup->m_pPage);
  return nPage >= 0;
}

void CMFCTasksPane::GetPreviousPages(CStringList& lstPrevPages) const {
  lstPrevPages.RemoveAll();
  for (int i = m_iCurrentPage - 1; i >= 0; i--) lstPrevPages.AddTail(_Page(m_arrHistoryStack[i])->m_strName);
}

void CMFCTasksPane::GetNextPages(CStringList& lstNextPages) const {
  lstNextPages.RemoveAll();
  for (int i = m_iCurrentPage + 1; i < m_arrHistoryStack.GetSize(); i++)
    lstNextPages.AddTail(_Page(m_arrHistoryStack[i])->m_strName);
}

void CMFCTasksPane::OnPressBackButton() {
  if (m_iCurrentPage <= 0) return;
  m_iCurrentPage--;
  _SetActivePage(m_arrHistoryStack[m_iCurrentPage], FALSE);
}

void CMFCTasksPane::OnPressForwardButton() {
  if (m_iCurrentPage >= m_arrHistoryStack.GetSize() - 1) return;
  m_iCurrentPage++;
  _SetActivePage(m_arrHistoryStack[m_iCurrentPage], FALSE);
}

void CMFCTasksPane::OnPressHomeButton() { _SetActivePage(0, TRUE); }

// ----- Groups

int CMFCTasksPane::AddGroup(int nPageIdx, LPCTSTR lpszGroupName, BOOL bBottomLocation, BOOL bSpecial, HICON hIcon) {
  CMFCTasksPanePropertyPage* pPage = _Page(nPageIdx);
  if (pPage == NULL) return -1;
  m_lstTaskGroups.AddTail(new CMFCTasksPaneTaskGroup(lpszGroupName, bBottomLocation, bSpecial, FALSE, pPage, hIcon));
  RecalcLayout();
  return GetGroupCount() - 1;
}

void CMFCTasksPane::RemoveGroup(int nGroup) {
  POSITION pos = nGroup >= 0 ? m_lstTaskGroups.FindIndex(nGroup) : NULL;
  if (pos == NULL) return;
  CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetAt(pos);
  m_lstTaskGroups.RemoveAt(pos);
  if (m_pHotGroupCaption == pGroup) m_pHotGroupCaption = NULL;
  if (m_pHotTask != NULL && m_pHotTask->m_pGroup == pGroup) m_pHotTask = NULL;
  if (m_nMRUGroup == nGroup) m_nMRUGroup = -1;
  else if (m_nMRUGroup > nGroup) m_nMRUGroup--;
  delete pGroup;
  RecalcLayout();
}

void CMFCTasksPane::RemoveAllGroups(int nPageIdx) {
  CMFCTasksPanePropertyPage* pPage = _Page(nPageIdx);
  for (int i = GetGroupCount() - 1; i >= 0; i--)
    if (GetTaskGroup(i)->m_pPage == pPage) RemoveGroup(i);
}

BOOL CMFCTasksPane::SetGroupName(int nGroup, LPCTSTR lpszGroupName) {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  if (pGroup == NULL) return FALSE;
  pGroup->m_strName = lpszGroupName != NULL ? lpszGroupName : _T("");
  RecalcLayout();
  return TRUE;
}

BOOL CMFCTasksPane::SetGroupTextColor(int nGroup, COLORREF color, COLORREF colorHot) {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  if (pGroup == NULL) return FALSE;
  pGroup->m_clrText = color;
  pGroup->m_clrTextHot = colorHot;
  if (m_hWnd != NULL) Invalidate();
  return TRUE;
}

/// Collapses a group to its caption, or opens it. A group without a
/// caption cannot collapse.
BOOL CMFCTasksPane::CollapseGroup(CMFCTasksPaneTaskGroup* pGroup, BOOL bCollapse) {
  if (pGroup == NULL || pGroup->m_strName.IsEmpty()) return FALSE;
  if (pGroup->m_bIsCollapsed == bCollapse) return TRUE;
  pGroup->m_bIsCollapsed = bCollapse;
  _StartAnimation(pGroup);
  RecalcLayout();
  return TRUE;
}

/// Starts the animation of a group whose state changed, when the pane
/// shows it and animation is on.
/// @param pGroup the group; its m_bIsCollapsed is the new state.
void CMFCTasksPane::_StartAnimation(CMFCTasksPaneTaskGroup* pGroup) {
  if (!m_bAnimationEnabled || m_hWnd == NULL || !IsWindowVisible() || pGroup->m_pPage != _Page(m_iActivePage)) {
    pGroup->m_nAnimHeight = -1;
    return;
  }
  if (pGroup->m_nAnimHeight < 0)
    pGroup->m_nAnimHeight = pGroup->m_bIsCollapsed ? pGroup->m_rectGroup.Height() : 0;
  SetTimer(kTasksAnimTimer, kTasksAnimElapse, NULL);
}

BOOL CMFCTasksPane::_IsAnimating() const {
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;)
    if (((CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos))->m_nAnimHeight >= 0) return TRUE;
  return FALSE;
}

void CMFCTasksPane::OnTimer(UINT_PTR nIDEvent) {
  if (nIDEvent != kTasksAnimTimer) {
    CDockablePane::OnTimer(nIDEvent);
    return;
  }
  CMFCTasksPanePropertyPage* pPage = _Page(m_iActivePage);
  BOOL bMoving = FALSE;
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    if (pGroup->m_nAnimHeight < 0) continue;
    int nTarget = pGroup->m_bIsCollapsed ? 0 : pGroup->m_nOpenHeight;
    int nStep = max(2, pGroup->m_nOpenHeight / kTasksAnimSteps);
    int nNew = pGroup->m_nAnimHeight < nTarget ? min(nTarget, pGroup->m_nAnimHeight + nStep)
                                               : max(nTarget, pGroup->m_nAnimHeight - nStep);
    // A group of another page stops at once.
    if (nNew == nTarget || pGroup->m_pPage != pPage)
      pGroup->m_nAnimHeight = -1;
    else {
      pGroup->m_nAnimHeight = nNew;
      bMoving = TRUE;
    }
  }
  if (!bMoving) KillTimer(kTasksAnimTimer);
  RecalcLayout();
  UpdateWindow();
}

void CMFCTasksPane::CollapseAllGroups(BOOL bCollapse) { CollapseAllGroups(m_iActivePage, bCollapse); }

void CMFCTasksPane::CollapseAllGroups(int nPageIdx, BOOL bCollapse) {
  CMFCTasksPanePropertyPage* pPage = _Page(nPageIdx);
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    if (pGroup->m_pPage == pPage && !pGroup->m_strName.IsEmpty()) {
      pGroup->m_bIsCollapsed = bCollapse;
      pGroup->m_nAnimHeight = -1;
    }
  }
  RecalcLayout();
}

CMFCTasksPaneTaskGroup* CMFCTasksPane::GetTaskGroup(int nGroup) const {
  POSITION pos = nGroup >= 0 ? m_lstTaskGroups.FindIndex(nGroup) : NULL;
  return pos != NULL ? (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetAt(pos) : NULL;
}

BOOL CMFCTasksPane::GetGroupLocation(CMFCTasksPaneTaskGroup* pGroup, int& nGroup) const {
  nGroup = 0;
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL; nGroup++)
    if (m_lstTaskGroups.GetNext(pos) == pGroup) return TRUE;
  nGroup = -1;
  return FALSE;
}

// ----- Tasks

int CMFCTasksPane::AddTask(int nGroup, LPCTSTR lpszTaskName, int nTaskIcon, UINT uiCommandID, DWORD_PTR dwUserData) {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  if (pGroup == NULL) return -1;
  pGroup->m_lstTasks.AddTail(new CMFCTasksPaneTask(pGroup, lpszTaskName, nTaskIcon, uiCommandID, dwUserData));
  RecalcLayout();
  return (int)pGroup->m_lstTasks.GetCount() - 1;
}

int CMFCTasksPane::AddSeparator(int nGroup) { return AddTask(nGroup, NULL, -1, 0); }

int CMFCTasksPane::AddLabel(int nGroup, LPCTSTR lpszLabelText, int nTaskIcon, BOOL bIsBold) {
  int nTask = AddTask(nGroup, lpszLabelText, nTaskIcon, 0);
  if (nTask >= 0) GetTask(nGroup, nTask)->m_bIsBold = bIsBold;
  return nTask;
}

/// Adds the application's recent files to a group, as tasks that send
/// ID_FILE_MRU_FILE1 and the commands after it. The list follows the
/// application's as the pane updates.
int CMFCTasksPane::AddMRUFilesList(int nGroup, int nMaxFiles) {
  if (GetTaskGroup(nGroup) == NULL) return -1;
  m_nMRUGroup = nGroup;
  m_nMRUMax = nMaxFiles;
  _RebuildMRU();
  return GetTaskCount(nGroup) - 1;
}

/// Puts the recent files in the group that shows them.
void CMFCTasksPane::_RebuildMRU() {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(m_nMRUGroup);
  if (pGroup == NULL) return;
  // The old file tasks go.
  for (POSITION pos = pGroup->m_lstTasks.GetHeadPosition(); pos != NULL;) {
    POSITION posCur = pos;
    CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(pos);
    if (pTask->m_uiCommandID >= ID_FILE_MRU_FILE1 && pTask->m_uiCommandID <= ID_FILE_MRU_FILE16) {
      if (m_pHotTask == pTask) m_pHotTask = NULL;
      pGroup->m_lstTasks.RemoveAt(posCur);
      delete pTask;
    }
  }
  CWinApp* pApp = AfxGetApp();
  CRecentFileList* pList = pApp != NULL ? pApp->m_pRecentFileList : NULL;
  if (pList == NULL) return;
  TCHAR szCurDir[MAX_PATH];
  int nCurDir = (int)::GetCurrentDirectory(MAX_PATH, szCurDir);
  for (int i = 0; i < pList->GetSize() && i < m_nMRUMax; i++) {
    CString strName;
    if (!pList->GetDisplayName(strName, i, szCurDir, nCurDir, TRUE)) continue;
    pGroup->m_lstTasks.AddTail(new CMFCTasksPaneTask(pGroup, strName, -1, ID_FILE_MRU_FILE1 + i));
  }
}

/// Puts a window of the program's in a group, nWndHeight pixels high.
int CMFCTasksPane::AddWindow(int nGroup, HWND hwndTask, int nWndHeight, BOOL bAutoDestroyWindow,
                             DWORD_PTR dwUserData) {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  if (pGroup == NULL || hwndTask == NULL) return -1;
  pGroup->m_lstTasks.AddTail(
      new CMFCTasksPaneTask(pGroup, NULL, -1, 0, dwUserData, hwndTask, bAutoDestroyWindow, nWndHeight));
  RecalcLayout();
  return (int)pGroup->m_lstTasks.GetCount() - 1;
}

BOOL CMFCTasksPane::SetWindowHeight(int nGroup, HWND hwndTask, int nWndHeight) {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  if (pGroup == NULL) return FALSE;
  for (POSITION pos = pGroup->m_lstTasks.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(pos);
    if (pTask->m_hwndTask == hwndTask) {
      pTask->m_nWindowHeight = nWndHeight;
      RecalcLayout();
      return TRUE;
    }
  }
  return FALSE;
}

BOOL CMFCTasksPane::SetWindowHeight(HWND hwndTask, int nWndHeight) {
  int nGroup, nTask;
  return GetTaskLocation(hwndTask, nGroup, nTask) && SetWindowHeight(nGroup, hwndTask, nWndHeight);
}

BOOL CMFCTasksPane::SetTaskName(int nGroup, int nTask, LPCTSTR lpszTaskName) {
  CMFCTasksPaneTask* pTask = GetTask(nGroup, nTask);
  if (pTask == NULL) return FALSE;
  pTask->m_strName = lpszTaskName != NULL ? lpszTaskName : _T("");
  if (m_hWnd != NULL) Invalidate();
  return TRUE;
}

BOOL CMFCTasksPane::SetTaskTextColor(int nGroup, int nTask, COLORREF color, COLORREF colorHot) {
  CMFCTasksPaneTask* pTask = GetTask(nGroup, nTask);
  if (pTask == NULL) return FALSE;
  pTask->m_clrText = color;
  pTask->m_clrTextHot = colorHot;
  if (m_hWnd != NULL) Invalidate();
  return TRUE;
}

BOOL CMFCTasksPane::ShowTask(int nGroup, int nTask, BOOL bShow, BOOL bRedraw) {
  CMFCTasksPaneTask* pTask = GetTask(nGroup, nTask);
  if (pTask == NULL) return FALSE;
  if (pTask->m_bVisible != bShow) {
    pTask->m_bVisible = bShow;
    if (m_pHotTask == pTask) m_pHotTask = NULL;
    RecalcLayout(bRedraw);
  }
  return TRUE;
}

BOOL CMFCTasksPane::ShowTaskByCmdId(UINT uiCommandID, BOOL bShow, BOOL bRedraw) {
  int nGroup, nTask;
  return GetTaskLocation(uiCommandID, nGroup, nTask) && ShowTask(nGroup, nTask, bShow, bRedraw);
}

BOOL CMFCTasksPane::RemoveTask(int nGroup, int nTask, BOOL bRedraw) {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  POSITION pos = pGroup != NULL && nTask >= 0 ? pGroup->m_lstTasks.FindIndex(nTask) : NULL;
  if (pos == NULL) return FALSE;
  CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetAt(pos);
  pGroup->m_lstTasks.RemoveAt(pos);
  if (m_pHotTask == pTask) m_pHotTask = NULL;
  delete pTask;
  RecalcLayout(bRedraw);
  return TRUE;
}

void CMFCTasksPane::RemoveAllTasks(int nGroup) {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  if (pGroup == NULL) return;
  if (m_pHotTask != NULL && m_pHotTask->m_pGroup == pGroup) m_pHotTask = NULL;
  while (!pGroup->m_lstTasks.IsEmpty()) delete pGroup->m_lstTasks.RemoveHead();
  RecalcLayout();
}

BOOL CMFCTasksPane::GetTaskLocation(UINT uiCommandID, int& nGroup, int& nTask) const {
  nGroup = 0;
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL; nGroup++) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    nTask = 0;
    for (POSITION p = pGroup->m_lstTasks.GetHeadPosition(); p != NULL; nTask++)
      if (((CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(p))->m_uiCommandID == uiCommandID) return TRUE;
  }
  nGroup = nTask = -1;
  return FALSE;
}

BOOL CMFCTasksPane::GetTaskLocation(HWND hTask, int& nGroup, int& nTask) const {
  nGroup = 0;
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL; nGroup++) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    nTask = 0;
    for (POSITION p = pGroup->m_lstTasks.GetHeadPosition(); p != NULL; nTask++)
      if (((CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(p))->m_hwndTask == hTask) return TRUE;
  }
  nGroup = nTask = -1;
  return FALSE;
}

CMFCTasksPaneTask* CMFCTasksPane::GetTask(int nGroup, int nTask) const {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  POSITION pos = pGroup != NULL && nTask >= 0 ? pGroup->m_lstTasks.FindIndex(nTask) : NULL;
  return pos != NULL ? (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetAt(pos) : NULL;
}

int CMFCTasksPane::GetTaskCount(int nGroup) const {
  CMFCTasksPaneTaskGroup* pGroup = GetTaskGroup(nGroup);
  return pGroup != NULL ? (int)pGroup->m_lstTasks.GetCount() : 0;
}

// ----- Icons and navigation

void CMFCTasksPane::SetIconsList(HIMAGELIST hIcons) {
  if (m_lstIcons.GetSafeHandle() != NULL) m_lstIcons.DeleteImageList();
  if (hIcons != NULL) m_lstIcons.Create(CImageList::FromHandle(hIcons));
  m_sizeIcon = CSize(0, 0);
  if (m_lstIcons.GetSafeHandle() != NULL) {
    int cx, cy;
    ::ImageList_GetIconSize(m_lstIcons.GetSafeHandle(), &cx, &cy);
    m_sizeIcon = CSize(cx, cy);
  }
  RecalcLayout();
}

BOOL CMFCTasksPane::SetIconsList(UINT uiImageListResID, int cx, COLORREF clrTransparent) {
  HIMAGELIST hList = ::ImageList_LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(uiImageListResID), cx, 0,
                                           clrTransparent, IMAGE_BITMAP, LR_CREATEDIBSECTION);
  if (hList == NULL) return FALSE;
  SetIconsList(hList);
  ::ImageList_Destroy(hList);
  return TRUE;
}

void CMFCTasksPane::EnableNavigationToolbar(BOOL bEnable, UINT, CSize, CSize) {
  m_bUseNavigationToolbar = bEnable;
  RecalcLayout();
}

int CMFCTasksPane::_NavigationHeight() const { return m_bUseNavigationToolbar ? kTasksNavHeight : 0; }

CRect CMFCTasksPane::GetNavigationButtonRect(int nButton) const {
  if (!m_bUseNavigationToolbar || nButton < 0 || nButton > 2) return CRect(0, 0, 0, 0);
  int x = 4 + nButton * 24;
  return CRect(x, 2, x + 22, kTasksNavHeight - 2);
}

// ----- Layout and drawing

/// Lays out the active page's groups top to bottom (the bottom groups
/// last), their tasks and windows in them, and the scroll buttons when
/// the groups do not fit.
void CMFCTasksPane::RecalcLayout(BOOL bRedraw) {
  if (m_hWnd == NULL) return;
  CRect rectClient;
  GetClientRect(rectClient);
  CMFCTasksPanePropertyPage* pPage = _Page(m_iActivePage);
  int nTop = rectClient.top + _NavigationHeight();
  CClientDC dc(this);
  CFont* pOld = dc.SelectObject(&afxGlobalData.fontRegular);
  TEXTMETRIC tm;
  dc.GetTextMetrics(&tm);
  dc.SelectObject(pOld);
  int cyRow = max((int)tm.tmHeight, m_sizeIcon.cy) + 4;
  int hm = GetHorzMargin();
  int xLeft = rectClient.left + hm, xRight = rectClient.right - hm;

  // Two passes: the top groups, then the bottom ones.
  int y = nTop + GetVertMargin() - m_nScrollOffset;
  for (int nPass = 0; nPass < 2; nPass++) {
    for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
      CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
      BOOL bShown = pGroup->m_pPage == pPage;
      // Each pass lays out its own groups; the first pass hides the other pages' groups.
      if (bShown ? (pGroup->m_bIsBottom ? 1 : 0) != nPass : nPass != 0) continue;
      // A moving group lays out its tasks as open and shows part of them.
      BOOL bMoving = bShown && pGroup->m_nAnimHeight >= 0;
      BOOL bOpen = bShown && (!pGroup->m_bIsCollapsed || bMoving);
      if (!bShown) {
        pGroup->m_rect.SetRectEmpty();
        pGroup->m_rectGroup.SetRectEmpty();
      } else {
        int cyCaption = pGroup->m_strName.IsEmpty() ? 0 : GetGroupCaptionHeight();
        // The icon may stand above the caption.
        if (cyCaption > 0 && pGroup->m_sizeIcon.cy > cyCaption) y += pGroup->m_sizeIcon.cy - cyCaption;
        pGroup->m_rect.SetRect(xLeft, y, xRight, y + cyCaption);
        y += cyCaption;
        pGroup->m_rectGroup.SetRect(xLeft, y, xRight, y);
      }
      for (POSITION p = pGroup->m_lstTasks.GetHeadPosition(); p != NULL;) {
        CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(p);
        BOOL bVisible = bOpen && pTask->m_bVisible;
        if (pTask->m_hwndTask != NULL && ::IsWindow(pTask->m_hwndTask)) {
          if (bVisible && !bMoving) {
            int xOffset = m_bOffsetCustomControls ? GetTasksHorzOffset() : 1;
            pTask->m_rect.SetRect(xLeft + xOffset, y + GetTasksIconVertOffset(), xRight - xOffset,
                                  y + GetTasksIconVertOffset() + pTask->m_nWindowHeight);
            ::SetWindowPos(pTask->m_hwndTask, NULL, pTask->m_rect.left, pTask->m_rect.top, pTask->m_rect.Width(),
                           pTask->m_rect.Height(), SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            y = pTask->m_rect.bottom;
          } else {
            ::ShowWindow(pTask->m_hwndTask, SW_HIDE);
            pTask->m_rect.SetRectEmpty();
            if (bVisible) y += GetTasksIconVertOffset() + pTask->m_nWindowHeight;
          }
          continue;
        }
        if (!bVisible) {
          pTask->m_rect.SetRectEmpty();
          continue;
        }
        int cy = pTask->IsSeparator() ? 8 : cyRow;
        int xTask = xLeft + GetTasksHorzOffset();
        pTask->m_rect.SetRect(xTask, y + GetTasksIconVertOffset(), xRight - GetTasksHorzOffset(),
                              y + GetTasksIconVertOffset() + cy);
        y = pTask->m_rect.bottom;
      }
      if (!bShown) continue;
      if (bOpen) y += GetTasksIconVertOffset() + GetGroupCaptionVertOffset();
      if (bOpen) pGroup->m_nOpenHeight = y - pGroup->m_rectGroup.top;
      if (bMoving) y = pGroup->m_rectGroup.top + min(pGroup->m_nAnimHeight, pGroup->m_nOpenHeight);
      pGroup->m_rectGroup.bottom = y;
      y += GetGroupVertOffset();
    }
  }
  m_nTotalHeight = y + m_nScrollOffset - nTop;

  // Scroll buttons when the groups do not fit.
  int cyArea = rectClient.bottom - nTop;
  m_rectScrollUp.SetRectEmpty();
  m_rectScrollDn.SetRectEmpty();
  if (m_nTotalHeight > cyArea && m_bUseScrollButtons) {
    int nMax = m_nTotalHeight - cyArea;
    if (m_nScrollOffset > nMax) {
      // Shrunk: scroll back and lay out again.
      m_nScrollOffset = nMax;
      RecalcLayout(bRedraw);
      return;
    }
    if (m_nScrollOffset > 0) m_rectScrollUp.SetRect(rectClient.left, nTop, rectClient.right, nTop + kTasksScrollButton);
    if (m_nScrollOffset < nMax)
      m_rectScrollDn.SetRect(rectClient.left, rectClient.bottom - kTasksScrollButton, rectClient.right,
                             rectClient.bottom);
  } else if (m_nScrollOffset != 0) {
    m_nScrollOffset = 0;
    RecalcLayout(bRedraw);
    return;
  }
  if (bRedraw) Invalidate();
}

/// Scrolls the groups by nPixels (positive: down the page).
void CMFCTasksPane::ScrollBy(int nPixels) {
  CRect rectClient;
  GetClientRect(rectClient);
  int nMax = max(0, m_nTotalHeight - (rectClient.Height() - _NavigationHeight()));
  int nNew = max(0, min(nMax, m_nScrollOffset + nPixels));
  if (nNew == m_nScrollOffset) return;
  m_nScrollOffset = nNew;
  RecalcLayout();
}

void CMFCTasksPane::Update() {
  _RebuildMRU();
  RecalcLayout();
}

void CMFCTasksPane::OnSize(UINT nType, int cx, int cy) {
  CDockablePane::OnSize(nType, cx, cy);
  RecalcLayout();
}

BOOL CMFCTasksPane::OnEraseBkgnd(CDC*) { return TRUE; }

void CMFCTasksPane::OnFillBackground(CDC* pDC, CRect rectFill) {
  CMFCVisualManager::GetInstance()->OnFillTasksPaneBackground(pDC, rectFill);
}

/// Draws the active page's groups and their tasks.
void CMFCTasksPane::OnDrawTasks(CDC* pDC, CRect) {
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  CMFCTasksPanePropertyPage* pPage = _Page(m_iActivePage);
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    if (pGroup->m_pPage != pPage) continue;
    BOOL bCaption = !pGroup->m_strName.IsEmpty();
    if (bCaption) pVM->OnDrawTasksGroupCaption(pDC, pGroup, m_pHotGroupCaption == pGroup, FALSE, TRUE);
    BOOL bMoving = pGroup->m_nAnimHeight >= 0;
    if ((pGroup->m_bIsCollapsed && !bMoving) || pGroup->m_rectGroup.Height() <= 0) continue;
    // A moving group shows only the part of its tasks that fits.
    int nSaved = bMoving ? pDC->SaveDC() : 0;
    if (bMoving) pDC->IntersectClipRect(pGroup->m_rectGroup);
    pVM->OnFillTasksGroupInterior(pDC, pGroup->m_rectGroup, pGroup->m_bIsSpecial);
    pVM->OnDrawTasksGroupAreaBorder(pDC, pGroup->m_rectGroup, pGroup->m_bIsSpecial, !bCaption);
    for (POSITION p = pGroup->m_lstTasks.GetHeadPosition(); p != NULL;) {
      CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(p);
      if (pTask->m_hwndTask != NULL || pTask->m_rect.IsRectEmpty()) continue;
      pVM->OnDrawTask(pDC, pTask, &m_lstIcons, m_pHotTask == pTask, FALSE);
    }
    if (bMoving) pDC->RestoreDC(nSaved);
  }
}

/// Draws a small arrow: left, right or home (a house), up or down.
static void _AfxDrawTasksArrow(CDC* pDC, CRect rect, int nKind, BOOL bEnabled) {
  CPoint c = rect.CenterPoint();
  COLORREF clr = bEnabled ? afxGlobalData.clrBarText : afxGlobalData.clrGrayedText;
  CBrush br(clr);
  CPen pen(PS_SOLID, 1, clr);
  CBrush* pOldBr = pDC->SelectObject(&br);
  CPen* pOldPen = pDC->SelectObject(&pen);
  POINT pts[5];
  int n = 3;
  switch (nKind) {
    case 0: pts[0] = {c.x - 4, c.y}, pts[1] = {c.x + 2, c.y - 5}, pts[2] = {c.x + 2, c.y + 5}; break;
    case 1: pts[0] = {c.x + 4, c.y}, pts[1] = {c.x - 2, c.y - 5}, pts[2] = {c.x - 2, c.y + 5}; break;
    case 2:
      pts[0] = {c.x, c.y - 6}, pts[1] = {c.x + 6, c.y}, pts[2] = {c.x + 4, c.y + 5}, pts[3] = {c.x - 4, c.y + 5},
      pts[4] = {c.x - 6, c.y};
      n = 5;
      break;
    case 3: pts[0] = {c.x, c.y - 3}, pts[1] = {c.x - 5, c.y + 2}, pts[2] = {c.x + 5, c.y + 2}; break;
    default: pts[0] = {c.x, c.y + 3}, pts[1] = {c.x - 5, c.y - 2}, pts[2] = {c.x + 5, c.y - 2}; break;
  }
  pDC->Polygon(pts, n);
  pDC->SelectObject(pOldPen);
  pDC->SelectObject(pOldBr);
}

void CMFCTasksPane::OnPaint() {
  CPaintDC dcPaint(this);
  CRect rectClient;
  GetClientRect(rectClient);
  CDC dc;
  dc.CreateCompatibleDC(&dcPaint);
  CBitmap bmp;
  bmp.CreateCompatibleBitmap(&dcPaint, max(rectClient.Width(), 1), max(rectClient.Height(), 1));
  CBitmap* pOldBmp = dc.SelectObject(&bmp);
  OnFillBackground(&dc, rectClient);
  CRect rectWork = rectClient;
  rectWork.top += _NavigationHeight();
  {
    // The groups stay under the navigation row.
    int nSaved = dc.SaveDC();
    dc.IntersectClipRect(rectWork);
    OnDrawTasks(&dc, rectWork);
    dc.RestoreDC(nSaved);
  }
  CMFCVisualManager* pVM = CMFCVisualManager::GetInstance();
  if (m_bUseNavigationToolbar) {
    CRect rectNav(rectClient.left, rectClient.top, rectClient.right, rectClient.top + kTasksNavHeight);
    pVM->OnFillBarBackground(&dc, this, rectNav, rectNav);
    BOOL bEnabled[3] = {m_iCurrentPage > 0, m_iCurrentPage < m_arrHistoryStack.GetSize() - 1, TRUE};
    for (int i = 0; i < 3; i++) {
      CRect r = GetNavigationButtonRect(i);
      if (m_nHotNavButton == i && bEnabled[i])
        pVM->OnDrawCaptionBarButtonBorder(&dc, NULL, r, FALSE, TRUE, FALSE, FALSE, TRUE);
      _AfxDrawTasksArrow(&dc, r, i, bEnabled[i]);
    }
  }
  for (int i = 0; i < 2; i++) {
    CRect r = i == 0 ? m_rectScrollUp : m_rectScrollDn;
    if (r.IsRectEmpty()) continue;
    pVM->OnFillBarBackground(&dc, this, r, r);
    dc.Draw3dRect(r, afxGlobalData.clrBarHilite, afxGlobalData.clrBarShadow);
    _AfxDrawTasksArrow(&dc, r, 3 + i, TRUE);
  }
  dcPaint.BitBlt(0, 0, rectClient.Width(), rectClient.Height(), &dc, 0, 0, SRCCOPY);
  dc.SelectObject(pOldBmp);
}

// ----- The mouse

CMFCTasksPaneTask* CMFCTasksPane::TaskHitTest(CPoint pt) const {
  if (pt.y < _NavigationHeight() || m_rectScrollUp.PtInRect(pt) || m_rectScrollDn.PtInRect(pt)) return NULL;
  CMFCTasksPanePropertyPage* pPage = _Page(m_iActivePage);
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    if (pGroup->m_pPage != pPage || pGroup->m_bIsCollapsed || pGroup->m_nAnimHeight >= 0) continue;
    for (POSITION p = pGroup->m_lstTasks.GetHeadPosition(); p != NULL;) {
      CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(p);
      if (pTask->m_uiCommandID == 0 || pTask->m_hwndTask != NULL || !pTask->m_rect.PtInRect(pt)) continue;
      // Only the text is a link, not the empty end of the row.
      CClientDC dc(const_cast<CMFCTasksPane*>(this));
      CFont* pOld = dc.SelectObject(&afxGlobalData.fontRegular);
      int cx = dc.GetTextExtent(pTask->m_strName).cx;
      dc.SelectObject(pOld);
      if (pTask->m_nIcon >= 0 && m_sizeIcon.cx > 0) cx += m_sizeIcon.cx + 5;
      if (pt.x <= pTask->m_rect.left + cx + 2) return pTask;
    }
  }
  return NULL;
}

CMFCTasksPaneTaskGroup* CMFCTasksPane::GroupCaptionHitTest(CPoint pt) const {
  if (pt.y < _NavigationHeight() || m_rectScrollUp.PtInRect(pt) || m_rectScrollDn.PtInRect(pt)) return NULL;
  CMFCTasksPanePropertyPage* pPage = _Page(m_iActivePage);
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    if (pGroup->m_pPage == pPage && !pGroup->m_strName.IsEmpty() && pGroup->m_rect.PtInRect(pt)) return pGroup;
  }
  return NULL;
}

void CMFCTasksPane::OnMouseMove(UINT nFlags, CPoint point) {
  CMFCTasksPaneTask* pTask = TaskHitTest(point);
  if (pTask != NULL && !pTask->m_bEnabled) pTask = NULL;
  CMFCTasksPaneTaskGroup* pGroup = pTask == NULL ? GroupCaptionHitTest(point) : NULL;
  int nNav = -1;
  for (int i = 0; i < 3; i++)
    if (GetNavigationButtonRect(i).PtInRect(point)) nNav = i;
  if (pTask != m_pHotTask || pGroup != m_pHotGroupCaption || nNav != m_nHotNavButton) {
    m_pHotTask = pTask;
    m_pHotGroupCaption = pGroup;
    m_nHotNavButton = nNav;
    Invalidate();
    TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, m_hWnd, 0};
    ::TrackMouseEvent(&tme);
  }
  CDockablePane::OnMouseMove(nFlags, point);
}

LRESULT CMFCTasksPane::OnMouseLeave(WPARAM, LPARAM) {
  if (m_pHotTask != NULL || m_pHotGroupCaption != NULL || m_nHotNavButton >= 0) {
    m_pHotTask = NULL;
    m_pHotGroupCaption = NULL;
    m_nHotNavButton = -1;
    Invalidate();
  }
  return 0;
}

BOOL CMFCTasksPane::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message) {
  if (nHitTest == HTCLIENT) {
    CPoint pt;
    ::GetCursorPos(&pt);
    ScreenToClient(&pt);
    CMFCTasksPaneTask* pTask = TaskHitTest(pt);
    if ((pTask != NULL && pTask->m_bEnabled) || GroupCaptionHitTest(pt) != NULL) {
      ::SetCursor(::LoadCursor(NULL, IDC_HAND));
      return TRUE;
    }
  }
  return CDockablePane::OnSetCursor(pWnd, nHitTest, message);
}

void CMFCTasksPane::OnLButtonDown(UINT nFlags, CPoint point) {
  // The scroll buttons act on the press.
  if (m_rectScrollUp.PtInRect(point)) {
    ScrollBy(-kTasksScrollStep);
    return;
  }
  if (m_rectScrollDn.PtInRect(point)) {
    ScrollBy(kTasksScrollStep);
    return;
  }
  CDockablePane::OnLButtonDown(nFlags, point);
}

void CMFCTasksPane::OnLButtonUp(UINT nFlags, CPoint point) {
  for (int i = 0; i < 3; i++) {
    if (!GetNavigationButtonRect(i).PtInRect(point)) continue;
    if (i == 0) OnPressBackButton();
    else if (i == 1) OnPressForwardButton();
    else OnPressHomeButton();
    return;
  }
  CMFCTasksPaneTaskGroup* pGroup = GroupCaptionHitTest(point);
  if (pGroup != NULL) {
    CollapseGroup(pGroup, !pGroup->m_bIsCollapsed);
    return;
  }
  CMFCTasksPaneTask* pTask = TaskHitTest(point);
  if (pTask != NULL && pTask->m_bEnabled) {
    int nGroup, nTask = 0;
    GetGroupLocation(pTask->m_pGroup, nGroup);
    for (POSITION pos = pTask->m_pGroup->m_lstTasks.GetHeadPosition(); pos != NULL; nTask++)
      if (pTask->m_pGroup->m_lstTasks.GetNext(pos) == pTask) break;
    OnClickTask(nGroup, nTask, pTask->m_uiCommandID, pTask->m_dwUserData);
    return;
  }
  CDockablePane::OnLButtonUp(nFlags, point);
}

BOOL CMFCTasksPane::OnMouseWheel(UINT, short zDelta, CPoint) {
  ScrollBy(-zDelta / WHEEL_DELTA * kTasksScrollStep);
  return TRUE;
}

/// Sends the task's command to the frame.
void CMFCTasksPane::OnClickTask(int, int, UINT uiCommandID, DWORD_PTR) {
  if (uiCommandID == 0) return;
  CWnd* pTarget = GetDockSiteFrameWnd();
  if (pTarget == NULL) pTarget = GetOwner();
  if (pTarget != NULL) pTarget->SendMessage(WM_COMMAND, uiCommandID);
}

/// The tasks' command handlers enable them and name them, as a menu's.
void CMFCTasksPane::OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler) {
  CDockablePane::OnUpdateCmdUI(pTarget, bDisableIfNoHndler);
  if (pTarget == NULL) return;
  CMFCTasksPanePropertyPage* pPage = _Page(m_iActivePage);
  BOOL bChanged = FALSE;
  for (POSITION pos = m_lstTaskGroups.GetHeadPosition(); pos != NULL;) {
    CMFCTasksPaneTaskGroup* pGroup = (CMFCTasksPaneTaskGroup*)m_lstTaskGroups.GetNext(pos);
    if (pGroup->m_pPage != pPage) continue;
    for (POSITION p = pGroup->m_lstTasks.GetHeadPosition(); p != NULL;) {
      CMFCTasksPaneTask* pTask = (CMFCTasksPaneTask*)pGroup->m_lstTasks.GetNext(p);
      if (pTask->m_uiCommandID == 0 || pTask->m_hwndTask != NULL) continue;
      CMFCTasksPaneCmdUI_ ui;
      ui.m_pTask = pTask;
      ui.m_nID = pTask->m_uiCommandID;
      ui.m_pOther = this;
      ui.DoUpdate(pTarget, bDisableIfNoHndler);
      bChanged |= ui.m_bChanged;
    }
  }
  if (bChanged) Invalidate();
}
