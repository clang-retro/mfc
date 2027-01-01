// fppropsheet.cpp - CMFCPropertySheet and CMFCPropertyPage: a property
// sheet whose pages are picked from tabs, a list, a tree, a column of
// large buttons or OneNote tabs, with an optional header over the pages.
//
// The sheet is made as a normal property sheet. OnInitDialog then hides
// the tab control, makes room for the navigation control, and moves the
// sheet's other controls. The pages keep to m_rectPage: each
// CMFCPropertyPage corrects its own position when it moves.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxpropertysheet.h>
#include <afxvisualmanager.h>

// The navigation controls' IDs, and the commands of the large buttons.
enum { kNavListID = 0x7F01, kNavTreeID = 0x7F02, kNavTabID = 0x7F03, kNavOutlookID = 0x7F04, kNavPageCmd = 0x7E00 };

// ---------------------------------------------------------------------
// CMFCPropertyPage

IMPLEMENT_DYNAMIC(CMFCPropertyPage, CPropertyPage)

BEGIN_MESSAGE_MAP(CMFCPropertyPage, CPropertyPage)
  ON_WM_WINDOWPOSCHANGING()
END_MESSAGE_MAP()

CMFCPropertyPage::CMFCPropertyPage() : m_pCategory(NULL), m_nIcon(-1), m_nSelIconNum(-1), m_hTreeNode(NULL) {}

CMFCPropertyPage::CMFCPropertyPage(UINT nIDTemplate, UINT nIDCaption)
    : CPropertyPage(nIDTemplate, nIDCaption), m_pCategory(NULL), m_nIcon(-1), m_nSelIconNum(-1), m_hTreeNode(NULL) {}

CMFCPropertyPage::CMFCPropertyPage(LPCTSTR lpszTemplateName, UINT nIDCaption)
    : CPropertyPage(lpszTemplateName, nIDCaption), m_pCategory(NULL), m_nIcon(-1), m_nSelIconNum(-1),
      m_hTreeNode(NULL) {}

CMFCPropertyPage::~CMFCPropertyPage() {}

BOOL CMFCPropertyPage::OnSetActive() {
  if (!CPropertyPage::OnSetActive()) return FALSE;
  CMFCPropertySheet* pSheet = DYNAMIC_DOWNCAST(CMFCPropertySheet, GetParent());
  if (pSheet != NULL) pSheet->OnActivatePage(this);
  return TRUE;
}

void CMFCPropertyPage::OnWindowPosChanging(WINDOWPOS* lpwndpos) {
  CPropertyPage::OnWindowPosChanging(lpwndpos);
  CMFCPropertySheet* pSheet = DYNAMIC_DOWNCAST(CMFCPropertySheet, GetParent());
  if (pSheet == NULL || pSheet->m_rectPage.IsRectEmpty() || (lpwndpos->flags & SWP_NOMOVE)) return;
  // The sheet's place wins over the one the property sheet computes.
  lpwndpos->x = pSheet->m_rectPage.left;
  lpwndpos->y = pSheet->m_rectPage.top;
  if (!(lpwndpos->flags & SWP_NOSIZE)) {
    lpwndpos->cx = pSheet->m_rectPage.Width();
    lpwndpos->cy = pSheet->m_rectPage.Height();
  }
}

// ---------------------------------------------------------------------
// CMFCPropertySheetCategoryInfo

CMFCPropertySheetCategoryInfo::CMFCPropertySheetCategoryInfo(LPCTSTR lpszName, int nIcon, int nSelectedIcon,
                                                             const CMFCPropertySheetCategoryInfo* pParentCategory,
                                                             CMFCPropertySheet& propSheet)
    : m_strName(lpszName != NULL ? lpszName : _T("")), m_nIcon(nIcon), m_nSelectedIcon(nSelectedIcon),
      m_pParentCategory(const_cast<CMFCPropertySheetCategoryInfo*>(pParentCategory)), m_hTreeItem(NULL),
      m_hLastSelectedItem(NULL), m_propSheet(propSheet) {
  if (m_pParentCategory != NULL) m_pParentCategory->m_lstSubCategories.AddTail(this);
}

CMFCPropertySheetCategoryInfo::~CMFCPropertySheetCategoryInfo() {
  while (!m_lstSubCategories.IsEmpty()) delete m_lstSubCategories.RemoveHead();
}

// ---------------------------------------------------------------------
// The column of large buttons: a click picks the page.

class CMFCPropSheetOutlookPane_ : public CMFCOutlookBarPane {
public:
  CMFCPropertySheet* m_pSheet;
  CMFCPropSheetOutlookPane_() : m_pSheet(NULL) {}
  virtual BOOL OnSendCommand(const CMFCToolBarButton* pButton) {
    if (m_pSheet != NULL && pButton->m_nID >= kNavPageCmd) m_pSheet->SetActivePage((int)(pButton->m_nID - kNavPageCmd));
    return TRUE;
  }
  virtual void OnUpdateCmdUI(CFrameWnd*, BOOL) {}
};

// ---------------------------------------------------------------------
// CMFCPropertySheet

IMPLEMENT_DYNAMIC(CMFCPropertySheet, CPropertySheet)

BEGIN_MESSAGE_MAP(CMFCPropertySheet, CPropertySheet)
  ON_WM_PAINT()
  ON_WM_DESTROY()
  ON_LBN_SELCHANGE(kNavListID, OnSelectList)
  ON_NOTIFY(TVN_SELCHANGED, kNavTreeID, OnSelectTree)
  ON_REGISTERED_MESSAGE(AFX_WM_CHANGE_ACTIVE_TAB, OnChangeActiveTab)
END_MESSAGE_MAP()

CMFCPropertySheet::CMFCPropertySheet()
    : m_look(PropSheetLook_Tabs), m_nBarWidth(100), m_nHeaderHeight(0), m_pWndOutlook(NULL), m_rectPage(0, 0, 0, 0), m_rectHeader(0, 0, 0, 0),
      m_bInNavSync(FALSE) {}

CMFCPropertySheet::CMFCPropertySheet(UINT nIDCaption, CWnd* pParentWnd, UINT iSelectPage)
    : CPropertySheet(nIDCaption, pParentWnd, iSelectPage), m_look(PropSheetLook_Tabs), m_nBarWidth(100),
      m_nHeaderHeight(0), m_pWndOutlook(NULL), m_rectPage(0, 0, 0, 0), m_rectHeader(0, 0, 0, 0), m_bInNavSync(FALSE) {}

CMFCPropertySheet::CMFCPropertySheet(LPCTSTR pszCaption, CWnd* pParentWnd, UINT iSelectPage)
    : CPropertySheet(pszCaption, pParentWnd, iSelectPage), m_look(PropSheetLook_Tabs), m_nBarWidth(100),
      m_nHeaderHeight(0), m_pWndOutlook(NULL), m_rectPage(0, 0, 0, 0), m_rectHeader(0, 0, 0, 0), m_bInNavSync(FALSE) {}

CMFCPropertySheet::~CMFCPropertySheet() {
  delete m_pWndOutlook;
  while (!m_lstTreeCategories.IsEmpty()) delete m_lstTreeCategories.RemoveHead();
}

void CMFCPropertySheet::SetLook(PropSheetLook look, int nNavControlWidth) {
  ASSERT(m_hWnd == NULL);
  m_look = look;
  m_nBarWidth = nNavControlWidth;
}

BOOL CMFCPropertySheet::SetIconsList(UINT uiImageListResID, int cx, COLORREF clrTransparent) {
  HIMAGELIST h = ::ImageList_LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(uiImageListResID), cx, 0,
                                       clrTransparent, IMAGE_BITMAP, LR_CREATEDIBSECTION);
  if (h == NULL) return FALSE;
  SetIconsList(h);
  ::ImageList_Destroy(h);
  return TRUE;
}

void CMFCPropertySheet::SetIconsList(HIMAGELIST hIcons) {
  if (m_Icons.GetSafeHandle() != NULL) m_Icons.DeleteImageList();
  if (hIcons != NULL) m_Icons.Create(CImageList::FromHandle(hIcons));
}

void CMFCPropertySheet::EnablePageHeader(int nHeaderHeight) {
  ASSERT(m_hWnd == NULL);
  m_nHeaderHeight = nHeaderHeight;
}

void CMFCPropertySheet::AddPage(CPropertyPage* pPage) {
  CPropertySheet::AddPage(pPage);
  if (m_hWnd == NULL) return;
  // A page added to a sheet on screen gets its entry now.
  int nPage = GetPageCount() - 1;
  CString strTitle = pPage->m_psp.pszTitle != NULL && (pPage->m_psp.dwFlags & PSP_USETITLE) ? pPage->m_psp.pszTitle : _T("");
  if (m_wndList.GetSafeHwnd() != NULL) m_wndList.AddString(strTitle);
  (void)nPage;
}

void CMFCPropertySheet::RemovePage(CPropertyPage* pPage) { RemovePage(GetPageIndex(pPage)); }

void CMFCPropertySheet::RemovePage(int nPage) {
  CPropertyPage* pPage = GetPage(nPage);
  if (pPage == NULL) return;
  OnRemoveTreePage(pPage);
  if (m_wndList.GetSafeHwnd() != NULL) m_wndList.DeleteString(nPage);
  CPropertySheet::RemovePage(nPage);
}

void CMFCPropertySheet::OnRemoveTreePage(CPropertyPage* pPage) {
  CMFCPropertyPage* p = DYNAMIC_DOWNCAST(CMFCPropertyPage, pPage);
  if (p == NULL) return;
  if (p->m_pCategory != NULL) {
    POSITION pos = p->m_pCategory->m_lstPages.Find(p);
    if (pos != NULL) p->m_pCategory->m_lstPages.RemoveAt(pos);
  }
  if (p->m_hTreeNode != NULL && m_wndTree.GetSafeHwnd() != NULL) m_wndTree.DeleteItem(p->m_hTreeNode);
  p->m_hTreeNode = NULL;
  p->m_pCategory = NULL;
}

CMFCPropertySheetCategoryInfo* CMFCPropertySheet::AddTreeCategory(LPCTSTR lpszLabel, int nIconNum,
                                                                  int nSelectedIconNum,
                                                                  const CMFCPropertySheetCategoryInfo* pParentCategory) {
  CMFCPropertySheetCategoryInfo* pCategory =
      new CMFCPropertySheetCategoryInfo(lpszLabel, nIconNum, nSelectedIconNum, pParentCategory, *this);
  // Top categories belong to the sheet; the others to their parents.
  if (pParentCategory == NULL) m_lstTreeCategories.AddTail(pCategory);
  return pCategory;
}

void CMFCPropertySheet::AddPageToTree(CMFCPropertySheetCategoryInfo* pCategory, CMFCPropertyPage* pPage, int nIconNum,
                                     int nSelIconNum) {
  pPage->m_pCategory = pCategory;
  pPage->m_nIcon = nIconNum;
  pPage->m_nSelIconNum = nSelIconNum;
  if (pCategory != NULL) pCategory->m_lstPages.AddTail(pPage);
  AddPage(pPage);
}

void CMFCPropertySheet::RemoveCategory(CMFCPropertySheetCategoryInfo* pCategory) {
  if (pCategory == NULL) return;
  // Its pages and sub-categories go with it.
  while (!pCategory->m_lstPages.IsEmpty()) RemovePage(pCategory->m_lstPages.GetHead());
  while (!pCategory->m_lstSubCategories.IsEmpty()) RemoveCategory(pCategory->m_lstSubCategories.GetHead());
  if (pCategory->m_hTreeItem != NULL && m_wndTree.GetSafeHwnd() != NULL) m_wndTree.DeleteItem(pCategory->m_hTreeItem);
  if (pCategory->m_pParentCategory != NULL) {
    POSITION pos = pCategory->m_pParentCategory->m_lstSubCategories.Find(pCategory);
    if (pos != NULL) pCategory->m_pParentCategory->m_lstSubCategories.RemoveAt(pos);
  } else {
    POSITION pos = m_lstTreeCategories.Find(pCategory);
    if (pos != NULL) m_lstTreeCategories.RemoveAt(pos);
  }
  delete pCategory;
}

/// Puts a category's pages, then its sub-categories, under hParent.
void CMFCPropertySheet::_FillTree(CMFCPropertySheetCategoryInfo* pCategory, HTREEITEM hParent) {
  int nIcon = pCategory->m_nIcon, nSel = pCategory->m_nSelectedIcon >= 0 ? pCategory->m_nSelectedIcon : nIcon;
  pCategory->m_hTreeItem = m_wndTree.InsertItem(TVIF_TEXT | TVIF_PARAM | TVIF_IMAGE | TVIF_SELECTEDIMAGE,
                                                pCategory->m_strName, nIcon, nSel, 0, 0, (LPARAM)pCategory, hParent,
                                                TVI_LAST);
  for (POSITION pos = pCategory->m_lstSubCategories.GetHeadPosition(); pos != NULL;)
    _FillTree(pCategory->m_lstSubCategories.GetNext(pos), pCategory->m_hTreeItem);
  for (POSITION pos = pCategory->m_lstPages.GetHeadPosition(); pos != NULL;) {
    CMFCPropertyPage* pPage = pCategory->m_lstPages.GetNext(pos);
    CString strTitle;
    int nPage = GetPageIndex(pPage);
    TCITEM ti = {TCIF_TEXT};
    TCHAR szText[256] = {0};
    ti.pszText = szText;
    ti.cchTextMax = 256;
    if (GetTabControl() != NULL && GetTabControl()->GetItem(nPage, &ti)) strTitle = szText;
    int nPageSel = pPage->m_nSelIconNum >= 0 ? pPage->m_nSelIconNum : pPage->m_nIcon;
    pPage->m_hTreeNode = m_wndTree.InsertItem(TVIF_TEXT | TVIF_PARAM | TVIF_IMAGE | TVIF_SELECTEDIMAGE, strTitle,
                                              pPage->m_nIcon, nPageSel, 0, 0, (LPARAM)pPage, pCategory->m_hTreeItem,
                                              TVI_LAST);
  }
  m_wndTree.Expand(pCategory->m_hTreeItem, TVE_EXPAND);
}

/// Makes the list, tree, button column or OneNote tabs, in the room that
/// OnInitDialog made at the left (or at the top).
CWnd* CMFCPropertySheet::InitNavigationControl() {
  CTabCtrl* pTab = GetTabControl();
  CRect rectTab;
  pTab->GetWindowRect(rectTab);
  ScreenToClient(rectTab);
  // The left room: from the tab frame's left, beside the header and pages.
  int yTop = m_nHeaderHeight > 0 ? m_rectHeader.top : m_rectPage.top;
  CRect rectNav(rectTab.left, yTop, rectTab.left + m_nBarWidth, m_rectPage.bottom);
  // The page titles, from the hidden tabs.
  CStringArray arTitles;
  for (int i = 0; i < pTab->GetItemCount(); i++) {
    TCHAR szText[256] = {0};
    TCITEM ti = {TCIF_TEXT};
    ti.pszText = szText;
    ti.cchTextMax = 256;
    pTab->GetItem(i, &ti);
    arTitles.Add(szText);
  }
  CFont* pFont = GetFont();
  switch (m_look) {
    case PropSheetLook_List:
      m_wndList.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                       rectNav, this, kNavListID);
      m_wndList.SetFont(pFont);
      for (int i = 0; i < arTitles.GetSize(); i++) m_wndList.AddString(arTitles[i]);
      return &m_wndList;
    case PropSheetLook_Tree: {
      m_wndTree.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | TVS_HASLINES | TVS_LINESATROOT |
                           TVS_HASBUTTONS | TVS_SHOWSELALWAYS,
                       rectNav, this, kNavTreeID);
      m_wndTree.SetFont(pFont);
      if (m_Icons.GetSafeHandle() != NULL) m_wndTree.SetImageList(&m_Icons, TVSIL_NORMAL);
      for (POSITION pos = m_lstTreeCategories.GetHeadPosition(); pos != NULL;)
        _FillTree(m_lstTreeCategories.GetNext(pos), TVI_ROOT);
      // Pages in no category go at the root.
      for (int i = 0; i < GetPageCount(); i++) {
        CMFCPropertyPage* p = DYNAMIC_DOWNCAST(CMFCPropertyPage, GetPage(i));
        if (p == NULL || p->m_pCategory != NULL) continue;
        p->m_hTreeNode = m_wndTree.InsertItem(TVIF_TEXT | TVIF_PARAM | TVIF_IMAGE | TVIF_SELECTEDIMAGE, arTitles[i],
                                              p->m_nIcon, p->m_nSelIconNum >= 0 ? p->m_nSelIconNum : p->m_nIcon, 0, 0,
                                              (LPARAM)p, TVI_ROOT, TVI_LAST);
      }
      return &m_wndTree;
    }
    case PropSheetLook_OutlookBar: {
      CMFCPropSheetOutlookPane_* pPane = new CMFCPropSheetOutlookPane_;
      pPane->m_pSheet = this;
      m_pWndOutlook = pPane;
      if (!pPane->Create(this, WS_CHILD | WS_VISIBLE | CBRS_LEFT, kNavOutlookID)) return NULL;
      pPane->SetFont(pFont);
      for (int i = 0; i < arTitles.GetSize(); i++) {
        CMFCPropertyPage* p = DYNAMIC_DOWNCAST(CMFCPropertyPage, GetPage(i));
        int nIcon = p != NULL ? p->m_nIcon : i;
        HICON hIcon = m_Icons.GetSafeHandle() != NULL && nIcon >= 0 ? m_Icons.ExtractIcon(nIcon) : NULL;
        pPane->AddButton(hIcon, arTitles[i], kNavPageCmd + i);
        if (hIcon != NULL) ::DestroyIcon(hIcon);
      }
      pPane->SetWindowPos(NULL, rectNav.left, rectNav.top, rectNav.Width(), rectNav.Height(),
                          SWP_NOZORDER | SWP_NOACTIVATE);
      pPane->AdjustLayout();
      return pPane;
    }
    case PropSheetLook_OneNoteTabs: {
      CRect rect(rectTab.left, rectTab.top, rectTab.right, m_rectPage.top - m_nHeaderHeight);
      rect.bottom = max(rect.bottom, rect.top + 8);
      m_wndTab.Create(CMFCTabCtrl::STYLE_3D_ONENOTE, rect, this, kNavTabID, CMFCTabCtrl::LOCATION_TOP);
      m_wndTab.SetFont(pFont);
      m_wndTab.AutoDestroyWindow(FALSE);
      m_wndTab.EnableTabSwap(FALSE);
      m_wndTab.SetDrawFrame(FALSE);
      if (m_Icons.GetSafeHandle() != NULL) m_wndTab.SetImageList(m_Icons.GetSafeHandle());
      // The tabs need windows: empty ones, the pages stay the sheet's.
      for (int i = 0; i < arTitles.GetSize(); i++) {
        CWnd* pPlace = new CWnd;
        pPlace->Create(AfxRegisterWndClass(0), _T(""), WS_CHILD, CRect(0, 0, 0, 0), &m_wndTab, 0x7F10 + i);
        m_arTabPlaceholders.Add(pPlace);
        m_wndTab.AddTab(pPlace, arTitles[i], m_Icons.GetSafeHandle() != NULL ? (UINT)i : (UINT)-1, FALSE);
      }
      m_wndTab.EnableAutoColor(TRUE);
      return &m_wndTab;
    }
    default:
      return NULL;
  }
}

/// Makes room for the navigation control and the header, and moves the
/// sheet's controls and the pages.
BOOL CMFCPropertySheet::OnInitDialog() {
  BOOL bResult = CPropertySheet::OnInitDialog();
  CTabCtrl* pTab = GetTabControl();
  CPropertyPage* pActive = GetActivePage();
  if (pTab == NULL || pActive == NULL || pActive->GetSafeHwnd() == NULL || IsWizard()) return bResult;
  if (m_look == PropSheetLook_Tabs && m_nHeaderHeight <= 0) return bResult;

  CRect rectTab, rectPage;
  pTab->GetWindowRect(rectTab);
  ScreenToClient(rectTab);
  pActive->GetWindowRect(rectPage);
  ScreenToClient(rectPage);
  int nTabsHeight = 0;
  if (m_look == PropSheetLook_OneNoteTabs) {
    CClientDC dc(this);
    CFont* pOld = dc.SelectObject(GetFont());
    TEXTMETRIC tm;
    dc.GetTextMetrics(&tm);
    dc.SelectObject(pOld);
    nTabsHeight = tm.tmHeight + 10;
  }
  // dx: room at the left; dy: room above the pages (their top moves by it).
  BOOL bSide = m_look == PropSheetLook_List || m_look == PropSheetLook_Tree || m_look == PropSheetLook_OutlookBar;
  int dx = bSide ? m_nBarWidth + 4 : 0;
  int dy = m_nHeaderHeight;
  if (m_look == PropSheetLook_OneNoteTabs) dy += rectTab.top + nTabsHeight - rectPage.top;
  if (bSide) {
    // Without the tab frame, the page takes the frame's place.
    dy += rectTab.top - rectPage.top;
  }
  m_rectPage = rectPage;
  m_rectPage.OffsetRect(dx, dy);
  if (bSide) m_rectPage.OffsetRect(rectTab.left - rectPage.left, 0);
  // The header: over the tab control with tabs, over the page otherwise.
  if (m_look == PropSheetLook_Tabs)
    m_rectHeader.SetRect(rectTab.left, rectTab.top, rectTab.right, rectTab.top + m_nHeaderHeight);
  else if (m_look == PropSheetLook_OneNoteTabs)
    m_rectHeader.SetRect(rectTab.left, m_rectPage.top - m_nHeaderHeight, rectTab.right, m_rectPage.top);
  else
    m_rectHeader.SetRect(m_rectPage.left, m_rectPage.top - m_nHeaderHeight, m_rectPage.right, m_rectPage.top);
  if (m_nHeaderHeight <= 0) m_rectHeader.SetRectEmpty();
  // The controls under the pages move down, all move right.
  int nBottomMove = m_rectPage.bottom - rectPage.bottom;
  for (CWnd* pChild = GetWindow(GW_CHILD); pChild != NULL; pChild = pChild->GetNextWindow()) {
    if (pChild == pTab || pChild->IsKindOf(RUNTIME_CLASS(CPropertyPage))) continue;
    CRect r;
    pChild->GetWindowRect(r);
    ScreenToClient(r);
    r.OffsetRect(dx, r.top >= rectPage.bottom ? nBottomMove : 0);
    pChild->SetWindowPos(NULL, r.left, r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
  if (m_look != PropSheetLook_Tabs)
    pTab->ShowWindow(SW_HIDE);
  else
    pTab->SetWindowPos(NULL, rectTab.left, rectTab.top + m_nHeaderHeight, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  // The sheet grows by the room made.
  CRect rectWnd;
  GetWindowRect(rectWnd);
  SetWindowPos(NULL, 0, 0, rectWnd.Width() + dx, rectWnd.Height() + nBottomMove, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  InitNavigationControl();
  _PlaceActivePage();
  OnActivatePage(pActive);
  return bResult;
}

void CMFCPropertySheet::_PlaceActivePage() {
  CPropertyPage* pPage = GetActivePage();
  if (pPage == NULL || pPage->GetSafeHwnd() == NULL || m_rectPage.IsRectEmpty()) return;
  pPage->SetWindowPos(NULL, m_rectPage.left, m_rectPage.top, m_rectPage.Width(), m_rectPage.Height(),
                      SWP_NOZORDER | SWP_NOACTIVATE);
}

/// Shows the navigation control's entry of the new page.
void CMFCPropertySheet::OnActivatePage(CPropertyPage* pPage) {
  if (m_bInNavSync || m_hWnd == NULL) return;
  int nPage = GetPageIndex(pPage);
  m_bInNavSync = TRUE;
  if (m_wndList.GetSafeHwnd() != NULL) m_wndList.SetCurSel(nPage);
  CMFCPropertyPage* p = DYNAMIC_DOWNCAST(CMFCPropertyPage, pPage);
  if (m_wndTree.GetSafeHwnd() != NULL && p != NULL && p->m_hTreeNode != NULL) m_wndTree.SelectItem(p->m_hTreeNode);
  if (m_wndTab.GetSafeHwnd() != NULL && m_wndTab.GetActiveTab() != nPage) m_wndTab.SetActiveTab(nPage);
  if (m_pWndOutlook != NULL && m_pWndOutlook->GetSafeHwnd() != NULL) {
    for (int i = 0; i < m_pWndOutlook->GetCount(); i++) {
      CMFCToolBarButton* pButton = m_pWndOutlook->GetButton(i);
      UINT nStyle = pButton->m_nStyle & ~TBBS_CHECKED;
      if (pButton->m_nID == (UINT)(kNavPageCmd + nPage)) nStyle |= TBBS_CHECKED;
      pButton->SetStyle(nStyle);
    }
    m_pWndOutlook->Invalidate();
  }
  m_bInNavSync = FALSE;
  if (!m_rectHeader.IsRectEmpty()) InvalidateRect(m_rectHeader);
}

void CMFCPropertySheet::_SelectPageFromNav(int nPage) {
  if (m_bInNavSync || nPage < 0 || nPage == GetActiveIndex()) return;
  m_bInNavSync = TRUE;
  SetActivePage(nPage);
  m_bInNavSync = FALSE;
  OnActivatePage(GetActivePage());
}

void CMFCPropertySheet::OnSelectList() { _SelectPageFromNav(m_wndList.GetCurSel()); }

void CMFCPropertySheet::OnSelectTree(NMHDR*, LRESULT* pResult) {
  *pResult = 0;
  HTREEITEM hItem = m_wndTree.GetSelectedItem();
  if (hItem == NULL || m_bInNavSync) return;
  CObject* pObj = (CObject*)m_wndTree.GetItemData(hItem);
  CMFCPropertyPage* pPage = pObj != NULL && pObj->IsKindOf(RUNTIME_CLASS(CMFCPropertyPage)) ? (CMFCPropertyPage*)pObj : NULL;
  if (pPage == NULL) {
    // A category: its first page.
    HTREEITEM hChild = m_wndTree.GetChildItem(hItem);
    while (hChild != NULL) {
      CObject* p = (CObject*)m_wndTree.GetItemData(hChild);
      if (p != NULL && p->IsKindOf(RUNTIME_CLASS(CMFCPropertyPage))) {
        pPage = (CMFCPropertyPage*)p;
        break;
      }
      hChild = m_wndTree.GetNextSiblingItem(hChild);
    }
  }
  if (pPage != NULL) _SelectPageFromNav(GetPageIndex(pPage));
}

LRESULT CMFCPropertySheet::OnChangeActiveTab(WPARAM wParam, LPARAM lParam) {
  if ((CWnd*)lParam == &m_wndTab) _SelectPageFromNav((int)wParam);
  return 0;
}

void CMFCPropertySheet::OnPaint() {
  CPaintDC dc(this);
  if (!m_rectHeader.IsRectEmpty()) OnDrawPageHeader(&dc, GetActiveIndex(), m_rectHeader);
}

/// The default header: the page's title in bold on the face color, with a
/// line under it.
void CMFCPropertySheet::OnDrawPageHeader(CDC* pDC, int nPage, CRect rectHeader) {
  pDC->FillSolidRect(rectHeader, afxGlobalData.clrBarHilite);
  pDC->FillSolidRect(rectHeader.left, rectHeader.bottom - 1, rectHeader.Width(), 1, afxGlobalData.clrBarShadow);
  CTabCtrl* pTab = GetTabControl();
  TCHAR szText[256] = {0};
  TCITEM ti = {TCIF_TEXT};
  ti.pszText = szText;
  ti.cchTextMax = 256;
  if (pTab == NULL || !pTab->GetItem(nPage, &ti)) return;
  CFont* pOld = pDC->SelectObject(&afxGlobalData.fontBold);
  pDC->SetBkMode(TRANSPARENT);
  pDC->SetTextColor(afxGlobalData.clrBarText);
  CRect r = rectHeader;
  r.DeflateRect(8, 0);
  pDC->DrawText(szText, -1, r, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
  pDC->SelectObject(pOld);
}

void CMFCPropertySheet::OnDestroy() {
  for (int i = 0; i < m_arTabPlaceholders.GetSize(); i++) {
    CWnd* p = (CWnd*)m_arTabPlaceholders[i];
    if (p->GetSafeHwnd() != NULL) p->DestroyWindow();
    delete p;
  }
  m_arTabPlaceholders.RemoveAll();
  if (m_pWndOutlook != NULL && m_pWndOutlook->GetSafeHwnd() != NULL) m_pWndOutlook->DestroyWindow();
  m_rectPage.SetRectEmpty();
  m_rectHeader.SetRectEmpty();
  CPropertySheet::OnDestroy();
}
