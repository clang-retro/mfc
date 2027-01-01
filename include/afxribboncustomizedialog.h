// afxribboncustomizedialog.h - the ribbon's Customize window:
// CMFCRibbonCustomizePropertyPage, the page that sets the commands of the
// quick access toolbar and its place, and CMFCRibbonCustomizeDialog, the
// sheet that holds it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONCUSTOMIZEDIALOG_H__
#define __AFXRIBBONCUSTOMIZEDIALOG_H__

#include <afxpropertysheet.h>
#include <afxpropertypage.h>
#include <afxribboncommandslistbox.h>

class CMFCRibbonCustomizePropertyPage : public CMFCPropertyPage {
  DECLARE_DYNCREATE(CMFCRibbonCustomizePropertyPage)
public:
  CMFCRibbonCustomizePropertyPage(CMFCRibbonBar* pRibbonBar = NULL);
  virtual ~CMFCRibbonCustomizePropertyPage();

  // Adds a category of commands to the "Choose commands from" box.
  void AddCustomCategory(LPCTSTR lpszName, const CList<UINT, UINT>& lstIDS);

  enum {
    IDC_CATEGORIES = 201, IDC_COMMANDS, IDC_ADD, IDC_REMOVE, IDC_QAT, IDC_UP, IDC_DOWN, IDC_RESET,
    IDC_QAT_BELOW, IDC_KEYBOARD
  };
  CComboBox m_wndCategoryCombo;
  CMFCRibbonCommandsListBox m_wndCommandsList;
  CMFCRibbonCommandsListBox m_wndQATList;
  BOOL m_bQATonBottom;

protected:
  virtual BOOL OnInitDialog();
  // Gives the ribbon the commands and the place of the quick access toolbar.
  virtual void OnOK();
  afx_msg void OnSelendokCategoryCombo();
  afx_msg void OnAdd();
  afx_msg void OnRemove();
  afx_msg void OnUp();
  afx_msg void OnDown();
  afx_msg void OnToolbarReset();
  afx_msg void OnKeyboard();
  afx_msg void OnSelChange();
  DECLARE_MESSAGE_MAP()

  // Moves the selected command of the quick access toolbar by nStep.
  void MoveItem(int nStep);
  // Enables the buttons for the selections.
  void UpdateButtons();

  CMFCRibbonBar* m_pRibbonBar;
  CStringArray m_arCustomNames;
  CArray<CList<UINT, UINT>*, CList<UINT, UINT>*> m_arCustomIDs;
  CByteArray m_template;
};

class CMFCRibbonCustomizeDialog : public CMFCPropertySheet {
  DECLARE_DYNAMIC(CMFCRibbonCustomizeDialog)
public:
  CMFCRibbonCustomizeDialog(CWnd* pWndParent, CMFCRibbonBar* pRibbon);
  virtual ~CMFCRibbonCustomizeDialog();

  CMFCRibbonCustomizePropertyPage* GetPage() const { return m_pPage; }

protected:
  CMFCRibbonCustomizePropertyPage* m_pPage;
};

#endif  // __AFXRIBBONCUSTOMIZEDIALOG_H__
