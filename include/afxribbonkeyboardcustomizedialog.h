// afxribbonkeyboardcustomizedialog.h - CMFCRibbonKeyboardCustomizeDialog,
// the dialog that gives the ribbon's commands new shortcut keys.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONKEYBOARDCUSTOMIZEDIALOG_H__
#define __AFXRIBBONKEYBOARDCUSTOMIZEDIALOG_H__

#include <afxdialogex.h>
#include <afxcmn.h>
#include <afxribboncommandslistbox.h>

class CMFCRibbonKeyboardCustomizeDialog : public CDialogEx {
public:
  CMFCRibbonKeyboardCustomizeDialog(CMFCRibbonBar* pRibbonBar, CWnd* pParent = NULL);
  virtual ~CMFCRibbonKeyboardCustomizeDialog();

  enum {
    IDC_CATEGORIES = 301, IDC_COMMANDS, IDC_CURRENT_KEYS, IDC_NEW_KEY, IDC_ASSIGNED_TO, IDC_ASSIGN, IDC_REMOVE,
    IDC_RESET_ALL, IDC_DESCRIPTION
  };
  CComboBox m_wndCategoryList;
  CMFCRibbonCommandsListBox m_wndCommandsList;
  CListBox m_wndCurrentKeysList;
  CHotKeyCtrl m_wndNewKey;
  CStatic m_wndAssignedTo;
  CStatic m_wndCommandDescription;

protected:
  virtual BOOL OnInitDialog();
  afx_msg void OnSelchangeCategory();
  afx_msg void OnSelchangeCommandsList();
  afx_msg void OnSelchangeCurrentKeysList();
  afx_msg void OnUpdateNewShortcutKey();
  afx_msg void OnAssign();
  afx_msg void OnRemove();
  afx_msg void OnResetAll();
  DECLARE_MESSAGE_MAP()

  // The key that the new-key box holds, as an accelerator of uiCmd.
  BOOL GetNewKey(ACCEL& accel, UINT uiCmd) const;
  // Fills the current keys of the selected command.
  virtual void FillKeysList();
  // Gives the frame the changed keys.
  virtual void ApplyAccelTable();
  // Reads the frame's keys.
  void LoadAccelTable();

  CMFCRibbonBar* m_pRibbonBar;
  CFrameWnd* m_pParentFrame;
  CArray<ACCEL, ACCEL&> m_arAccel;
  CByteArray m_template;
};

#endif  // __AFXRIBBONKEYBOARDCUSTOMIZEDIALOG_H__
