// afxwindowsmanagerdialog.h - CMFCWindowsManagerDialog, the "Windows"
// dialog of an MDI frame: it lists the child windows, and activates,
// saves, closes, arranges and minimizes them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXWINDOWSMANAGERDIALOG_H__
#define __AFXWINDOWSMANAGERDIALOG_H__

#include <afxdialogex.h>

class CMDIFrameWndEx;

class CMFCWindowsManagerDialog : public CDialogEx {
public:
  // pMDIFrame: the frame whose children the dialog lists.
  // bHelpButton: TRUE to show a Help button, which sends ID_HELP to the frame.
  CMFCWindowsManagerDialog(CMDIFrameWndEx* pMDIFrame, BOOL bHelpButton = FALSE);
  virtual ~CMFCWindowsManagerDialog();

  // The child frames that the list shows, in the list's order.
  int GetWindowCount() const;
  CWnd* GetWindow(int iIndex) const;

protected:
  virtual BOOL OnInitDialog();
  virtual void OnOK();
  afx_msg void OnActivate();
  afx_msg void OnSave();
  afx_msg void OnCloseWindows();
  afx_msg void OnCascade();
  afx_msg void OnTileHorz();
  afx_msg void OnTileVert();
  afx_msg void OnMinimize();
  afx_msg void OnSelChange();
  afx_msg void OnDblClkList();
  afx_msg void OnWindowHelp();
  DECLARE_MESSAGE_MAP()

  // Sends msg (WM_MDICASCADE or WM_MDITILE) with wParam to the MDI client.
  void MDIMessage(UINT msg, WPARAM wParam);
  // Fills the list with the frame's children; the active child is selected.
  void FillWindowList();
  // Selects the active child in the list.
  void SelActive();
  // Enables the buttons that the selection can use.
  void UpdateButtons();

  CListBox m_wndList;
  CMDIFrameWndEx* m_pMDIFrame;
  BOOL m_bHelpButton;
  CByteArray m_template;
};

#endif  // __AFXWINDOWSMANAGERDIALOG_H__
