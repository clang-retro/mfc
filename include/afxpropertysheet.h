// afxpropertysheet.h - CMFCPropertySheet, a property sheet whose pages are
// picked from tabs, a list, a tree of categories, a column of large
// buttons (as in Outlook), or tabs in the OneNote look. It can draw a
// header above the pages.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPROPERTYSHEET_H__
#define __AFXPROPERTYSHEET_H__

#include <afxdlgs.h>
#include <afxcmn.h>
#include <afxpropertypage.h>
#include <afxtabctrl.h>
#include <afxoutlookbarpane.h>

class CMFCPropertySheet;

// A category of the tree look: its name, its pages and its sub-categories.
class CMFCPropertySheetCategoryInfo : public CObject {
  friend class CMFCPropertySheet;
public:
  CMFCPropertySheetCategoryInfo(LPCTSTR lpszName, int nIcon, int nSelectedIcon,
                                const CMFCPropertySheetCategoryInfo* pParentCategory, CMFCPropertySheet& propSheet);
  virtual ~CMFCPropertySheetCategoryInfo();

  const CString m_strName;
  const int m_nIcon, m_nSelectedIcon;
  CMFCPropertySheetCategoryInfo* m_pParentCategory;
  HTREEITEM m_hTreeItem, m_hLastSelectedItem;
  CList<CMFCPropertySheetCategoryInfo*, CMFCPropertySheetCategoryInfo*> m_lstSubCategories;
  CList<CMFCPropertyPage*, CMFCPropertyPage*> m_lstPages;
  CMFCPropertySheet& m_propSheet;
};

class CMFCPropertySheet : public CPropertySheet {
  DECLARE_DYNAMIC(CMFCPropertySheet)
  friend class CMFCPropertyPage;

public:
  enum PropSheetLook {
    PropSheetLook_Tabs,
    PropSheetLook_OutlookBar,
    PropSheetLook_Tree,
    PropSheetLook_OneNoteTabs,
    PropSheetLook_List,
  };

  CMFCPropertySheet();
  CMFCPropertySheet(UINT nIDCaption, CWnd* pParentWnd = NULL, UINT iSelectPage = 0);
  CMFCPropertySheet(LPCTSTR pszCaption, CWnd* pParentWnd = NULL, UINT iSelectPage = 0);
  virtual ~CMFCPropertySheet();

  // The look, before the sheet is made. nNavControlWidth is the width of
  // the list, tree or button column.
  void SetLook(PropSheetLook look, int nNavControlWidth = 100);
  PropSheetLook GetLook() const { return m_look; }
  BOOL SetIconsList(UINT uiImageListResID, int cx, COLORREF clrTransparent = RGB(255, 0, 255));
  void SetIconsList(HIMAGELIST hIcons);

  void AddPage(CPropertyPage* pPage);
  void RemovePage(CPropertyPage* pPage);
  void RemovePage(int nPage);
  // The tree look: categories, and the pages in them.
  CMFCPropertySheetCategoryInfo* AddTreeCategory(LPCTSTR lpszLabel, int nIconNum = -1, int nSelectedIconNum = -1,
                                                 const CMFCPropertySheetCategoryInfo* pParentCategory = NULL);
  void AddPageToTree(CMFCPropertySheetCategoryInfo* pCategory, CMFCPropertyPage* pPage, int nIconNum = -1,
                     int nSelIconNum = -1);
  void RemoveCategory(CMFCPropertySheetCategoryInfo* pCategory);

  // A header of nHeaderHeight pixels above the pages, drawn by
  // OnDrawPageHeader.
  void EnablePageHeader(int nHeaderHeight);
  int GetHeaderHeight() const { return m_nHeaderHeight; }
  virtual void OnDrawPageHeader(CDC* pDC, int nPage, CRect rectHeader);

  CMFCTabCtrl& GetTab() const { return (CMFCTabCtrl&)m_wndTab; }
  CRect GetPageRect() const { return m_rectPage; }
  CRect GetHeaderRect() const { return m_rectHeader; }

  virtual BOOL OnInitDialog();
  virtual void OnActivatePage(CPropertyPage* pPage);
  virtual CWnd* InitNavigationControl();

protected:
  virtual void OnRemoveTreePage(CPropertyPage* pPage);
  // Shows a page from the navigation control.
  void _SelectPageFromNav(int nPage);
  // Adds a category and its pages to the tree.
  void _FillTree(CMFCPropertySheetCategoryInfo* pCategory, HTREEITEM hParent);
  // Moves the active page into the page rectangle.
  void _PlaceActivePage();

  afx_msg void OnPaint();
  afx_msg void OnSelectList();
  afx_msg void OnSelectTree(NMHDR* pNMHDR, LRESULT* pResult);
  afx_msg LRESULT OnChangeActiveTab(WPARAM wParam, LPARAM lParam);
  afx_msg void OnDestroy();
  DECLARE_MESSAGE_MAP()

  PropSheetLook m_look;
  int m_nBarWidth, m_nHeaderHeight;
  CImageList m_Icons;
  CListBox m_wndList;
  CTreeCtrl m_wndTree;
  CMFCTabCtrl m_wndTab;
  CMFCOutlookBarPane* m_pWndOutlook;
  CList<CMFCPropertySheetCategoryInfo*, CMFCPropertySheetCategoryInfo*> m_lstTreeCategories;
  CPtrArray m_arTabPlaceholders;  // the empty windows of the OneNote tabs
  CRect m_rectPage;               // where the pages go, in client coordinates
  CRect m_rectHeader;             // the header over them
  BOOL m_bInNavSync;
};

#endif  // __AFXPROPERTYSHEET_H__
