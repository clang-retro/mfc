// afxpropertypage.h - CMFCPropertyPage, a page of a CMFCPropertySheet. It
// keeps its place right of (or under) the sheet's list, tree or buttons,
// and tells the sheet when it becomes active.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPROPERTYPAGE_H__
#define __AFXPROPERTYPAGE_H__

#include <afxdlgs.h>

class CMFCPropertySheetCategoryInfo;

class CMFCPropertyPage : public CPropertyPage {
  DECLARE_DYNAMIC(CMFCPropertyPage)
  friend class CMFCPropertySheet;

public:
  CMFCPropertyPage();
  CMFCPropertyPage(UINT nIDTemplate, UINT nIDCaption = 0);
  CMFCPropertyPage(LPCTSTR lpszTemplateName, UINT nIDCaption = 0);
  virtual ~CMFCPropertyPage();

  virtual BOOL OnSetActive();

protected:
  // The sheet's place for the page, in the sheet's client coordinates.
  afx_msg void OnWindowPosChanging(WINDOWPOS* lpwndpos);
  DECLARE_MESSAGE_MAP()

  CMFCPropertySheetCategoryInfo* m_pCategory;
  int m_nIcon, m_nSelIconNum;
  HTREEITEM m_hTreeNode;
};

#endif  // __AFXPROPERTYPAGE_H__
