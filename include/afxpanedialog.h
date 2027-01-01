// afxpanedialog.h - CPaneDialog, a docking pane made from a dialog
// template. The pane is the dialog: its controls notify it, and their
// update handlers run on the frame.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXPANEDIALOG_H__
#define __AFXPANEDIALOG_H__

#include <afxdockablepane.h>

struct _AFX_OCC_DIALOG_INFO;

class CPaneDialog : public CDockablePane {
  DECLARE_SERIAL(CPaneDialog)
public:
  CPaneDialog();
  virtual ~CPaneDialog();

  BOOL Create(LPCTSTR lpszWindowName, CWnd* pParentWnd, BOOL bHasGripper, UINT nIDTemplate, UINT nStyle, UINT nID,
              DWORD dwTabbedStyle = AFX_CBRS_REGULAR_TABS, DWORD dwControlBarStyle = AFX_DEFAULT_DOCKING_PANE_STYLE);
  BOOL Create(LPCTSTR lpszWindowName, CWnd* pParentWnd, BOOL bHasGripper, LPCTSTR lpszTemplateName, UINT nStyle,
              UINT nID, DWORD dwTabbedStyle = AFX_CBRS_REGULAR_TABS,
              DWORD dwControlBarStyle = AFX_DEFAULT_DOCKING_PANE_STYLE);
  BOOL Create(CWnd* pParentWnd, LPCTSTR lpszTemplateName, UINT nStyle, UINT nID);
  BOOL Create(CWnd* pParentWnd, UINT nIDTemplate, UINT nStyle, UINT nID);

  virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler);
  virtual BOOL OnShowControlBarMenu(CPoint) { return FALSE; }
  void SetOccDialogInfo(_AFX_OCC_DIALOG_INFO* pOccDialogInfo) { m_pOccDialogInfo = pOccDialogInfo; }

  // The size of the dialog template, in pixels.
  CSize GetDialogSize() const { return m_sizeDialog; }

protected:
  virtual void DoPaint(CDC* pDC);

  afx_msg LRESULT HandleInitDialog(WPARAM wParam, LPARAM lParam);
  afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
  DECLARE_MESSAGE_MAP()

  CSize m_sizeDialog;
  _AFX_OCC_DIALOG_INFO* m_pOccDialogInfo;
};

#endif  // __AFXPANEDIALOG_H__
