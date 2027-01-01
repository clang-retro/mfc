// afxmousepropertypage.h - CMFCMousePropertyPage, a property page that
// sets the command that a double-click runs in each view that the mouse
// manager knows.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXMOUSEPROPERTYPAGE_H__
#define __AFXMOUSEPROPERTYPAGE_H__

#include <afxpropertypage.h>

class CMFCToolBarsCustomizeDialog;

class CMFCMousePropertyPage : public CMFCPropertyPage {
  DECLARE_DYNCREATE(CMFCMousePropertyPage)

public:
  CMFCMousePropertyPage();
  virtual ~CMFCMousePropertyPage();

  // The frame whose menus give the commands (the main window when NULL).
  void SetParentFrame(CFrameWnd* pFrame) { m_pParentFrame = pFrame; }

protected:
  virtual BOOL OnInitDialog();
  afx_msg void OnSelChangeListOfViews();
  afx_msg void OnSelChangeListOfCommands();
  DECLARE_MESSAGE_MAP()

  // Shows the double-click command of the selected view.
  void SelectCommand();
  // The mouse manager's id of the selected view, or -1.
  int GetSelectedViewId() const;

  CListBox m_wndListOfViews;
  CListBox m_wndListOfCommands;
  CStatic m_wndCommandDescription;
  CString m_strCommandDescription;
  int m_iCurrViewId;
  CFrameWnd* m_pParentFrame;
  CMFCToolBarsCustomizeDialog* m_pDlgCust;
  CByteArray m_template;
};

#endif  // __AFXMOUSEPROPERTYPAGE_H__
